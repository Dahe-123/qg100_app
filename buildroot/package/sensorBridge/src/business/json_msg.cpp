

#include "business/json_msg.h"
#include "interface/json_interface.h"
#include "business/module_manage.h"
#include "business/step_manage.h"
#include "business/heartbeat.h"
#include "business/debug_cmd.h"
#include "business/ntrip_manage.h"
#include "config/config.h"
#include <cmath>

#undef TAG
#define TAG "JSON:"

s32 AppMsgProc(void* mqtt_obj, MqttFrame& recv_frame) {
    try {
        if(recv_frame.type == PT_JSON){
            JsonMsgProc(mqtt_obj, recv_frame);
        }
    } catch (const std::exception& e) {
        LogN_Y(TAG, "AppMsgProc exception: %s\n", e.what());
        LogN(TAG, "AppMsgProc exception topic[%s] [%s]\n", recv_frame.topic.c_str(), recv_frame.json_ptr->ToString().c_str());
        return -1;
    } catch (...) {
        LogN(TAG, "AppMsgProc unknown exception topic[%s] [%s]\n", recv_frame.topic.c_str(), recv_frame.json_ptr->ToString().c_str());
        return -1;
    }
    return 0;
}

int IsTopicForThisDevice(const std::string& topic) {
    std::string imei, device_name, iccid;
    SensorInfo* sensor_read = SensorInfo::GetInstance();
    sensor_read->Getvalue(imei, device_name, iccid);

    // 方法1：检查 topic 末尾是否以设备名结尾
    if (topic.length() >= device_name.length() &&
        topic.compare(topic.length() - device_name.length(), device_name.length(), device_name) == 0) {
        return 1;
    }
    
    // 方法2：检查设备名前后是否有分隔符
    size_t pos = topic.find(device_name);
    if (pos != std::string::npos) {
        // 检查设备名前后的字符，确保是独立的单词
        char prev = (pos > 0) ? topic[pos - 1] : '/';
        char next = (pos + device_name.length() < topic.length()) ? topic[pos + device_name.length()] : '/';
        
        if ((prev == '/' || prev == '-') && (next == '/' || next == '\0')) {
            return 1;
        }
    }
    
    return 0;
}

