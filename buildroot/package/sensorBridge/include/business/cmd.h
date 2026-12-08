



#ifndef MQTT_CMD_H
#define MQTT_CMD_H

#include <string>
#include <map>

// ========== 1. 通用消息包装结构体 ==========
struct MqttMessage {
    std::string method;                    // "register", "package", "cam_power" 等
    std::map<std::string, std::string> params;  // 通用参数（字符串形式）
};

//传感器"ED330"电源回复结构体
struct ED330Response {
    std::string method;           // "ED330"
    struct Params {
        std::string imei;         // 设备编号
        int msgCode;              // 消息码：1 表示成功
        int sensorSta;            // 传感器状态
    } params;
};


//GPS cell_info
struct GpsCellInfo {
    std::string imei;              // IMEI 号，如 "860569063828001"
    int sim_in_place;              // SIM 卡是否在位，1=在位，0=不在位
    std::string ccid;              // ICCID 号，如 "898600f2092286002545"
    int signal;                    // 信号强度，如 29
    int register_status;           // 注册状态，1=已注册，0=未注册
    int dial_status;               // 拨号状态， 0 /* 未拨号 */    1 /* 拨号中 */  2 /* 已上线 (usb0 up) */
};

// gps_info
struct GpsData {
    int gps_fixed;           // GPS 是否定位成功，0=未定位，1=已定位
    std::string lat_dir;     // 纬度方向，N=北纬，S=南纬
    int lat_int;             // 纬度整数部分（度）
    double lat_float;        // 纬度小数部分（分的小数部分）
    std::string lon_dir;     // 经度方向，E=东经，W=西经
    int lon_int;             // 经度整数部分（度）
    double lon_float;        // 经度小数部分（分的小数部分）
};

// ========== 2. 公共部分 ==========

// 通用应答（所有带 msgCode 的应答都用这个）
struct MsgCodeResponse {
    int msgCode;  // 1=成功，其他=失败
};

// 传感器数据（sensor_data_update 和 get_sensor_data 共用）
struct SensorData {
    std::string imei;          // 设备编号
    int camSta;                // 摄像头电源状态 0/1
    std::string sensorName;    // 传感器名称 "SDTianHe-V1.0"
    float temperature;         // 温度
    float humidity;            // 湿度
    float dewPoint;            // 露点温度
    int lat_dir;               // 纬度方向标志 0/1
    int latitude;              // 纬度整数值 3123456
    float latitude_f;          // 纬度浮点值 31.23456
    int long_dir;              // 经度方向标志 0/1
    int longitude;             // 经度整数值 12123456
    float longitude_f;         // 经度浮点值 121.23456
    int soc;                   // 电池电量 0-100
    int luxSta;                // 光照传感器电源状态 0/1
    int lux;                 // 光照强度
    double altitude_m = 0.0;
    bool altitude_valid = false;
};

// ========== 3. 各 method 对应的参数结构体 ==========

// ---------- 3.1 设备注册 (register) ----------
struct RegisterReqParams {
    std::string deviceName;  // 设备名称，如 "AquaSeen-FX-220"
    std::string deviceType;  // 设备类型，如 "BOARD"
    std::string imei;        // 设备编号
    std::string iccid;       // SIM卡号
};
// 应答使用 MsgCodeResponse

// ---------- 3.2 心跳包 (package) ----------
struct PackageReqParams {
    std::string imei;  // 设备编号
};
// 应答使用 MsgCodeResponse

// ---------- 3.3 传感器数据上报 (sensor_data_update) ----------
// 请求使用 SensorData
// 应答使用 MsgCodeResponse

// ---------- 3.4 平台主动获取传感器数据 (get_sensor_data) ----------
// 平台下发请求（无参数）
// 设备应答使用 SensorData

// ---------- 3.5 摄像头电源控制 (cam_power) ----------
// 平台下发请求
struct CamPowerReqParams {
    int camSta;  // 1=开，0=关
};

