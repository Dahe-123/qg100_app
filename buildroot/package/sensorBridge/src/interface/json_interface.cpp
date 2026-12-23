


#include "interface/json_interface.h"
#include <cmath>



JsonCommonrInterface::JsonCommonrInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonCommonrInterface::~JsonCommonrInterface() {
}

s32 JsonCommonrInterface::decodeCmdRes(JsonObject& json, MqttMessage &msg) {
    JsonObject body_json;
    std::string method;
    json.Get("method", method);
    if(method.compare(msg.method) != 0) {
        LogN("json", "decode error in_method[%s] except[%s]\n", method.c_str(), msg.method.c_str());
        return -1;
    }
    LogN("json", "decode method: %s\n", method.c_str());
    if(json.Get("params", body_json)) {
        int code = -1;
        body_json.Get("msgCode", code);
        if(code != 1) {
            LogN("json", "decode code error[%d]\n", code);
            return 0;
        }
    }
    else {
        LogN("json", "decode params error\n");
        return -1;
    }

    return 1;
}

s32 JsonCommonrInterface::decodeAndGet(JsonObject& json, MqttMessage &msg) {
    JsonObject body_json;
    std::string method;
    json.Get("method", method);
    LogN("json", "decode method: %s\n", method.c_str());
    msg.method = method;

    if (json.Get("params", body_json)) {
        // ---------- 单个参数格式 ----------
        int code = -1;
        std::string str = "";
        if (body_json.Get("sensorSta", code)) {
            msg.params["sensorSta"] = std::to_string(code);
        }
        if (body_json.Get("rtkSta", code)) {
            msg.params["rtkSta"] = std::to_string(code);
        }
        if (body_json.Get("power", code)) {
            msg.params["power"] = std::to_string(code);
        }
        if (body_json.Get("camSta", code)) {
            msg.params["camSta"] = std::to_string(code);
        }
        if (body_json.Get("msgCode", str)) {
            msg.params["msgCode"] = str;
        }
        if (body_json.Get("msg", str)) {
            msg.params["msg"] = str;
        }
        f64 numeric_value = 0.0;
        if (body_json.Get("datum_offset", numeric_value)) {
            msg.params["datum_offset"] = std::to_string(numeric_value);
        }
        if (body_json.Get("antenna_to_water", numeric_value)) {
            msg.params["antenna_to_water"] = std::to_string(numeric_value);
        }
        if (body_json.Get("surveillance", code)) {
            msg.params["surveillance"] = std::to_string(code);
        }
        if (body_json.Get("surveillance-2", code)) {
            msg.params["surveillance-2"] = std::to_string(code);
        }
        
    }

    return msg.params.size();
}

s32 JsonCommonrInterface::encodeCmdReq(JsonObject &send_json, MqttMessage &msg) {
    JsonObject body_json;

    send_json.Add("method", msg.method);
    for (const auto& pair : msg.params) {
        body_json.Add(pair.first, pair.second);
    }
    send_json.Add("params", body_json);
    return 0;
}


//-------------------------------------------
JsonED330Interface::JsonED330Interface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonED330Interface::~JsonED330Interface() {
}

s32 JsonED330Interface::decodeCmdRes(JsonObject& json, MqttMessage &msg) {
    JsonObject body_json;
    std::string method;
    json.Get("method", method);
    if(method.compare(msg.method) != 0) {
        LogN("json", "decode error in_method[%s] except[%s]\n", method.c_str(), msg.method.c_str());
        return -1;
    }
    LogN("json", "decode method: %s\n", method.c_str());
    if(json.Get("params", body_json)) {
        int code = -1;
        body_json.Get("msgCode", code);
        if(code != 1) {
            LogN("json", "decode code error[%d]\n", code);
            return 0;
        }
    }
    else {
        LogN("json", "decode params error\n");
        return -1;
    }

    return 1;
}

s32 JsonED330Interface::decodeAndGet(JsonObject& json, MqttMessage &msg) {
    JsonObject body_json;
    std::string method;
    json.Get("method", method);
    LogN("json", "decode method: %s\n", method.c_str());
    msg.method = method;
    if(json.Get("params", body_json)) {
        int code = -1;
        if(body_json.Get("sensorSta", code)) {
            msg.params["sensorSta"] = std::to_string(code);
        } else if(body_json.Get("camSta", code)) {
            msg.params["camSta"] = std::to_string(code);
        }
    }
    else {
        LogN("json", "decode params error\n");
        return -1;
    }

    return msg.params.size();
}

s32 JsonED330Interface::encodeCmdReq(JsonObject &send_json, MqttMessage &msg) {
    JsonObject body_json;

    send_json.Add("method", msg.method);

    body_json.Add("imei", msg.params["imei"]);
    body_json.Add("msgCode", std::stoi(msg.params["msgCode"]));
    body_json.Add("sensorSta", std::stoi(msg.params["sensorSta"]));

    send_json.Add("params", body_json);
    return 0;
}

