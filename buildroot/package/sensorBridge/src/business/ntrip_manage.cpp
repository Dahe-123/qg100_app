#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "basic/auto_print.h"
#include "basic/auto_sleep.h"
#include "business/module_manage.h"
#include "business/ntrip_manage.h"

#undef TAG
#define TAG "ntrip:"

#define NTRIP_TCP_RETRY_MS      1000    // TCP 连接失败重试间隔
#define NTRIP_SERIAL_RETRY_MS   3000    // 串口打开失败重试间隔
#define NTRIP_STR2STR_CHECK_MS  5000    // 子进程存活检查周期
#define NTRIP_GGA_START_MS      30000
#define NTRIP_GGA_RETRY_MS      2000

static uint64_t NowMs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

NtripStatus::NtripStatus()
    : enabled(false), powered(false), serial_open(false), tcp_connected(false),
      str2str_running(false), quality(0), sats(0), hdop(99.9f),
      lat(0.0), lon(0.0), alt(0.0), diff_age(0.0f), last_gga_ms(0),
      position_valid(false), altitude_valid(false), geoid_valid(false), diff_age_valid(false),
      geoid_sep(0.0), utc(0.0), utc_ms(0), sample_id(0), last_serial_ms(0), last_rtcm_ms(0),
      correction_config_valid(false), correction_write_failed(false),
      gnss_state(GnssState::Disabled), correction_state(CorrectionState::Disabled),
      nmea_bytes(0), rtcm_bytes(0) {
}

ThreadNtrip *ThreadNtrip::m_instance = NULL;

ThreadNtrip::ThreadNtrip(ThreadArgc argc, u32 max_abnormal_cycle,
                         const s8 *thread_name, bool monitor_flag)
    : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, monitor_flag),
      m_tcp(-1), m_control(-1), m_pid(-1), m_pid_start_ms(0), m_start_fail(0), m_next_start_ms(0),
      m_last_check_ms(0), m_next_tcp_ms(0), m_next_serial_ms(0), m_serial_fail(0),
      m_rtk_start_requested(false), m_rtk_busy(false),
      m_rtk_start_ms(0), m_rtk_altitude_sum(0.0), m_rtk_geoid_sum(0.0),
      m_rtk_sample_count(0),
      m_power_requested(false), m_power_active(false), m_next_power_ms(0),
      m_next_gga_command_ms(0), m_gga_received(false),
      m_request_position_set(false), m_request_ms(0) {
    m_instance = this;
    m_cfg = {};
}

ThreadNtrip::~ThreadNtrip() {
    StopStr2str();
    TcpClose();
    m_serial.Close();
    if (m_instance == this) {
        m_instance = NULL;
    }
}

ThreadNtrip *ThreadNtrip::GetInstance() {
    return m_instance;
}
bool ThreadNtrip::RequestRtkMeasure()
{
    MutexGuard lock(m_lock);
    if (!m_status.enabled || !m_status.correction_config_valid ||
        !m_power_requested || !m_status.powered || !m_status.serial_open) {
        return false; // RTK 硬件和通信尚未准备好
    }
    if (m_rtk_busy) {
        return false; // 已有一轮采集正在进行
    }
    m_rtk_busy = true;
    m_rtk_start_requested = true;
    return true;
}