// 设备应答
struct CamPowerRespParams {
    std::string imei;          // 设备编号
    int msgCode;               // 1=成功
    int camSta;                // 摄像头状态
    std::string ntpStatus;     // "success" 或失败信息
    std::string ntpTime;       // "2026-06-29 12:00:00"
};
// 平台回复使用 MsgCodeResponse

// ---------- 3.5 风扇控制 (cam_power) ----------
// 设备应答
struct FengPowerRespParams {
    std::string imei;          // 设备编号
    int msgCode;               // 1=成功
    int camSta;                // 风扇状态
};

// ---------- 3.6 传感器电源控制 (ED330) ----------
// 平台下发请求
struct Ed330ReqParams {
    int sensorSta;  // 1=开，0=关
};

// 设备应答
struct Ed330RespParams {
    std::string imei;      // 设备编号
    int msgCode;           // 1=成功
    int sensorSta;         // 传感器状态
};
// 平台回复使用 MsgCodeResponse

// ---------- 3.7 调试指令 (debug) ----------
// 平台下发请求
struct DebugReqParams {
    std::string msg;  // "reboot" 等调试命令
};

// 设备应答
struct DebugRespParams {
    std::string msg;  // 返回调试命令内容
};

// ---------- 3.8 相机拍照指令 (takePic) ----------
// 直接发给相机的指令（无参数）

// ---------- 3.9 网口电源控制 (eth_power) ----------
// 平台下发请求
struct EthPowerReqParams {
    uint8_t eth0;   // 网口0 电源开关：1=开，0=关
    uint8_t eth1;   // 网口1 电源开关：1=开，0=关
    uint8_t eth2;   // 网口2 电源开关：1=开，0=关
    uint8_t eth3;   // 网口3 电源开关：1=开，0=关
};

// 设备应答
struct EthPowerRespParams {
    int msgCode;               // 1=成功
    uint8_t eth0;   // 网口0 电源开关：1=开，0=关
    uint8_t eth1;   // 网口1 电源开关：1=开，0=关
    uint8_t eth2;   // 网口2 电源开关：1=开，0=关
    uint8_t eth3;   // 网口3 电源开关：1=开，0=关
    std::string message;     // "success" 或失败信息
};

// ========== 4. 外接设备地址常量 ==========
namespace DeviceAddress {
    const int BATTERY = 0x03;      // 电池地址
    const int LIGHT   = 0x04;      // 光照 lux 地址
    const int SENSOR  = 0x07;      // 温湿度露点设备地址
}

// ========== 5. 辅助函数：构建特定消息 ==========
namespace MqttBuilder {
    
    // 构建注册消息
    inline MqttMessage buildRegister(const RegisterReqParams& params) {
        MqttMessage msg;
        msg.method = "register";
        msg.params["deviceName"] = params.deviceName;
        msg.params["deviceType"] = params.deviceType;
        msg.params["imei"] = params.imei;
        msg.params["iccid"] = params.iccid;
        return msg;
    }
    
    // 构建心跳消息
    inline MqttMessage buildPackage(const PackageReqParams& params) {
        MqttMessage msg;
        msg.method = "package";
        msg.params["imei"] = params.imei;
        return msg;
    }
    
    // 构建传感器数据上报消息
    inline MqttMessage buildSensorDataUpdate(const SensorData& params) {
        MqttMessage msg;
        msg.method = "sensor_data_update";
        msg.params["imei"] = params.imei;
        msg.params["camSta"] = std::to_string(params.camSta);
        msg.params["sensorName"] = params.sensorName;
        msg.params["temperature"] = std::to_string(params.temperature);
        msg.params["humidity"] = std::to_string(params.humidity);
        msg.params["dewPoint"] = std::to_string(params.dewPoint);

        msg.params["lat_dir"] = std::to_string(params.lat_dir);
        msg.params["latitude"] = std::to_string(params.latitude);
        msg.params["latitude_f"] = std::to_string(params.latitude_f);
        msg.params["long_dir"] = std::to_string(params.long_dir);
        msg.params["longitude"] = std::to_string(params.longitude);
        msg.params["longitude_f"] = std::to_string(params.longitude_f);
        msg.params["soc"] = std::to_string(params.soc);
        msg.params["lux"] = std::to_string(params.lux);
        return msg;
    }
    
