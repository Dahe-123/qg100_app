
#ifndef _NTRIP_MANAGE_H
#define _NTRIP_MANAGE_H

#include <sys/types.h>

#include "basic/basic_include_all.h"
#include "business/sensor/gnss.h"
#include "config/config.h"

#define NTRIP_POWER_DEV      "/dev/qg100_12v"
#define NTRIP_LOCAL_ADDR     "127.0.0.1"
#define NTRIP_STR2STR_PATH   "/usr/bin/str2str"
#define NTRIP_STR2STR_LOG    "/data/app/sensorBridge/log/str2str.log"

/**
 * @brief 对外暴露的 NTRIP 状态快照（供上报线程取用）
 */
enum class GnssState {
    Disabled, PowerUnavailable, SerialUnavailable, NoData, NoGga,
    Stale, InvalidFix, NotFixed, Fixed
};

enum class CorrectionState {
    Disabled, InvalidConfig, WaitingPosition, Starting, Disconnected,
    NoData, Receiving, WriteFailed
};
// NtripStatus NTRIP 状态结构体
struct NtripStatus {
    bool     enabled;
    bool     powered;          // 12V out9 是否已开
    bool     serial_open;
    bool     tcp_connected;    // 是否连上本地 str2str 的 2102
    bool     str2str_running;  // str2str 子进程是否活着

    int      quality;          // 最近一条 GGA 的定位质量
    int      sats;
    float    hdop;
    double   lat;
    double   lon;
    double   alt;
    float    diff_age;
    uint64_t last_gga_ms;      // 最近一条 GGA 的本地时间戳（0 表示还没收到）

    bool position_valid;
    bool altitude_valid;
    bool geoid_valid;
    bool diff_age_valid;
    double geoid_sep;         // GGA 大地水准面差距，米；椭球高 = alt + geoid_sep
    double utc;               // GGA UTC hhmmss.ss，不包含日期
    uint64_t utc_ms;          // UTC 日内毫秒
    uint64_t sample_id;       // 新历元递增；反复读取快照不会增加
    uint64_t last_serial_ms;
    uint64_t last_rtcm_ms;    // 最近一次完整转发差分数据的单调时间
    bool correction_config_valid;
    bool correction_write_failed;
    GnssState gnss_state;
    CorrectionState correction_state;

    uint64_t nmea_bytes;
    uint64_t rtcm_bytes;

    NtripStatus();

    // IsRecentFixed = 是否为近期固定解；now_ms 与 last_gga_ms 必须用同一单调时钟
    bool IsRecentFixed(uint64_t now_ms, uint64_t max_age_ms = 3000) const
    {
        if (!enabled || !powered || !serial_open ||
            !position_valid || !altitude_valid ||
            sample_id == 0 || last_gga_ms == 0 || quality != 4) {
            return false;
        }
        // 时间异常，同时避免无符号减法下溢
        if (now_ms < last_gga_ms) {
            return false;
        }
        return now_ms - last_gga_ms <= max_age_ms;
    }
};

// 只维护历元与定位快照，不操作硬件；采集线程和离线测试共用此逻辑。
// Apply 本身不加锁，业务线程必须在持有状态锁时调用。
class GgaEpochTracker {
public:
    GgaEpochTracker() : m_have_epoch(false), m_epoch_utc_ms(0) {}
    bool Apply(const GgaData &gga, NtripStatus &status);

private:
    bool m_have_epoch;
    uint64_t m_epoch_utc_ms;
};

/**
 * @brief CORS/RTK 业务线程
 *
 * 职责只有三件：
 *   1. 按 fan 命令控制 OUT9 和串口，延时初始化 GGA 输出
 *   2. 随主程序拉起并守护 str2str，模块开启时转发差分
 *   3. 解析 GGA，仅维护最新定位快照供采集命令读取
 */
class ThreadNtrip : public ThreadObjectAbstract {
public:
    ThreadNtrip(ThreadArgc argc, u32 max_abnormal_cycle,
                const s8 *thread_name, bool monitor_flag = true);
    ~ThreadNtrip();

    s32 Run(void *argc);

    void GetStatus(NtripStatus &status);
    static ThreadNtrip *GetInstance();
    void SetPowerEnabled(bool enabled);
    // 获取近期的 RTK 固定解。
    // 成功返回 true，并通过 status 输出状态；
    // 失败返回 false，此时不要把 status 当作可用定位结果。
    bool GetFixedStatus(NtripStatus &status,uint64_t max_age_ms = 3000);

private:
    bool UpdatePower();
    void InitializeGga();

    bool StartStr2str();
    void StopStr2str();
    void CheckStr2str();

    bool TcpConnect();
    void TcpClose();

    void OpenSerialIfNeeded();
    void ReadSerial();
    void ReadTcp();
    void UpdateGga(const GgaData &gga);
    void InvalidateFix();
    bool GetRequestPosition(NtripStatus &status);
    void UpdateCorrectionPosition();

    DeviceConfig  m_cfg;
    GnssSerial    m_serial;
    GgaParser     m_parser;

    NtripStatus   m_status;
    MutexLock     m_lock;

    int      m_tcp;
    int      m_control;
    pid_t    m_pid;
    uint64_t m_pid_start_ms;
    int      m_start_fail;
    uint64_t m_next_start_ms;

    uint64_t m_last_check_ms;
    uint64_t m_next_tcp_ms;
    uint64_t m_next_serial_ms;
    int      m_serial_fail;

    bool m_power_requested;
    bool m_power_active;
    uint64_t m_next_power_ms;
    uint64_t m_next_gga_command_ms;
    bool m_gga_received;
    GgaEpochTracker m_epoch_tracker;
    bool m_request_position_set;
    uint64_t m_request_ms;

    static ThreadNtrip *m_instance;
};

#endif