void ThreadNtrip::GetStatus(NtripStatus &status) {
    MutexGuard lock(m_lock);
    status = m_status;
    if (!m_power_requested) {
        status.powered = false;
        status.position_valid = false;
        status.altitude_valid = false;
    }
    const uint64_t now = NowMs();
    const auto recent = [now](uint64_t stamp) {
        return stamp != 0 && now >= stamp && now - stamp <= 3000;
    };
    if (!status.enabled) status.gnss_state = GnssState::Disabled;
    else if (!status.powered) status.gnss_state = GnssState::PowerUnavailable;
    else if (!status.serial_open) status.gnss_state = GnssState::SerialUnavailable;
    else if (!recent(status.last_serial_ms)) status.gnss_state = GnssState::NoData;
    else if (!status.last_gga_ms) status.gnss_state = GnssState::NoGga;
    else if (!recent(status.last_gga_ms)) status.gnss_state = GnssState::Stale;
    else if (!status.position_valid || !status.altitude_valid) status.gnss_state = GnssState::InvalidFix;
    else if (status.quality != 4) status.gnss_state = GnssState::NotFixed;
    else status.gnss_state = GnssState::Fixed;

    if (!status.enabled) status.correction_state = CorrectionState::Disabled;
    else if (!status.correction_config_valid) status.correction_state = CorrectionState::InvalidConfig;
    else if (status.correction_write_failed) status.correction_state = CorrectionState::WriteFailed;
    else if (!m_request_position_set) status.correction_state = CorrectionState::WaitingPosition;
    else if (!status.str2str_running) status.correction_state = CorrectionState::Starting;
    else if (!status.tcp_connected) status.correction_state = CorrectionState::Disconnected;
    else if (!recent(status.last_rtcm_ms)) status.correction_state = CorrectionState::NoData;
    else status.correction_state = CorrectionState::Receiving;
}
bool ThreadNtrip::GetFixedStatus(NtripStatus &status, uint64_t max_age_ms)
{
    // 加锁复制状态快照，再检查这份快照。
    NtripStatus latest;
    GetStatus(latest);

    if (!latest.IsRecentFixed(NowMs(), max_age_ms))
    {
        status = NtripStatus();
        return false;
    }

    // 检查通过后，才向调用方提供定位结果。
    status = latest;
    return true;
}


/* ============================== 电源 ============================== */

void ThreadNtrip::SetPowerEnabled(bool enabled) {
    MutexGuard lock(m_lock);
    m_power_requested = enabled;
    if (!enabled) {
        m_status.powered = false;
        m_status.position_valid = false;
        m_status.altitude_valid = false;
    }
}

bool ThreadNtrip::UpdatePower() {
    bool requested;
    {
        MutexGuard lock(m_lock);
        requested = m_power_requested;
    }
    if (requested == m_power_active) return requested;
    if (!requested) {
        m_serial.Close();
        TcpClose();
    }
    if (NowMs() < m_next_power_ms) return false;
    m_next_power_ms = NowMs() + 2000;
    if (PowerCtrl(NTRIP_POWER_DEV, requested ? 1 : 0, 9) < 0) {
        LogN_R(TAG, "OUT9 power %s failed\n", requested ? "on" : "off");
        return false;
    }
    m_power_active = requested;
    InvalidateFix();
    UpdateCorrectionPosition();
    m_parser.Reset();
    m_epoch_tracker = GgaEpochTracker();
    m_gga_received = false;
    m_next_serial_ms = 0;
    m_next_gga_command_ms = NowMs() + NTRIP_GGA_START_MS;
    {
        MutexGuard lock(m_lock);
        m_status.powered = requested;
    }
    LogN_Y(TAG, "OUT9 %s, serial monitoring %s\n",
           requested ? "on" : "off", requested ? "enabled" : "disabled");
    return requested;
}

void ThreadNtrip::InitializeGga() {
    if (!m_serial.IsOpen() || m_gga_received || NowMs() < m_next_gga_command_ms) return;
    static const char command[] = "GPGGA 1\r\n";
    m_serial.WriteAll((const u8 *)command, sizeof(command) - 1, 200);
    m_next_gga_command_ms = NowMs() + NTRIP_GGA_RETRY_MS;
}

