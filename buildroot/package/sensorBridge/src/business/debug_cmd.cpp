

#include "business/debug_cmd.h"
#include "app_msg/app_msg_transpond.h"
#include "business/cmd.h"
#include "business/module_manage.h"
#include "interface/json_interface.h"
#include "basic/common_utils.h"
#include "basic/auto_print.h"


#undef TAG
#define TAG "debug:"

ThreadDebugObject::ThreadDebugObject(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag)
      : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, monitor_flag) {
    };

s32 ThreadDebugObject::Run(void* argc) {
    RunCmd* cmd = RunCmd::GetInstance();
    MqttManager* mqtt_manager = MqttManager::GetInstance();
    void* mqtt_obj_hb = mqtt_manager->RegisterMqttObject();
    cmd->SetMqttObject(mqtt_obj_hb);
    LogN_Y(TAG, "Debug starting main loop\n");
    while (1) {
        Clear();
        cmd->Run();
        SleepMSec(100);
    }
    return 0;
}


RunCmd* RunCmd::m_instance = nullptr;

RunCmd::RunCmd() {
    m_prefix = "v1/devices/me/rpc/response/";
}

RunCmd::~RunCmd() {

}


RunCmd* RunCmd::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<RunCmd>::Instance();
    }
    return m_instance;
}

void RunCmd::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void RunCmd::Trigger(const std::string &cmd) {
    MutexGuard lock(m_lock);
    m_cmd_queue.push_back(cmd);
}

void RunCmd::Run() {
    std::string one_cmd = "";
    {
        MutexGuard lock(m_lock);
        if (m_cmd_queue.empty()) {
            return;  // 队列为空，直接返回
        }
        one_cmd = m_cmd_queue.front();
        m_cmd_queue.pop_front();
    }
    LogN_Y(TAG, "process cmd[%s]\n", one_cmd.c_str());

    //先回复消息
    DebugRespParams params;
    std::string imei, dev_name, iccid;
    SensorInfo* sensor_read = SensorInfo::GetInstance();
    sensor_read->Getvalue(imei, dev_name, iccid);
    params.msg = one_cmd;
    MqttMessage msg = MqttBuilder::buildDebugResponse(params);

    JsonObject send_json;
    JsonCommonrInterface debug_interface(m_msg_handle, "debug");
    debug_interface.encodeCmdReq(send_json, msg);

    MqttManager* mqtt_manager = MqttManager::GetInstance();
    std::string topic = m_prefix + dev_name;
    s32 ret = mqtt_manager->Send(m_msg_handle, topic, send_json);

    //再处理业务
    std::string result = "";
    if(one_cmd == "reboot") {
      LogN(TAG, "reboot after 5s\n");
        SleepMSec(5000);
    }
    if(run_cmd_and_get_res(one_cmd.c_str(), result) != 0) {
        LogN(TAG, "process cmd[%s] failed\n", one_cmd.c_str());
    } else {
        LogN(TAG, "process cmd[%s] result[%s] success\n", one_cmd.c_str(), result.c_str());
    }

}

s32 RunCmd::DevRegister() {
    return 1;
}