//-------------------------------------------
JsonCameraInterface::JsonCameraInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

// JsonCameraInterface::~JsonCameraInterface()
JsonCameraInterface::~JsonCameraInterface() {
}

s32 JsonCameraInterface::decodeCmdRes(JsonObject& json, CamPowerRespParams &msg) {

    return 1;
}

s32 JsonCameraInterface::decodeAndGet(JsonObject& json, CamPowerRespParams &msg) {

    return 1;
}

s32 JsonCameraInterface::encodeCmdReq(JsonObject &send_json, CamPowerRespParams &msg) {
    JsonObject body_json;

    send_json.Add("method", m_app_name);

    body_json.Add("imei", msg.imei);
    body_json.Add("msgCode", msg.msgCode);
    body_json.Add("camSta", msg.camSta);

    body_json.Add("ntpStatus", msg.ntpStatus);
    body_json.Add("ntpTime", msg.ntpTime);

    send_json.Add("params", body_json);
    return 0;
}

//-------------------------------------------
JsonCamera2Interface::JsonCamera2Interface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonCamera2Interface::~JsonCamera2Interface() {
}

s32 JsonCamera2Interface::decodeCmdRes(JsonObject& json, CamPowerRespParams &msg) {

    return 1;
}

s32 JsonCamera2Interface::decodeAndGet(JsonObject& json, CamPowerRespParams &msg) {

    return 1;
}

s32 JsonCamera2Interface::encodeCmdReq(JsonObject &send_json, CamPowerRespParams &msg) {
    JsonObject body_json;

    send_json.Add("method", m_app_name);

    body_json.Add("imei", msg.imei);
    body_json.Add("msgCode", msg.msgCode);
    //body_json.Add("surveillance", msg.camSta);
    body_json.Add(m_app_name, msg.camSta);

    body_json.Add("ntpStatus", msg.ntpStatus);
    body_json.Add("ntpTime", msg.ntpTime);

    send_json.Add("params", body_json);
    return 0;
}


//-------------------------------------------
JsonFengInterface::JsonFengInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonFengInterface::~JsonFengInterface() {
}

s32 JsonFengInterface::decodeCmdRes(JsonObject& json, FengPowerRespParams &msg) {

    return 1;
}

s32 JsonFengInterface::decodeAndGet(JsonObject& json, FengPowerRespParams &msg) {

    return 1;
}

s32 JsonFengInterface::encodeCmdReq(JsonObject &send_json, FengPowerRespParams &msg) {
    JsonObject body_json;

    send_json.Add("method", m_app_name);

    body_json.Add("imei", msg.imei);
    body_json.Add("msgCode", msg.msgCode);
    body_json.Add("camSta", msg.camSta);

    send_json.Add("params", body_json);
    return 0;
}

//-------------------------------------------
JsonSensorDataInterface::JsonSensorDataInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonSensorDataInterface::~JsonSensorDataInterface() {
}

s32 JsonSensorDataInterface::decodeCmdRes(JsonObject& json, SensorData &msg) {


    return 1;
}

s32 JsonSensorDataInterface::decodeAndGet(JsonObject& json, SensorData &msg) {

    return 1;
}

s32 JsonSensorDataInterface::encodeCmdReq(JsonObject &send_json, SensorData &msg) {
    JsonObject body_json;

    send_json.Add("method", m_app_name);
    body_json.Add("imei", msg.imei);
    body_json.Add("camSta", msg.camSta);
    body_json.Add("sensorName",msg.sensorName);

    char temp_buf[16] = {0};
    snprintf(temp_buf, sizeof(temp_buf), "%.1f", msg.temperature);
    body_json.Add("temperature", temp_buf);

    temp_buf[16] = {0};
    snprintf(temp_buf, sizeof(temp_buf), "%.1f", msg.humidity);
    body_json.Add("humidity", temp_buf);

    temp_buf[16] = {0};
    snprintf(temp_buf, sizeof(temp_buf), "%.1f", msg.dewPoint);
    body_json.Add("dewPoint", temp_buf);
 
    //body_json.Add("temperature",msg.temperature);
    //body_json.Add("humidity",msg.humidity);
    //body_json.Add("dewPoint",msg.dewPoint);
    body_json.Add("lat_dir",msg.lat_dir);
    body_json.Add("latitude",msg.latitude);
    body_json.Add("latitude_f",msg.latitude_f);
    body_json.Add("long_dir",msg.long_dir);
    body_json.Add("longitude",msg.longitude);
    body_json.Add("longitude_f",msg.longitude_f);
    body_json.Add("soc",msg.soc);
    body_json.Add("lux",msg.lux);
    if(msg.altitude_valid) {
        body_json.Add("altitude-m", std::round(msg.altitude_m * 1000.0) / 1000.0);
    } else {
        body_json.AddNull("altitude-m");
    }
    send_json.Add("params", body_json);

    return 0;
}