/* ============================== str2str 子进程 ============================== */
bool ThreadNtrip::StartStr2str() {
    // 差分配置无效时不启动子进程；GNSS 串口采集由主循环独立进行。
    {
        MutexGuard lock(m_lock);
        if (!m_status.correction_config_valid) {
            return false;
        }
    }

    if (m_pid > 0) {
        return true;
    }
    const NtripConfig &cfg = m_cfg.ntrip;
    char in_url[512];
    char out_url[64];
    char control_fd[16];
    if (m_control >= 0) {
        close(m_control);
        m_control = -1;
    }
    int control[2];
    if (socketpair(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, control) < 0)
        return false;
    snprintf(control_fd, sizeof(control_fd), "%d", control[1]);

    if (cfg.user.empty()) {
        snprintf(in_url, sizeof(in_url), "ntrip://%s:%d/%s",
                 cfg.host.c_str(), cfg.port, cfg.mount.c_str());
    } else {
        snprintf(in_url, sizeof(in_url), "ntrip://%s:%s@%s:%d/%s",
                 cfg.user.c_str(), cfg.password.c_str(),
                 cfg.host.c_str(), cfg.port, cfg.mount.c_str());
    }
    int port = cfg.local_port > 0 ? cfg.local_port : 2102;
    snprintf(out_url, sizeof(out_url), "tcpsvr://:%d", port);

    pid_t pid = fork();
    if (pid < 0) {
        LogN_R(TAG, "fork failed[%s]\n", strerror(errno));
        close(control[0]);
        close(control[1]);
        return false;
    }

    if (pid == 0) {
        close(control[0]);
        if (fcntl(control[1], F_SETFD, 0) < 0) _exit(127);
        // 不持续落盘客户端状态流水。
        int fd = open("/dev/null", O_WRONLY);
        if (fd >= 0) {
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            if (fd > STDERR_FILENO) {
                close(fd);
            }
        }
        char a0[] = "str2str";
        char a_in[] = "-in";
        char a_ctrl[] = "-ctrl-fd";
        char a_out[] = "-out";
        char a_r[]  = "-r";
        char a_s[]  = "-s";
        char a_r_ms[] = "15000";
        char a_s_ms[] = "15000";
        char *argv[] = { a0, a_in, in_url, a_out, out_url,
                         a_ctrl, control_fd, a_r, a_r_ms, a_s, a_s_ms, NULL };
        execv(NTRIP_STR2STR_PATH, argv);
        _exit(127);
    }

    close(control[1]);
    m_control = control[0];
    m_pid = pid;
    m_pid_start_ms = NowMs();
    LogN_Y(TAG, "str2str started pid[%d] host[%s] out[%s]\n", (int)pid, cfg.host.c_str(), out_url);

    MutexGuard lock(m_lock);
    m_request_position_set = false;
    m_request_ms = 0;
    m_status.last_rtcm_ms = 0;
    m_status.str2str_running = true;
    return true;
}

void ThreadNtrip::StopStr2str() {
    if (m_control >= 0) {
        close(m_control);
        m_control = -1;
    }
    {
        MutexGuard lock(m_lock);
        m_status.str2str_running = false;
        m_status.last_rtcm_ms = 0;
    }
    if (m_pid <= 0) {
        return;
    }
    kill(m_pid, SIGTERM);
    for (int i = 0; i < 10; ++i) {
        int st = 0;
        pid_t ret = waitpid(m_pid, &st, WNOHANG);
        if (ret == m_pid || (ret < 0 && errno == ECHILD)) {
            m_pid = -1;
            return;
        }
        Clear();
        ReadSerial();
        SleepMSec(20);
    }
    kill(m_pid, SIGKILL);
    waitpid(m_pid, NULL, 0);
    m_pid = -1;
    LogN_R(TAG, "str2str killed by SIGKILL\n");
}

/**
 * 每 5s 检查一次子进程；退出则按"连续失败次数"退避重启
 */
