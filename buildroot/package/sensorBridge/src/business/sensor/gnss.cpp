#include <errno.h>
#include <float.h>
#include <math.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <sys/select.h>

#include <vector>

#include "basic/auto_print.h"
#include "business/sensor/gnss.h"

#undef TAG
#define TAG "gnss:"

#define GGA_MAX_LINE      1024   // 单句上限，超过按垃圾数据丢弃
#define GGA_MAX_READY     8      // 已解析队列上限，防止消费不及时涨内存

static uint64_t NowMs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static void SplitString(const std::string &src, char sep, std::vector<std::string> &out) {
    out.clear();
    std::string item;
    for (size_t i = 0; i < src.size(); ++i) {
        if (src[i] == sep) {
            out.push_back(item);
            item.clear();
        } else {
            item.push_back(src[i]);
        }
    }
    out.push_back(item);
}

static int HexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool ParseNumber(const std::string &text, double &value) {
    if (text.empty()) return false;
    size_t i = (text[0] == '-' || text[0] == '+') ? 1 : 0;
    bool digit = false;
    bool dot = false;
    for (; i < text.size(); ++i) {
        if (text[i] >= '0' && text[i] <= '9') {
            digit = true;
        } else if (text[i] == '.' && !dot) {
            dot = true;
        } else {
            return false;
        }
    }
    if (!digit) return false;
    char *end = NULL;
    errno = 0;
    double parsed = strtod(text.c_str(), &end);
    if (errno == ERANGE || *end != '\0' || !isfinite(parsed)) return false;
    value = parsed;
    return true;
}

static bool ParseInteger(const std::string &text, int maximum, int &value) {
    if (text.empty()) return false;
    int parsed = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
        int digit = text[i] - '0';
        if (parsed > (maximum - digit) / 10 || digit > maximum) return false;
        parsed = parsed * 10 + digit;
    }
    value = parsed;
    return true;
}