s32 JsonSensorDataInterface::encodeCmdReqManual(char *buffer, int size, SensorData &msg) {
    char altitude_buf[64] = "null";
    if(msg.altitude_valid) {
        snprintf(altitude_buf, sizeof(altitude_buf), "%.3f", msg.altitude_m);
    }
    // 构造完整的 JSON 字符串
    int len = snprintf(buffer, size,
        "{"
        "\"method\": \"%s\","
        "\"params\": {"
            "\"imei\": \"%s\","
            "\"camSta\": %d,"
            "\"sensorName\": \"%s\","
            "\"temperature\": %.1f,"
            "\"humidity\": %.1f,"
            "\"dewPoint\": %.1f,"
            "\"lat_dir\": %d,"
            "\"latitude\": %d,"
            "\"latitude_f\": %.6f,"
            "\"long_dir\": %d,"
            "\"longitude\": %d,"
            "\"longitude_f\": %.6f,"
            "\"soc\": %d,"
            "\"luxSta\": %d,"
            "\"lux\": %d,"
            "\"altitude-m\": %s"
        "}"
        "}",
        m_app_name,
        msg.imei.c_str(),
        msg.camSta,
        msg.sensorName.c_str(),
        roundf(msg.temperature * 10.0f) / 10.0f,  // 26.8  //保留一位小数点
        roundf(msg.humidity * 10.0f) / 10.0f,     // 50.5
        roundf(msg.dewPoint * 10.0f) / 10.0f,     // 15.6
        msg.lat_dir,
        msg.latitude,
        msg.latitude_f,
        msg.long_dir,
        msg.longitude,
        msg.longitude_f,
        msg.soc,
        msg.luxSta,
        msg.lux,
        altitude_buf
    );

    return 0;
}

//-------------------------------------------
JsonGpsCellInterface::JsonGpsCellInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonGpsCellInterface::~JsonGpsCellInterface() {
}

s32 JsonGpsCellInterface::decodeCmdRes(JsonObject& json, GpsCellInfo &msg) {


    return 1;
}

s32 JsonGpsCellInterface::decodeAndGet(JsonObject& json, GpsCellInfo &msg) {
    JsonObject body_json;
    std::string method;
    json.Get("imei", msg.imei);
    json.Get("sim_in_place", msg.sim_in_place);
    json.Get("ccid", msg.ccid);
    json.Get("signal", msg.signal);
    json.Get("register_status", msg.register_status);
    json.Get("dial_status", msg.dial_status);
    return 1;
}

s32 JsonGpsCellInterface::encodeCmdReq(JsonObject &send_json, GpsCellInfo &msg) {

    return 0;
}

//-------------------------------------------
JsonGpsInfoInterface::JsonGpsInfoInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonGpsInfoInterface::~JsonGpsInfoInterface() {
}

s32 JsonGpsInfoInterface::decodeCmdRes(JsonObject& json, GpsData &msg) {


    return 1;
}

s32 JsonGpsInfoInterface::decodeAndGet(JsonObject& json, GpsData &msg) {
    JsonObject body_json;
    std::string method;
    json.Get("gps_fixed", msg.gps_fixed);
    json.Get("lat_dir", msg.lat_dir);
    json.Get("lat_int", msg.lat_int);
    json.Get("lat_float", msg.lat_float);
    json.Get("lon_dir", msg.lon_dir);
    json.Get("lon_int", msg.lon_int);
    json.Get("lon_float", msg.lon_float);
    return 1;
}

s32 JsonGpsInfoInterface::encodeCmdReq(JsonObject &send_json, GpsData &msg) {

    return 0;
}

//-------------------------------------------
JsonEthInterface::JsonEthInterface(void *msg_handle, const s8 *app_name, u32 timeout) : InterfaceAbstract(
        msg_handle, app_name, timeout) {
}

JsonEthInterface::~JsonEthInterface() {
}

s32 JsonEthInterface::decodeCmdRes(JsonObject& json, EthPowerRespParams &msg) {

    return 1;
}

s32 JsonEthInterface::decodeAndGet(JsonObject& json, EthPowerRespParams &msg) {

    return 1;
}

s32 JsonEthInterface::encodeCmdReq(JsonObject &send_json, EthPowerRespParams &msg) {
    JsonObject body_json;
    send_json.Add("method", m_app_name);

    body_json.Add("msgCode", msg.msgCode);
    body_json.Add("eth0", msg.eth0);
    body_json.Add("eth1", msg.eth1);
    body_json.Add("eth2", msg.eth2);
    body_json.Add("eth3", msg.eth3);
    body_json.Add("message", msg.message);

    send_json.Add("params", body_json);
    return 0;
}