void ThreadNtrip::CheckStr2str() {
    NtripStatus current;
    GetStatus(current);
    if (!current.correction_config_valid) return;
    UpdateCorrectionPosition();
    uint64_t now = NowMs();
    if (now - m_last_check_ms < NTRIP_STR2STR_CHECK_MS) {
        return;
    }
    m_last_check_ms = now;

    if (m_pid > 0) {
        int st = 0;
        pid_t ret = waitpid(m_pid, &st, WNOHANG);
        if (ret == m_pid) {
            LogN_R(TAG, "str2str exited pid[%d] status[%d]\n", (int)m_pid, st);
            if (now - m_pid_start_ms > 30000) {
                m_start_fail = 0;      // 活过 30s 说明参数没问题，重置退避
            }
            m_start_fail++;
            uint64_t backoff = 2000;
            for (int i = 1; i < m_start_fail && i < 5; ++i) {
                backoff *= 2;
            }
            if (backoff > 60000) {
                backoff = 60000;
            }
            m_next_start_ms = now + backoff;
            m_pid = -1;
            TcpClose();
            LogN_Y(TAG, "str2str restart after %llu ms\n",
                   (unsigned long long)backoff);
        } else if (ret < 0 && errno == ECHILD) {
            m_pid = -1;
        }
    }

    if (m_pid <= 0 && now >= m_next_start_ms) {
        if (!StartStr2str()) m_next_start_ms = now + 2000;
    }

    MutexGuard lock(m_lock);
    m_status.str2str_running = (m_pid > 0);
}

bool ThreadNtrip::GetRequestPosition(NtripStatus &status) {
    GetStatus(status);
    const uint64_t now = NowMs();
    return status.powered && status.serial_open && status.position_valid &&
           status.altitude_valid && status.geoid_valid && status.quality > 0 &&
           status.last_gga_ms != 0 && now >= status.last_gga_ms &&
           now - status.last_gga_ms <= 3000;
}

void ThreadNtrip::UpdateCorrectionPosition() {
    if (m_pid <= 0 || m_control < 0) return;
    NtripStatus position;
    const bool valid = GetRequestPosition(position);
    const uint64_t now = NowMs();
    if (valid == m_request_position_set && now - m_request_ms < 1000) return;
    int cycle = m_cfg.ntrip.gga_interval_ms;
    if (cycle <= 0) cycle = 10000;
    if (cycle < 1000) cycle = 1000;
    if (cycle > 60000) cycle = 60000;
    char command[128];
    // RTKLIB 请求位置使用椭球高，采集结果仍使用 GGA 海拔高。
    const int length = snprintf(command, sizeof(command), "%d %.9f %.9f %.3f",
                                valid ? cycle : 0, valid ? position.lat : 0.0,
                                valid ? position.lon : 0.0,
                                valid ? position.alt + position.geoid_sep : 0.0);
    if (send(m_control, command, length, MSG_DONTWAIT | MSG_NOSIGNAL) != length) return;
    MutexGuard lock(m_lock);
    m_request_position_set = valid;
    m_request_ms = now;
}

/* ============================== 本地 TCP ============================== */

bool ThreadNtrip::TcpConnect() {
    uint64_t now = NowMs();
    if (now < m_next_tcp_ms) {
        return false;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        m_next_tcp_ms = now + NTRIP_TCP_RETRY_MS;
        return false;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)(m_cfg.ntrip.local_port > 0 ? m_cfg.ntrip.local_port : 2102));
    inet_pton(AF_INET, NTRIP_LOCAL_ADDR, &addr.sin_addr);

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(fd);
        return false;
    }
    int result = connect(fd, (struct sockaddr *)&addr, sizeof(addr));
    if (result < 0 && errno == EINPROGRESS) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd, &set);
        struct timeval timeout = {0, 20000};
        result = select(fd + 1, NULL, &set, NULL, &timeout);
        int error = 0;
        socklen_t length = sizeof(error);
        if (result > 0 && getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &length) == 0 && error == 0)
            result = 0;
        else result = -1;
    }
    if (result != 0) {
        close(fd);
        m_next_tcp_ms = now + NTRIP_TCP_RETRY_MS;
        return false;
    }
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

    m_tcp = fd;
    LogN_Y(TAG, "connected to str2str 127.0.0.1:%d\n",
           m_cfg.ntrip.local_port > 0 ? m_cfg.ntrip.local_port : 2102);

    MutexGuard lock(m_lock);
    m_status.tcp_connected = true;
    return true;
}