static bool ParseUtc(const std::string &text, double &utc, uint64_t &utc_ms) {
    if (text.size() < 6) return false;
    for (size_t i = 0; i < text.size(); ++i) {
        if (i == 6) {
            if (text[i] != '.' || text.size() == 7) return false;
        } else if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    int h = (text[0] - '0') * 10 + text[1] - '0';
    int m = (text[2] - '0') * 10 + text[3] - '0';
    int s = (text[4] - '0') * 10 + text[5] - '0';
    if (h >= 24 || m >= 60 || s >= 60 || !ParseNumber(text, utc)) return false;
    unsigned ms = 0;
    for (size_t i = 7; i < 10; ++i) {
        ms = ms * 10 + (i < text.size() ? text[i] - '0' : 0);
    }
    utc_ms = (uint64_t)(h * 3600 + m * 60 + s) * 1000ULL + ms;
    return true;
}

/* ============================== GgaData ============================== */

GgaData::GgaData()
    : valid(false), position_valid(false), altitude_valid(false),
      geoid_valid(false), diff_age_valid(false), utc_ms(0), local_ms(0),
      utc(0.0), lat(0.0), lon(0.0), quality(0), sats(0), hdop(99.9f),
      alt(0.0), geoid_sep(0.0), diff_age(0.0f), station_id("") {
}

/* ============================== GgaParser ============================== */

GgaParser::GgaParser() {
}

void GgaParser::Reset() {
    m_line.clear();
    m_ready.clear();
}

/**
 * 把串口读到的一段字节喂进来。串口每次读到的长度不固定，
 * 可能只有半句，也可能一次好几句，所以必须自己按 '\n' 拼行。
 */
void GgaParser::Feed(const char *data, int len) {
    if (data == NULL || len <= 0) {
        return;
    }
    for (int i = 0; i < len; ++i) {
        char c = data[i];
        if (c == '$') {
            m_line.assign(1, c);  // 新句起点，同时从损坏或超长句恢复
        } else if (c == '\n') {
            if (!m_line.empty() && m_line[m_line.size() - 1] == '\r') {
                m_line.erase(m_line.size() - 1);
            }
            GgaData gga;
            if (ParseLine(m_line, gga)) {
                if (m_ready.size() >= GGA_MAX_READY) {
                    m_ready.pop_front();   // 上游消费不及时，丢最旧的
                }
                m_ready.push_back(gga);
            }
            m_line.clear();
        } else if (m_line.empty()) {
            continue;  // 只在 '$' 后收集，超长丢弃后不拼接尾部
        } else if (m_line.size() < GGA_MAX_LINE) {
            m_line.push_back(c);
        } else {
            m_line.clear();   // 超长且没有换行，判定为垃圾数据
        }
    }
}

bool GgaParser::Pop(GgaData &out) {
    if (m_ready.empty()) {
        return false;
    }
    out = m_ready.front();
    m_ready.pop_front();
    return true;
}

bool GgaParser::ChecksumOk(const std::string &line) {
    if (line.size() < 7 || line[0] != '$') {
        return false;
    }
    size_t star = line.rfind('*');
    if (star == std::string::npos || star + 3 != line.size() ||
        line.find('*') != star) {
        return false;
    }
    int hi = HexVal(line[star + 1]);
    int lo = HexVal(line[star + 2]);
    if (hi < 0 || lo < 0) {
        return false;
    }
    u8 sum = 0;
    for (size_t i = 1; i < star; ++i) {
        sum ^= (u8)line[i];
    }
    return sum == (u8)((hi << 4) | lo);
}

/**
 * ddmm.mmmm → 十进制度；dddmm.mmmm（经度）同理，因为度数是 value/100 的整数部分。
 * dir 为 S/W 时取负。分 >= 60 视为非法。
 */
bool GgaParser::ToDegree(const std::string &value, const std::string &dir, double &deg) {
    bool latitude = dir == "N" || dir == "S";
    if (!latitude && dir != "E" && dir != "W") return false;
    size_t digits = latitude ? 4 : 5;
    if (value.size() < digits) return false;
    for (size_t i = 0; i < value.size(); ++i) {
        if (i == digits && value[i] == '.' && i + 1 < value.size()) continue;
        if (value[i] < '0' || value[i] > '9' || i == digits) return false;
    }
    double raw;
    if (!ParseNumber(value, raw) || raw < 0.0 || raw > (latitude ? 9000.0 : 18000.0)) {
        return false;
    }
    int d = (int)(raw / 100.0);
    double m = raw - (double)d * 100.0;
    if (m < 0.0 || m >= 60.0) return false;
    deg = (double)d + m / 60.0;
    if (dir == "S" || dir == "W") deg = -deg;
    return true;
}

bool GgaParser::ParseLine(const std::string &line, GgaData &out) {
    if (!ChecksumOk(line)) {
        return false;
    }
    size_t star = line.rfind('*');
    std::string body = line.substr(1, star - 1);   // 去掉 '$' 和校验部分

    std::vector<std::string> f;
    SplitString(body, ',', f);
    const std::string &head = f[0];
    if (head.size() != 5 || head.compare(2, 3, "GGA") != 0 ||
        head[0] < 'A' || head[0] > 'Z' || head[1] < 'A' || head[1] > 'Z') {
        return false;
    }

    GgaData gga;
    gga.local_ms = NowMs();
    gga.sentence = line;
    if (f.size() != 15) {
        out = gga; // 已识别 GGA 的损坏字段也发布，避免保留旧固定解
        return true;
    }
    bool utc_ok = ParseUtc(f[1], gga.utc, gga.utc_ms);
    bool quality_ok = ParseInteger(f[6], 8, gga.quality);
    bool sats_ok = ParseInteger(f[7], 99, gga.sats);
    double hdop = 0.0;
    bool hdop_ok = ParseNumber(f[8], hdop) && hdop >= 0.0 && hdop <= FLT_MAX;
    if (hdop_ok) gga.hdop = (float)hdop;
    gga.position_valid = (f[3] == "N" || f[3] == "S") &&
                         (f[5] == "E" || f[5] == "W") &&
                         ToDegree(f[2], f[3], gga.lat) &&
                         ToDegree(f[4], f[5], gga.lon);
    gga.altitude_valid = ParseNumber(f[9], gga.alt) && f[10] == "M";
    gga.geoid_valid = ParseNumber(f[11], gga.geoid_sep) && f[12] == "M";
    double age = 0.0;
    gga.diff_age_valid = ParseNumber(f[13], age) && age >= 0.0 && age <= FLT_MAX;
    if (gga.diff_age_valid) gga.diff_age = (float)age;
    gga.station_id = f[14]; // GGA 第 14 字段：差分基站号

    bool no_fix = quality_ok && gga.quality == 0;
    bool empty_position = f[2].empty() && f[3].empty() && f[4].empty() && f[5].empty();
    bool empty_altitude = f[9].empty() && (f[10].empty() || f[10] == "M");
    gga.valid = utc_ok && quality_ok &&
                (sats_ok || (no_fix && f[7].empty())) &&
                (hdop_ok || (no_fix && f[8].empty())) &&
                (gga.position_valid || (no_fix && empty_position)) &&
                (gga.altitude_valid || (no_fix && empty_altitude));
    out = gga;
    return true;
}

/* ============================== GnssSerial ============================== */

GnssSerial::GnssSerial() : m_fd(-1) {
}

GnssSerial::~GnssSerial() {
    Close();
}

static int BaudToSpeed(int baudrate) {
    switch (baudrate) {
        case 4800:    return B4800;
        case 9600:    return B9600;
        case 19200:   return B19200;
        case 38400:   return B38400;
        case 57600:   return B57600;
        case 115200:  return B115200;
        case 230400:  return B230400;
        case 460800:  return B460800;
#ifdef B921600
        case 921600:  return B921600;
#endif
        default:      return -1;
    }
}

bool GnssSerial::Open(const std::string &device, int baudrate) {
    Close();

    int speed = BaudToSpeed(baudrate);
    if (speed < 0) {
        LogN_R(TAG, "unsupported baudrate[%d]\n", baudrate);
        return false;
    }

    int fd = open(device.c_str(), O_RDWR | O_NOCTTY | O_CLOEXEC | O_NONBLOCK);
    if (fd < 0) {
        LogN_R(TAG, "open[%s] failed[%s]\n", device.c_str(), strerror(errno));
        return false;
    }

    struct termios tty;
    memset(&tty, 0, sizeof(tty));
    if (tcgetattr(fd, &tty) != 0) {
        LogN_R(TAG, "tcgetattr[%s] failed[%s]\n", device.c_str(), strerror(errno));
        close(fd);
        return false;
    }

    cfmakeraw(&tty);                 // 关掉回显、规范模式、字符转换
    cfsetispeed(&tty, (speed_t)speed);
    cfsetospeed(&tty, (speed_t)speed);

    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | CSTOPB | CRTSCTS | CSIZE);
    tty.c_cflag |= CS8;              // 8N1
    tty.c_cc[VMIN]  = 0;             // 配合 select 使用，read 不阻塞
    tty.c_cc[VTIME] = 0;

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        LogN_R(TAG, "tcsetattr[%s] failed[%s]\n", device.c_str(), strerror(errno));
        close(fd);
        return false;
    }

    // 只在打开时清一次；运行期间绝不能 flush，否则会把正在到达的 NMEA 冲掉
    tcflush(fd, TCIOFLUSH);

    m_fd = fd;
    LogN_Y(TAG, "open[%s] baud[%d] ok\n", device.c_str(), baudrate);
    return true;
}