s32 JsonMsgProc(void* mqtt_obj, MqttFrame& recv_frame) {
    MqttMessage msg;
    LogN(TAG, "AppMsgProc topic[%s] [%s]\n", recv_frame.topic.c_str(), recv_frame.json_ptr->ToString().c_str());
    if(IsTopicForThisDevice(recv_frame.topic) == 0) {
        LogN(TAG, "topic is not for this device\n");
        return -1;
    }

    JsonCommonrInterface comm_interface(mqtt_obj, "common");
    if (recv_frame.json_ptr) {
        if(comm_interface.decodeAndGet(*recv_frame.json_ptr, msg) >= 0) {
            if(msg.method == "ED330") {
                ED330Ctrl* ed330_ctrl = ED330Ctrl::GetInstance();
                ed330_ctrl->Trigger(std::stoi(msg.params["sensorSta"]));
            }
            if(msg.method == "cam_power") {
                CameraCtrl* camera_ctrl = CameraCtrl::GetInstance();
                camera_ctrl->Trigger(std::stoi(msg.params["camSta"]));
            }

            if(msg.method == "fan") {
                FengsanCtrl* fan_ctrl = FengsanCtrl::GetInstance();
                fan_ctrl->Trigger(std::stoi(msg.params["camSta"]));
                LightCtrl* light_ctrl = LightCtrl::GetInstance();
                light_ctrl->Trigger(std::stoi(msg.params["camSta"]));
            }

            if (msg.method == "rtk_power") {
                ThreadNtrip* ntrip = ThreadNtrip::GetInstance();
                int power = msg.params.count("power") ? std::stoi(msg.params["power"]) : -1;
                bool accepted = ntrip && (power == 0 || power == 1);
                if (accepted) {
                    ntrip->SetPowerEnabled(power == 1);
                }

                SensorInfo* sensor_read = SensorInfo::GetInstance();
                std::string imei, device_name, iccid;
                sensor_read->Getvalue(imei, device_name, iccid);

                JsonObject response;
                JsonObject params;
                response.Add("method", "rtk_power");
                params.Add("imei", imei);
                params.Add("msgCode", accepted ? 1 : -1);
                response.Add("params", params);

                std::string response_topic = "v1/devices/me/rpc/response/" + device_name;
                MqttManager::GetInstance()->Send(mqtt_obj, response_topic, response);
            }

            if (msg.method == "rtk_measure") {
                ThreadNtrip* ntrip = ThreadNtrip::GetInstance();
                bool accepted = ntrip && ntrip->RequestRtkMeasure();

                SensorInfo* sensor_read = SensorInfo::GetInstance();
                std::string imei, device_name, iccid;
                sensor_read->Getvalue(imei, device_name, iccid);

                JsonObject response;
                JsonObject params;
                response.Add("method", "rtk_measure");
                params.Add("imei", imei);
                params.Add("msgCode", accepted ? 1 : -1);
                response.Add("params", params);

                std::string response_topic = "v1/devices/me/rpc/response/" + device_name;
                MqttManager::GetInstance()->Send(mqtt_obj, response_topic, response);
            }

            if (msg.method == "set_water_offset") {
                double datum_offset = 0.0;
                double antenna_to_water = 0.0;
                bool valid = msg.params.count("datum_offset") &&
                             msg.params.count("antenna_to_water");
                if (valid) {
                    datum_offset = std::stod(msg.params["datum_offset"]);
                    antenna_to_water = std::stod(msg.params["antenna_to_water"]);
                    valid = std::isfinite(datum_offset) && std::isfinite(antenna_to_water);
                }

                bool saved = valid && Config::GetInstance()->setWaterConfig(
                    datum_offset, antenna_to_water);

                SensorInfo* sensor_read = SensorInfo::GetInstance();
                std::string imei, device_name, iccid;
                sensor_read->Getvalue(imei, device_name, iccid);

                JsonObject response;
                JsonObject params;
                response.Add("method", "set_water_offset");
                params.Add("imei", imei);
                params.Add("msgCode", saved ? 1 : -1);
                if (saved) {
                    params.Add("datum_offset", (f64)datum_offset);
                    params.Add("antenna_to_water", (f64)antenna_to_water);
                }
                response.Add("params", params);

                std::string response_topic = "v1/devices/me/rpc/response/" + device_name;
                MqttManager::GetInstance()->Send(mqtt_obj,
                    response_topic, response);
            }
            if(msg.method == "surveillance") {
                Camera2Ctrl* camera2_ctrl = Camera2Ctrl::GetInstance();
                camera2_ctrl->Trigger(std::stoi(msg.params["surveillance"]), 1);
            }
    
            if(msg.method == "surveillance-2") {
                Camera2Ctrl* camera2_ctrl = Camera2Ctrl::GetInstance();
                camera2_ctrl->Trigger(std::stoi(msg.params["surveillance-2"]), 2);
            }

            if(msg.method == "get_sensor_data" || msg.method == "get_sensor") {
                BY48Ctrl* by48_step_ctrl = BY48Ctrl::GetInstance();
                by48_step_ctrl->Trigger();

                SensorInfo* sensor_read = SensorInfo::GetInstance();
                sensor_read->Trigger();
            }
            // 移到cat1模组
            // if(msg.method == "register") {
            //     HeartBeatManager* hb_mananger = HeartBeatManager::GetInstance();
            //     LogN(TAG, "register reply\n");
            //     hb_mananger->SetRegisterReply(std::stoi(msg.params["msgCode"]));
            // }
            // if(msg.method == "debug") {
            //     RunCmd* cmd = RunCmd::GetInstance();
            //     cmd->Trigger(msg.params["msg"]);
            // }
        }

    } else {
        LogN("json", "json_ptr is null\n");
        return -1;
    }

    return 0;

}