void ThreadNtrip::TcpClose() {
    if (m_tcp >= 0) {
        close(m_tcp);
        m_tcp = -1;
    }
    MutexGuard lock(m_lock);
    m_status.tcp_connected = false;
    m_status.last_rtcm_ms = 0;
}

void ThreadNtrip::InvalidateFix() {
    m_parser.Reset();
    MutexGuard lock(m_lock);
    m_status.quality = 0;
    m_status.position_valid = false;
    m_status.altitude_valid = false;
    m_status.geoid_valid = false;
    m_status.last_gga_ms = 0;
    m_status.last_serial_ms = 0;
    m_status.last_rtcm_ms = 0;
    m_status.lat = m_status.lon = m_status.alt = 0.0;
    m_status.serial_open = false;
    m_status.correction_write_failed = false;
    // 保留最后历元，重连后重放同一条 GGA 不能被视为新样本。
}

/* ============================== 串口 ============================== */

void ThreadNtrip::OpenSerialIfNeeded() {
    if (m_serial.IsOpen()) {
        return;
    }
    uint64_t now = NowMs();
    if (now < m_next_serial_ms) {
        return;
    }
    m_next_serial_ms = now + NTRIP_SERIAL_RETRY_MS;

    if (m_serial.Open(m_cfg.ntrip.device, m_cfg.ntrip.baudrate)) {
        InvalidateFix();
        m_serial_fail = 0;
        MutexGuard lock(m_lock);
        m_status.serial_open = true;
        return;
    }

    m_serial_fail++;
    MutexGuard lock(m_lock);
    m_status.serial_open = false;

    // 串口故障只重试打开，不中断 RTK 供电。
    if (m_serial_fail >= 3) {
        LogN_R(TAG, "serial open failed %d times, retry without power cycle\n", m_serial_fail);
        m_serial_fail = 0;
    }
}

void ThreadNtrip::ReadSerial() {
    if (!m_serial.IsOpen()) 
    {
        return;
    }
    u8 buf[512];
    int n = m_serial.Read(buf, sizeof(buf), 30);
    if (n > 0) 
    {
        {
            MutexGuard lock(m_lock);
            m_status.nmea_bytes += (uint64_t)n;
            m_status.last_serial_ms = NowMs();
        }
        m_parser.Feed((const char *)buf, n);//把n通过Feed来喂给解析器处理
        GgaData gga;
        while (m_parser.Pop(gga)) {
            UpdateGga(gga);
        }
    }
     else if (n < 0) 
     {
        LogN_R(TAG, "serial read error[%s], reopen\n", strerror(errno));
        m_serial.Close();
        InvalidateFix();
        TcpClose();
        m_next_serial_ms = 0;
    }
}

bool GgaEpochTracker::Apply(const GgaData &gga, NtripStatus &status)
{
    // 降级先于去重：同一历元从固定解变为浮动解，也必须立即失效。
    if (!gga.IsFixed()) {
        status.quality = gga.quality;
        status.position_valid = false;
        status.altitude_valid = false;
    }
    // 不让损坏字段以默认 UTC 推进历元，或重新恢复定位有效标志。
    if (!gga.valid) return false;
    if (m_have_epoch) {
        const uint64_t delta = (gga.utc_ms + 86400000ULL - m_epoch_utc_ms) % 86400000ULL;
        // 重复报文不能增加样本号，也不能刷新旧样本的新鲜度。
        if (delta == 0) return false;
        // 日内 UTC 用模运算兼容跨午夜；失联后允许模块重新校时。
        if (delta > 43200000ULL && status.last_gga_ms != 0 &&
            gga.local_ms - status.last_gga_ms < 3000) return false;
    }
    m_have_epoch = true;
    m_epoch_utc_ms = gga.utc_ms;
    ++status.sample_id;
    status.utc = gga.utc;
    status.utc_ms = gga.utc_ms;
    status.position_valid = gga.position_valid;
    status.altitude_valid = gga.altitude_valid;
    status.geoid_valid = gga.geoid_valid;
    status.diff_age_valid = gga.diff_age_valid;
    status.geoid_sep = gga.geoid_sep;
    status.quality = gga.quality;
    status.sats = gga.sats;
    status.hdop = gga.hdop;
    status.lat = gga.lat;
    status.lon = gga.lon;
    status.alt = gga.alt;
    status.diff_age = gga.diff_age;
    status.last_gga_ms = gga.local_ms;
    return true;
}