    // 构建主动获取传感器数据应答
    inline MqttMessage buildGetSensorDataResponse(const SensorData& params) {
        MqttMessage msg;
        msg.method = "get_sensor_data";
        msg.params["imei"] = params.imei;
        msg.params["camSta"] = std::to_string(params.camSta);
        msg.params["sensorName"] = params.sensorName;
        msg.params["temperature"] = std::to_string(params.temperature);
        msg.params["humidity"] = std::to_string(params.humidity);
        msg.params["dewPoint"] = std::to_string(params.dewPoint);
        msg.params["lat_dir"] = std::to_string(params.lat_dir);
        msg.params["latitude"] = std::to_string(params.latitude);
        msg.params["latitude_f"] = std::to_string(params.latitude_f);
        msg.params["long_dir"] = std::to_string(params.long_dir);
        msg.params["longitude"] = std::to_string(params.longitude);
        msg.params["longitude_f"] = std::to_string(params.longitude_f);
        msg.params["soc"] = std::to_string(params.soc);
        msg.params["lux"] = std::to_string(params.lux);
        return msg;
    }
    
    // 构建摄像头电源应答
    inline MqttMessage buildCamPowerResponse(const CamPowerRespParams& params) {
        MqttMessage msg;
        msg.method = "cam_power";
        msg.params["imei"] = params.imei;
        msg.params["msgCode"] = std::to_string(params.msgCode);
        msg.params["camSta"] = std::to_string(params.camSta);
        msg.params["ntpStatus"] = params.ntpStatus;
        msg.params["ntpTime"] = params.ntpTime;
        return msg;
    }
    
    // 构建传感器电源应答
    inline MqttMessage buildEd330Response(const Ed330RespParams& params) {
        MqttMessage msg;
        msg.method = "ED330";
        msg.params["imei"] = params.imei;
        msg.params["msgCode"] = std::to_string(params.msgCode);
        msg.params["sensorSta"] = std::to_string(params.sensorSta);
        return msg;
    }
    
    // 构建调试应答
    inline MqttMessage buildDebugResponse(const DebugRespParams& params) {
        MqttMessage msg;
        msg.method = "debug";
        msg.params["msg"] = params.msg;
        return msg;
    }
    
    // 构建通用 msgCode 应答（用于 register、package、cam_power 平台回复等）
    inline MqttMessage buildMsgCodeResponse(const std::string& method, int msgCode) {
        MqttMessage msg;
        msg.method = method;
        msg.params["msgCode"] = std::to_string(msgCode);
        return msg;
    }
}

// ========== 6. 辅助函数：解析特定消息 ==========
namespace MqttParser {
    
    // 解析通用 msgCode 应答
    inline MsgCodeResponse parseMsgCodeResponse(const MqttMessage& msg) {
        MsgCodeResponse resp;
        auto it = msg.params.find("msgCode");
        if (it != msg.params.end()) {
            resp.msgCode = std::stoi(it->second);
        } else {
            resp.msgCode = 0;  // 默认失败
        }
        return resp;
    }
    
    // 解析摄像头电源控制请求
    inline CamPowerReqParams parseCamPowerRequest(const MqttMessage& msg) {
        CamPowerReqParams params;
        auto it = msg.params.find("camSta");
        if (it != msg.params.end()) {
            params.camSta = std::stoi(it->second);
        }
        return params;
    }
    
    // 解析传感器电源控制请求
    inline Ed330ReqParams parseEd330Request(const MqttMessage& msg) {
        Ed330ReqParams params;
        auto it = msg.params.find("sensorSta");
        if (it != msg.params.end()) {
            params.sensorSta = std::stoi(it->second);
        }
        return params;
    }
    
    // 解析调试指令
    inline DebugReqParams parseDebugRequest(const MqttMessage& msg) {
        DebugReqParams params;
        auto it = msg.params.find("msg");
        if (it != msg.params.end()) {
            params.msg = it->second;
        }
        return params;
    }
}

#endif


