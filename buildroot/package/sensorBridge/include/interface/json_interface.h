



#ifndef _JSON_INTERFACE_H_
#define _JSON_INTERFACE_H_
#include "system_define.h"
#include "interface/interface_abstract.h"
#include "business/cmd.h"

//Common Interface
class JsonCommonrInterface : public InterfaceAbstract {
public:
    JsonCommonrInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonCommonrInterface();
    s32 decodeAndGet(JsonObject& json, MqttMessage &msg);
    s32 decodeCmdRes(JsonObject& json, MqttMessage &msg);
    s32 encodeCmdReq(JsonObject &send_json, MqttMessage &msg);

private:

};

//ED330
class JsonED330Interface : public InterfaceAbstract {
public:
    JsonED330Interface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonED330Interface();
    s32 decodeAndGet(JsonObject& json, MqttMessage &msg);
    s32 decodeCmdRes(JsonObject& json, MqttMessage &msg);
    s32 encodeCmdReq(JsonObject &send_json, MqttMessage &msg);

private:

};

//camera1
class JsonCameraInterface : public InterfaceAbstract {
public:
    JsonCameraInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonCameraInterface();
    s32 decodeAndGet(JsonObject& json, CamPowerRespParams &msg);
    s32 decodeCmdRes(JsonObject& json, CamPowerRespParams &msg);
    s32 encodeCmdReq(JsonObject &send_json, CamPowerRespParams &msg);

private:

};

//camera2
class JsonCamera2Interface : public InterfaceAbstract {
public:
    JsonCamera2Interface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonCamera2Interface();
    s32 decodeAndGet(JsonObject& json, CamPowerRespParams &msg);
    s32 decodeCmdRes(JsonObject& json, CamPowerRespParams &msg);
    s32 encodeCmdReq(JsonObject &send_json, CamPowerRespParams &msg);

private:

};

//feng
class JsonFengInterface : public InterfaceAbstract {
public:
    JsonFengInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonFengInterface();
    s32 decodeAndGet(JsonObject& json, FengPowerRespParams &msg);
    s32 decodeCmdRes(JsonObject& json, FengPowerRespParams &msg);
    s32 encodeCmdReq(JsonObject &send_json, FengPowerRespParams &msg);

private:

};


//get_sensor_data
class JsonSensorDataInterface : public InterfaceAbstract {
public:
    JsonSensorDataInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonSensorDataInterface();
    s32 decodeAndGet(JsonObject& json, SensorData &msg);
    s32 decodeCmdRes(JsonObject& json, SensorData &msg);
    s32 encodeCmdReq(JsonObject &send_json, SensorData &msg);
    s32 encodeCmdReqManual(char *buffer, int size, SensorData &msg);//用来控制float的小数点

private:

};

//get_gps_cell_info
class JsonGpsCellInterface : public InterfaceAbstract {
public:
    JsonGpsCellInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonGpsCellInterface();
    s32 decodeAndGet(JsonObject& json, GpsCellInfo &msg);
    s32 decodeCmdRes(JsonObject& json, GpsCellInfo &msg);
    s32 encodeCmdReq(JsonObject &send_json, GpsCellInfo &msg);

private:

};

//get_gps_info
class JsonGpsInfoInterface : public InterfaceAbstract {
public:
    JsonGpsInfoInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonGpsInfoInterface();
    s32 decodeAndGet(JsonObject& json, GpsData &msg);
    s32 decodeCmdRes(JsonObject& json, GpsData &msg);
    s32 encodeCmdReq(JsonObject &send_json, GpsData &msg);

private:

};

//eth controller
class JsonEthInterface : public InterfaceAbstract {
public:
    JsonEthInterface(void* msg_handle, const s8* app_name, u32 timeout = 5000);
    ~JsonEthInterface();
    s32 decodeAndGet(JsonObject& json, EthPowerRespParams &msg);
    s32 decodeCmdRes(JsonObject& json, EthPowerRespParams &msg);
    s32 encodeCmdReq(JsonObject &send_json, EthPowerRespParams &msg);

private:

};









#endif