void ThreadNtrip::UpdateGga(const GgaData &gga)
{
    if (gga.valid) m_gga_received = true;

    bool new_epoch = false;
    {
        MutexGuard lock(m_lock);
        new_epoch = m_epoch_tracker.Apply(gga, m_status); // 更新最近一条 GGA 状态
    }

    if (new_epoch) {
        ProcessRtkGga(gga); // 只有新历元才有资格参与本轮采样
    }
}

void ThreadNtrip::ProcessRtkGga(const GgaData &gga)
{
    if (!gga.IsFixed() || !gga.geoid_valid) {
        return; // 非固定解或无有效 geoid_sep 不计入样本，已有样本继续保留
    }

    bool completed = false;
    {
        MutexGuard lock(m_lock);
        if (!m_rtk_busy || !m_power_requested) {
            return; // 当前没有正在执行的 RTK 任务
        }

        m_rtk_altitude_sum += gga.alt;
        m_rtk_geoid_sum += gga.geoid_sep;
        m_rtk_sample_count++;
        m_rtk_last_gga = gga;
        completed = m_rtk_sample_count >= 30;
    }

    if (completed) {
        FinishRtkTask(true); // 收满 30 个固定解，成功结束本轮任务
    }
}

void ThreadNtrip::FinishRtkTask(bool ok)
{
    RtkResult result;
    bool had_task = false;
    {
        MutexGuard lock(m_lock);
        had_task = m_rtk_busy;
        result.ok = had_task && ok && m_rtk_sample_count >= 30;
        if (result.ok) {
            result.gga_altitude = m_rtk_altitude_sum / m_rtk_sample_count;
            result.geoid_sep = m_rtk_geoid_sum / m_rtk_sample_count;
            result.last_gga = m_rtk_last_gga;
            DeviceConfig current_config;
            Config::GetInstance()->getConfig(current_config); // 采集完成时取最新成功保存的水位参数
            result.datum_offset = current_config.water.datum_offset;
            result.antenna_to_water = current_config.water.antenna_to_water;
            result.ellipsoid_height = result.gga_altitude + result.geoid_sep;
            result.altitude = result.ellipsoid_height - result.datum_offset - result.antenna_to_water;
        }
        if (had_task) {
            m_rtk_results.push_back(result); // 主线程稍后通过 PopRtkResult 取走
        }
        m_rtk_busy = false;
        m_rtk_start_requested = false;
    }
}

bool ThreadNtrip::PopRtkResult(RtkResult &result)
{
    MutexGuard lock(m_lock);
    if (m_rtk_results.empty()) {
        return false;
    }
    result = m_rtk_results.front();
    m_rtk_results.pop_front();
    return true;
}

