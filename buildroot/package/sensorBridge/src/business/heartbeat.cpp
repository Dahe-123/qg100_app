


#include "business/heartbeat.h"
#include "business/cmd.h"
#include "basic/auto_print.h"
#include "interface/json_interface.h"
#include "business/module_manage.h"
#include "config/config.h"


#undef TAG
#define TAG "hb:"

ThreadHeartBeat::ThreadHeartBeat(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag)
      : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, monitor_flag) {
    };

s32 ThreadHeartBeat::Run(void* argc) {
    HeartBeatManager* hb_mananger = HeartBeatManager::GetInstance();
    MqttManager* mqtt_manager = MqttManager::GetInstance();
    void* mqtt_obj_hb = mqtt_manager->RegisterMqttObject();
    hb_mananger->SetMqttObject(mqtt_obj_hb);
    hb_mananger->PowerOnInit();
    LogN_Y(TAG, "Heartbeat starting main loop\n");
    while (1) {
        Clear();
        hb_mananger->Run();
        SleepMSec(100);
    }
    return 0;
}


HeartBeatManager* HeartBeatManager::m_instance = nullptr;

HeartBeatManager::HeartBeatManager() {
    m_register_status = false;
    m_prefix = "v1/devices/me/rpc/response/";
    m_register_reply_flag = false;
}

HeartBeatManager::~HeartBeatManager() {

}

void HeartBeatManager::SetRegisterReply(int flag) {
    m_register_reply_flag = (flag == 1) ? true : false;
}

void HeartBeatManager::GetRegisterReply(bool &flag) {
    flag = m_register_reply_flag;
}


HeartBeatManager* HeartBeatManager::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<HeartBeatManager>::Instance();
    }
    return m_instance;
}

void HeartBeatManager::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

s32 HeartBeatManager::PowerOnInit() {
    DeviceConfig g_params;
    Config* config = Config::GetInstance();
    config->getConfig(g_params);
    
    m_interval = g_params.heartbeat.interval;
    m_timer.Reset(Timer::TIMER_SEC, m_interval);
    return 1;
}


void HeartBeatManager::Trigger(MqttFrame &one_frame) {
    //MutexGuard lock(m_lock);
    //m_frame_list.push_back(one_frame);
}

void HeartBeatManager::Run() {
    if(!m_register_status) {
        if(DevRegister() > 0) {
            LogN(TAG, "register success\n");
            m_register_status = true;
        } else {
            LogN(TAG, "register failed\n");
            SleepMSec(3000);
            return;
        }
    }

    if(m_timer.IsEnd() && m_register_status) {
        if(DevHeartBeat() > 0) {
            //LogN(TAG, "heart beat success\n");
            m_timer.Reset(Timer::TIMER_SEC, m_interval);
        } else {
            LogN(TAG, "heart beat failed\n");
            m_timer.Reset(Timer::TIMER_SEC, 3);
            return;
        }
        

    }

}

s32 HeartBeatManager::DevRegister() {
    JsonObject json;
    RegisterReqParams params;

    std::string imei, dev_name, iccid;
    SensorInfo* sensor_read = SensorInfo::GetInstance();
    sensor_read->Getvalue(imei, dev_name, iccid);
    params.imei = imei;
    params.iccid = iccid;

    params.deviceName = dev_name;
    params.deviceType = "BOARD";
    MqttMessage msg = MqttBuilder::buildRegister(params);

    JsonObject send_json;
    JsonObject recv_json;
    JsonCommonrInterface register_interface(m_msg_handle, "register");
    register_interface.encodeCmdReq(send_json, msg);

    MqttManager* mqtt_manager = MqttManager::GetInstance();

    std::string topic = m_prefix + dev_name;
    s32 ret = mqtt_manager->Send(m_msg_handle, topic, send_json);
    //ret = mqtt_manager->Recv(m_msg_handle, recv_json, 10000);
    // LogN("json", "recv ret:%d\n", ret);
    // if(ret != 1) {
    //     return ret;
    // }
    //ret = register_interface.decodeCmdRes(recv_json, msg);

    SleepMSec(3000);
    bool flag = false;
    GetRegisterReply(flag);
    return flag ? 1 : -1;
}

s32 HeartBeatManager::DevHeartBeat() {
    JsonObject json;
    PackageReqParams params;

    std::string imei, dev_name, iccid;
    SensorInfo* sensor_read = SensorInfo::GetInstance();
    sensor_read->Getvalue(imei, dev_name, iccid);
    params.imei = imei;

    MqttMessage msg = MqttBuilder::buildPackage(params);

    JsonObject send_json;
    JsonObject recv_json;
    JsonCommonrInterface register_interface(m_msg_handle, "package");
    register_interface.encodeCmdReq(send_json, msg);

    MqttManager* mqtt_manager = MqttManager::GetInstance();

    std::string topic = m_prefix + dev_name;
    s32 ret = mqtt_manager->Send(m_msg_handle, topic, send_json);
    // ret = mqtt_manager->Recv(m_msg_handle, recv_json, 10000);//心跳是没有回复的
    // LogN("json", "recv ret:%d\n", ret);
    // if(ret != 1) {
    //     return ret;
    // }

    // ret = register_interface.decodeCmdRes(recv_json, msg);
    return ret;
}





