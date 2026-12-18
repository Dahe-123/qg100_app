

#ifndef _CONFIG_H
#define _CONFIG_H


#include "basic/auto_cjson.h"



#define VERSION "2026-11-11 v1.0.0.9"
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
    static Config* GetInstance();
};






#endif