void ThreadNtrip::ReadTcp() {
    if (m_pid <= 0 || !m_serial.IsOpen()) return;
    if (m_tcp < 0) {
        TcpConnect();
        return;
    }

    u8 buf[1024];
    int n = (int)recv(m_tcp, buf, sizeof(buf), 0);
    if (n > 0) {
        // 串口没打开，关闭 TCP，避免继续接收无法转发的数据。
        if (!m_serial.IsOpen()) {
            TcpClose();
            return;
        }

        // 200 毫秒内没有全部写完，就记录日志并结束本次调用。
        if (!m_serial.WriteAll(buf, n, 200)) {
            LogN_R(TAG, "RTCM serial write incomplete, batch[%d] bytes\n", n);
            TcpClose();
            MutexGuard lock(m_lock);
            m_status.correction_write_failed = true;
            return;
        }

        // 只累计整批写入成功的数据；访问共享状态时加锁。
        {
            MutexGuard lock(m_lock);
            m_status.rtcm_bytes += (uint64_t)n;
            m_status.last_rtcm_ms = NowMs();
            m_status.correction_write_failed = false;
        }
    } else if (n == 0) {
        LogN_R(TAG, "str2str closed tcp\n");
        TcpClose();
        m_next_tcp_ms = 0;
    } else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
        LogN_R(TAG, "tcp recv error[%s]\n", strerror(errno));
        TcpClose();
        m_next_tcp_ms = 0;
    }
}

/* ============================== 主循环 ============================== */

s32 ThreadNtrip::Run(void *argc) {
    // ★ 第一句必须 Clear：CreateThreadObject() 会一直阻塞等第一次喂狗
    Clear();

    Config::GetInstance()->getConfig(m_cfg);
    const NtripConfig &cfg = m_cfg.ntrip;

    {
        MutexGuard lock(m_lock);
        m_status.enabled = cfg.enable;
    }

    if (!cfg.enable) {
        LogN_Y(TAG, "ntrip disabled in config, idle\n");
        while (true) {
            Clear();
            SleepMSec(1000);
        }
    }

    // 差分配置无效只禁止启动 str2str，仍继续上电和采集 GNSS 串口数据。
    // str2str URL 使用以下字符作分隔符，账号密码包含它们时不能直接拼接。
    const bool correction_config_valid =
        !cfg.host.empty() &&
        !cfg.mount.empty() &&
        cfg.port > 0 && cfg.port <= 65535 &&
        cfg.user.find_first_of("@:/") == std::string::npos &&
        cfg.password.find_first_of("@:/") == std::string::npos;

    {
        MutexGuard lock(m_lock);
        m_status.correction_config_valid = correction_config_valid;
    }

    if (!correction_config_valid) {
        LogN_Y(TAG, "CORS config invalid, GNSS collection continues\n");
    }

    m_next_serial_ms = 0;
    m_next_tcp_ms = 0;
    m_last_check_ms = 0;

    bool rtk_active = false; // 当前是否正在执行一轮 RTK 采集

    while (true) {
        Clear();

        bool measure_requested = false;
        {
            MutexGuard lock(m_lock);
            measure_requested = m_rtk_start_requested;
            m_rtk_start_requested = false;
        }

        if (measure_requested) {
            MutexGuard lock(m_lock);
            m_rtk_start_ms = NowMs();
            m_rtk_altitude_sum = 0.0;
            m_rtk_geoid_sum = 0.0;
            m_rtk_sample_count = 0;
            m_rtk_last_gga = GgaData();
            rtk_active = true;
        }

        bool power_requested = false;
        bool task_busy = false;
        {
            MutexGuard lock(m_lock);
            power_requested = m_power_requested;
            task_busy = m_rtk_busy;
        }
        if (task_busy && !power_requested) {
            FinishRtkTask(false); // 主动关电时中止采集并生成失败结果
            rtk_active = false;
        }

        if (!power_requested && m_power_active) {
            StopStr2str();
        }

        if (rtk_active && NowMs() - m_rtk_start_ms >= 180000) {
            FinishRtkTask(false); // 超时只结束采集，不关闭通信和 OUT9
            rtk_active = false;
        }

        if (UpdatePower()) {
            OpenSerialIfNeeded();
            ReadSerial();
            InitializeGga();
            ReadTcp();
        }

        {
            MutexGuard lock(m_lock);
            if (!m_rtk_busy) {
                rtk_active = false;
            }
        }

        // OUT9 实际上电后，str2str 和 CORS 通信持续运行，与采集任务无关。
        if (m_power_active) {
            CheckStr2str();
        }

        SleepMSec(100);
    }

    return 0;
}

