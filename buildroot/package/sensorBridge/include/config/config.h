

#ifndef _CONFIG_H
#define _CONFIG_H


#include "basic/auto_cjson.h"


#define VERSION "2026-12-23 v1.0.0.11"//修正了RTK采集的全新逻辑哦
#define APP_NAME "sensorBridge"


#define MQTT_IP "172.17.0.1"
#define MQTT_PORT 1883
#define DEFAULT_CONFIG_PATH     "/data/app/" APP_NAME "/cfg/config.json"


// 心跳
struct HeartConfig {
    int interval;                // 心跳间隔
};

// MQTT 配置
struct MqttConfig {
    std::string ip;          // MQTT 服务器 IP
    int port;                // 端口号
    std::string username;    // 用户名
    std::string password;    // 密码
};

// CORS / RTK 差分配置
// 注意：板上旧 config.json 没有这一段，下面必须给默认值，否则字段全是空/0
struct NtripConfig {
    bool        enable          = false;              // 总开关
    std::string device          = "/dev/ttyS4";       // RS-485_4
    int         baudrate        = 115200;
    int         power_channel   = 9;                  // 12V out9 给 RTK 供电
    int         power_delay_ms  = 3000;               // 上电到串口出流的等待
    std::string host            = "";                 // CORS 地址
    int         port            = 2101;               // CORS 端口
    std::string mount           = "";                 // 挂载点
    std::string user            = "";
    std::string password        = "";
    double      lat             = 0.0;                // 静态坐标（固定解后取平均）
    double      lon             = 0.0;
    double      height          = 0.0;
    int         gga_interval_ms = 10000;              // 向 CORS 上报 GGA 的周期
    int         local_port      = 2102;               // str2str 本地 TCP
    int         min_quality     = 4;                  // 只认 RTK 固定解
    int         report_interval_ms = 5000;            // 上报周期（阶段 D 用）
};

// 水位计算配置
struct WaterConfig {
    double datum_offset = 9.79;      // 基准面偏移，米
    double antenna_to_water = 0.278; // 天线到水面的距离，米
};

// 步进电机Duty 配置
struct StepperDuty {
    int value;                // duty
};

// debug网口 配置
struct EthConfig {
    bool enable;              // 是否启用
    int port;                // eth号（1-4）
};

// 串口设备配置（电池、光照、温湿度共用）
struct SerialDeviceConfig {
    std::string device;      // 串口设备路径，如 "/dev/ttyS1"
    int baudrate;            // 波特率
    std::string parity;      // 校验位："N"=无, "E"=偶, "O"=奇
    int addr;                // Modbus 地址
    int power;               // 电源控制 GPIO 引脚号
};

// 风扇配置
struct FanConfig {
    int power;               // 电源控制 GPIO 引脚号
};

// 激光配置
struct LaserConfig {
    int power;               // 电源控制 GPIO 引脚号
};

// 相机配置
struct CameraConfig {
    int power;               // 电源控制 GPIO 引脚号
};

// 加热传感器配置
struct HeatingConfig {
    int power;               // 电源控制 GPIO 引脚号
};

// 完整设备配置
struct DeviceConfig {
    HeartConfig heartbeat;              // 心跳
    MqttConfig mqtt;                    // MQTT 配置
    NtripConfig ntrip;                  // CORS / RTK 差分
    WaterConfig water;                  // 水位计算参数
    StepperDuty duty;                    // Duty 配置
    EthConfig debug;                    // 调试网口 配置
    SerialDeviceConfig battery;         // 外部电池
    SerialDeviceConfig light;           // 光照传感器
    SerialDeviceConfig temperature;     // 温湿度传感器
    FanConfig fan;                      // 风扇
    LaserConfig laser;                  // 激光
    CameraConfig camera;                // 相机
    HeatingConfig heating;              // 加热传感器
};

class Config {
private:
    DeviceConfig m_config;
    int configDefaultPara();
    int loadConfig();

    static Config* m_instance;

public:
    Config();
    int getConfig(DeviceConfig &config);
    bool setWaterConfig(double datum_offset, double antenna_to_water);
    static Config* GetInstance();
};






#endif