void GnssSerial::Close() {
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
}

int GnssSerial::Read(u8 *buf, int maxlen, int timeout_ms) {
    if (m_fd < 0 || buf == NULL || maxlen <= 0 || timeout_ms < 0) {
        errno = m_fd < 0 ? EBADF : EINVAL;
        return -1;
    }

    fd_set rset;
    FD_ZERO(&rset);
    FD_SET(m_fd, &rset);

    struct timeval tv;
    tv.tv_sec  = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    int ret = select(m_fd + 1, &rset, NULL, NULL, &tv);
    if (ret == 0) {
        return 0;                     // 超时，没有数据
    }
    if (ret < 0) {
        if (errno == EINTR) {
            return 0;
        }
        return -1;
    }

    ret = (int)read(m_fd, buf, (size_t)maxlen);
    if (ret < 0) {
        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;
        }
        return -1;
    }
    if (ret == 0) {
        errno = EIO;
        return -1;
    }
    return ret;
}

bool GnssSerial::WriteAll(const u8 *buf, int len, int timeout_ms) {
    if (m_fd < 0 || buf == NULL || len <= 0 || timeout_ms < 0) {
        errno = m_fd < 0 ? EBADF : EINVAL;
        return false;
    }

    uint64_t deadline = NowMs() + (uint64_t)timeout_ms;
    int off = 0;
    while (off < len) {
        if (NowMs() >= deadline) {
            errno = ETIMEDOUT;
            return false;
        }
        int n = (int)write(m_fd, buf + off, (size_t)(len - off));
        if (n > 0) {
            off += n;
            continue;
        }
        if (n < 0 && errno == EINTR) {
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            uint64_t now = NowMs();
            if (now >= deadline) {
                errno = ETIMEDOUT;
                return false;
            }
            int wait = (int)(deadline - now);
            fd_set wset;
            FD_ZERO(&wset);
            FD_SET(m_fd, &wset);
            struct timeval tv;
            tv.tv_sec  = wait / 1000;
            tv.tv_usec = (wait % 1000) * 1000;
            int ret = select(m_fd + 1, NULL, &wset, NULL, &tv);
            if (ret < 0 && errno != EINTR) return false;
            if (ret == 0) {
                errno = ETIMEDOUT;
                return false;
            }
            continue;
        }
        if (n == 0) errno = EIO;
        return false;
    }
    return true;
}
