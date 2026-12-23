
#ifndef _GNSS_H
#define _GNSS_H

#include <stdint.h>
#include <deque>
#include <string>

#include "basic/basic_include_all.h"

/**
 * @brief 一条 GGA 语句的解析结果
 *
 * GGA 字段顺序（NMEA 0183）：
 * 0 $xxGGA  1 UTC  2 纬度  3 N/S  4 经度  5 E/W  6 质量  7 卫星数  8 HDOP
 * 9 高程  10 高程单位  11 大地水准面差距  12 单位  13 差分龄期  14 基站号
 */
struct GgaData {
    bool     valid;       // 格式和关键字段正确，不表示已有可用定位
    bool     position_valid;
    bool     altitude_valid;
    bool     geoid_valid;
    bool     diff_age_valid;
    uint64_t utc_ms;      // UTC 日内毫秒；仅 valid 时可用
    std::string sentence; // 原始 GGA（不含 CRLF），供诊断
    uint64_t local_ms;    // 本地收到该句的时间（单调时钟，毫秒）
    double   utc;         // hhmmss.ss
    double   lat;         // 十进制度，南纬为负
    double   lon;         // 十进制度，西经为负
    int      quality;     // 0=未定位 1=单点 2=差分 4=RTK固定 5=RTK浮动
    int      sats;        // 参与解算的卫星数
    float    hdop;        // 水平精度因子
    double   alt;         // GGA 海拔高（MSL），米，可为负
    double   geoid_sep;   // 大地水准面差距，米；椭球高 = alt + geoid_sep
    float    diff_age;    // 差分龄期，秒
    std::string station_id; // 基站号，GGA 第 14 字段

    GgaData();
    bool IsFixed() const { return valid && quality == 4 && position_valid && altitude_valid; }
};

/**
 * @brief GGA 流式解析器
 *
 * 串口每次读到的字节数不固定，可能半句、可能多句。Feed() 负责拼行，
 * Pop() 负责吐出已经解析好的完整语句，两者都不阻塞。
 */
class GgaParser {
public:
    GgaParser();

    void Reset();
    void Feed(const char *data, int len);
    bool Pop(GgaData &out);

private:
    static bool ParseLine(const std::string &line, GgaData &out);
    static bool ChecksumOk(const std::string &line);
    static bool ToDegree(const std::string &value, const std::string &dir, double &deg);

    std::string         m_line;    // 拼行缓冲（只保留未成行的半句）
    std::deque<GgaData> m_ready;   // 已解析完成、等待取走的语句
};

/**
 * @brief GNSS 串口（流式，非请求-响应）
 *
 * 与 light_sensor 那类 Modbus 串口不同：这里不能 tcflush，不能按帧等待，
 * 读用 select 超时，写带总超时，过期的 RTCM 宁可丢弃也不堵线程。
 */
class GnssSerial {
public:
    GnssSerial();
    ~GnssSerial();

    bool Open(const std::string &device, int baudrate);
    void Close();
    bool IsOpen() const { return m_fd >= 0; }

    // 返回 >0 读到的字节数，0 超时，<0 出错（errno 已保留）
    int  Read(u8 *buf, int maxlen, int timeout_ms);
    // 全部写完返回 true；超时/出错返回 false
    bool WriteAll(const u8 *buf, int len, int timeout_ms);

private:
    int m_fd;
};

#endif
