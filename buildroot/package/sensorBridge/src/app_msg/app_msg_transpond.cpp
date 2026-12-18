/****************************************************************
Copyright(c) 2021-2020 
文件名称:mqtt_transpond.cpp
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#include "app_msg/app_msg_transpond.h"

#undef TAG
#define TAG "MqttThread:"

MqttObject::MqttObject(bool report_flag, MqttManager* handle, u32 cache_num)
    : m_proc_report_flag(report_flag), m_thread_sync(new ThreadSync()), m_handle(handle), m_frames(cache_num),
      m_proto_type(PT_UNKNOWN), m_index(0), m_token("?") {
}

MqttObject::~MqttObject() {
    if (m_thread_sync) {
        delete m_thread_sync;
        m_thread_sync = nullptr;
    }
}

/*************************************************************/

MqttManager* MqttManager::m_instance = nullptr;
CirBuffer<MqttManager::MqttMessageCallBack> MqttManager::m_message_content(128);
ThreadSync* MqttManager::m_thread_sync = nullptr;
std::vector<std::string> MqttManager::m_active_frame_key;

MqttManager::MqttManager()
    : m_thread_report(nullptr), m_mqtt_link(nullptr) {
    m_mqtt_link = MqttLinkManager::GetInstance();
    m_thread_sync = new ThreadSync();
}

MqttManager::~MqttManager() {
    if (m_thread_report) {
        delete m_thread_report;
        m_thread_report = nullptr;
    }
    if (m_thread_sync) {
        delete m_thread_sync;
        m_thread_sync = nullptr;
    }
    for (auto& mqtt_obj : m_thread_list) {
        delete mqtt_obj;
        mqtt_obj = nullptr;
    }
}

MqttManager* MqttManager::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<MqttManager>::Instance();
    }
    return m_instance;
}

void* MqttManager::RegisterMqttObject(bool proc_report_flag) {
    MutexGuard lock(m_lock);
    MqttObject* obj = nullptr;
    if (proc_report_flag) { //处理主动上报的线程
        if (m_thread_report) {
            LogE_R(TAG, "Report Mqtt Should Be Only One！\n");
            return nullptr;
        }
        m_thread_report = new MqttObject(proc_report_flag, this, 128);
        return m_thread_report;
    }else {
        obj = new MqttObject(proc_report_flag, this, 3);
//        LogN(TAG, "Register Mqtt[%p]\n", obj)
        m_thread_list.push_back(obj);
        return obj;
    }
}

s32 MqttManager::UnRegisterMqttObject(void* mqtt_object) {
    MutexGuard lock(m_lock);
    if (mqtt_object == nullptr) {
        return -1;
    }
    MqttObject* obj = (MqttObject*)mqtt_object;
    if (obj->m_proc_report_flag == true) {
        LogE_R(TAG, "CAN NOT BE UNREGISTER REPORT MQTT！");
        return -1;
    }else {
        for (auto iter = m_thread_list.begin(); iter != m_thread_list.end(); ) {
            if (*iter == mqtt_object) {
                delete (*iter);
                iter = m_thread_list.erase(iter);
                return 0;
            }
            iter++;
        }
    }
    LogN_R(TAG, "MQTT[%p] NOT EXIST!",obj);
    return -1;
}

s32 MqttManager::RegisterExtActiveFrameTopic(std::vector<std::string>& topic_keys) {
    m_active_frame_key = topic_keys;
    return 0;
}

s32 MqttManager::Connect(const s8* mqtt_id, MessageCallback mes_callback, const s8* broker_ip, const s8* local_ip,
                         s32 port, s32 keepalive) {
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    return mqtt_link->Connect(mqtt_id, mes_callback, broker_ip, local_ip, port, keepalive);
}

s32 MqttManager::ConnectedWait() {
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    while (1) {
        if (mqtt_link->IsConnected() == true) {
            break;
        }
        SleepSec(1);
    }
    return 0;
}

s32 MqttManager::AddSubscribeTopic(std::vector<std::string>& topics) {
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    return mqtt_link->AddSubscribeTopic(topics);
}

s32 MqttManager::Send(const std::string& topic, JsonObject& json) {
    //LogD(TAG, "Mqtt send topic[%s] json[\n%s\n]\n", topic.c_str(), json.ToFormattedString().c_str());
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    std::string&& payload = json.ToString();
    s32 payload_len = payload.size();
    s32 ret = mqtt_link->Send(topic.c_str(), payload.c_str(), payload_len);
    if (ret < 0) {
        LogN_R(TAG, "send error");
        return -1;
    }
    return payload_len;
}

s32 MqttManager::Send(void* obj, std::string& topic, JsonObject& json) {
    MqttObject* object = (MqttObject*)obj;
    object->m_proto_type = PT_JSON;
    if (json.GetValueType("method") == cJSON_String) {
        json.Get("method", object->m_token);
    }
    else {
        s64 token = 0;
        json.Get("token", token);
        object->m_token = Convert::Figure2String(token);
    }
    LogN(TAG, "Mqtt send topic[%s] json[\n%s\n]\n", topic.c_str(), json.ToFormattedString().c_str());
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    std::string&& payload = json.ToString();
    s32 payload_len = payload.size();
    s32 ret = mqtt_link->Send(topic.c_str(), payload.c_str(), payload_len);
    if (ret < 0) {
        LogN_R(TAG, "send error");
        return -1;
    }
    return payload_len;
}

s32 MqttManager::SendJsonRaw(std::string& topic, JsonObject& json, char *json_buffer, int size) {
    LogN(TAG, "Mqtt send topic[%s] json[\n%s\n]\n", topic.c_str(), json_buffer);
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    s32 ret = mqtt_link->Send(topic.c_str(), json_buffer, size);
    if (ret < 0) {
        LogN_R(TAG, "send error");
        return -1;
    }
    return size;
}

s32 MqttManager::SendJsonRaw(void* obj, std::string& topic, JsonObject& json, char *json_buffer, int size) {
    MqttObject* object = (MqttObject*)obj;
    object->m_proto_type = PT_JSON;
    if (json.GetValueType("method") == cJSON_String) {
        json.Get("method", object->m_token);
    }
    else {
        s64 token = 0;
        json.Get("token", token);
        object->m_token = Convert::Figure2String(token);
    }
    LogN(TAG, "Mqtt send topic[%s] json[\n%s\n]\n", topic.c_str(), json_buffer);
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    s32 ret = mqtt_link->Send(topic.c_str(), json_buffer, size);
    if (ret < 0) {
        LogN_R(TAG, "send error");
        return -1;
    }
    return size;
}

s32 MqttManager::Send(const std::string& topic, void* payload, s32 payload_len) {
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    s32 ret = mqtt_link->Send(topic.c_str(), payload, payload_len);
    if (ret < 0) {
        LogN_R(TAG, "send error");
        return -1;
    }
    return payload_len;
}

s32 MqttManager::Send(void* obj, std::string& topic, void* payload, s32 payload_len) {
    MqttObject* object = (MqttObject*)obj;
    object->m_proto_type = PT_ASN;
    u8* index_position = &((u8*)payload)[1];
    object->m_index = *((u16*)(index_position));
    //LogD(TAG, "MQTT发送数据:topic[%s], index[%d], content(%d)[%s]\n", topic, object->m_index, payload_len, HEX2ASC((u8*)payload, payload_len));
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    s32 ret = mqtt_link->Send(topic.c_str(), payload, payload_len);
    if (ret < 0) {
        LogN_R(TAG, "send error");
        return -1;
    }
    return payload_len;
}

s32 MqttManager::Recv(void* obj, MqttFrame& recv_frame, u32 timeout) {
    MqttObject* object = (MqttObject*)obj;
    s32 read_len = 0;
    if (object->m_proc_report_flag) {   //主动上报
        //LogD_P(TAG, "主动上报等待接收\n");
        if (object->m_frames.Read(&recv_frame, 1)) { //处理积压的数据
            read_len = 1;
            //LogD_P(TAG, "收到主动上报的积压数据一帧\n");
        }
        else {
            if (object->m_thread_sync->Wait(timeout)) {
                if (object->m_frames.Read(&recv_frame, 1)) {
                    read_len = 1;
                    //LogD_P(TAG, "收到主动上报的等待数据一帧[%d]\n", read_len);
                }
                else {
                    // LogD_R(TAG, "主动上报异常，被唤醒却又没数据\n");
                }
            }
            else {
                //LogD_P(TAG, "主动上报等待超时\n");
            }
        }
    }
    else {  //发送接收
        //LogD_C(TAG, "非主动上报等待接收\n");
        if (object->m_thread_sync->Wait(timeout)) {
            while (1) {
                if (object->m_frames.Read(&recv_frame, 1)) {
                    if (object->m_proto_type == PT_ASN) {
                        if (object->m_index != recv_frame.index) {
                            LogD_P(TAG, "收到非主动上报的错位数据一帧index[%d]!=[%d]\n", object->m_index, recv_frame.index);
                            continue;
                        }
                        else {
                            read_len = 1;
                            break;
                        }
                    }
                    else if (object->m_proto_type == PT_JSON) {
                        if (object->m_token.compare(recv_frame.token) != 0) {
                            LogD_P(TAG, "收到非主动上报的错位数据一帧token[%s]!=[%s]\n", object->m_token.c_str(),
                                   recv_frame.token.c_str());
                            continue;
                        }
                        else {
                            read_len = 1;
                            break;
                        }
                    }
                    else {
                        read_len = -1;
                        break;
                    }
                }
                else {
                    LogD_R(TAG, "异常，被唤醒却又没数据\n");
                    break;
                }
            }
        }
        else {
            LogD_G(TAG, "非主动上报等待超时 帧序号[%d]\n", object->m_index);
        }
    }
    object->m_proto_type = PT_UNKNOWN;
    object->m_index = 0;
    object->m_token = "?";
    return read_len;
}

s32 MqttManager::Recv(void* obj, JsonObject& recv_json, u32 timeout) {
    s32 return_value = -1;
    MqttObject* object = (MqttObject*)obj;
    if (object->m_proc_report_flag) {
        LogE_R(TAG, "非主动上报句柄不可以调用此Recv函数\n");
        return -1;
    }
    MqttFrame recv_frame;
    if (object->m_thread_sync->Wait(timeout)) {
        while (1) {
            if (object->m_frames.Read(&recv_frame, 1)) {
                if (object->m_proto_type == PT_JSON) {
                    if (object->m_token.compare(recv_frame.token) != 0) {
                        LogD_P(TAG, "收到非主动上报的错位数据一帧token[%s]!=[%s]\n", object->m_token.c_str(),
                               recv_frame.token.c_str());
                        continue;
                    }
                    else {
                        recv_json = *recv_frame.json_ptr;
                        return_value = 1;
                        break;
                    }
                }
                else {
                    return_value = 0;
                    LogN(TAG, "调用json接收接口收到ASN格式数据\n");
                    continue;
                }
            }
            else {
                LogD_R(TAG, "异常，被唤醒却又没数据\n");
                return_value = -1;
                break;
            }
        }
    }
    else {
        LogD_G(TAG, "非主动上报等待超时 帧序号[%d]\n", object->m_index);
    }
    object->m_proto_type = PT_UNKNOWN;
    object->m_index = 0;
    object->m_token = "?";
    return return_value;
}

void* MqttManager::Recv(void* obj, s32& read_len, u32 timeout) {
    read_len = 0;
    void* return_value = nullptr;
    MqttObject* object = (MqttObject*)obj;
    if (object->m_proc_report_flag) {
        LogE_R(TAG, "非主动上报句柄不可以调用此Recv函数\n");
        return nullptr;
    }
    MqttFrame recv_frame;
    if (object->m_thread_sync->Wait(timeout)) {
        while (1) {
            if (object->m_frames.Read(&recv_frame, 1)) {
                if (object->m_proto_type == PT_ASN) {
                    if (object->m_index != recv_frame.index) {
                        LogD_P(TAG, "收到非主动上报的错位数据一帧index[%d]!=[%d]\n", object->m_index, recv_frame.index);
                        continue;
                    }
                    else {
                        read_len = recv_frame.length;
                        return_value = recv_frame.asn_ptr.get();
                        break;
                    }
                }
                else {
                    LogN(TAG, "调用ASN接收接口收到json格式数据\n");
                    continue;
                }
            }
            else {
                LogD_R(TAG, "异常，被唤醒却又没数据\n");
                break;
            }
        }
    }
    else {
        LogD_G(TAG, "非主动上报等待超时 帧序号[%d]\n", object->m_index);
    }
    object->m_proto_type = PT_UNKNOWN;
    object->m_index = 0;
    object->m_token = "?";
    return return_value;
}

s32 MqttManager::Stop() {
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    return mqtt_link->Stop();
}

s32 MqttManager::MqttRecvAndTranspond() {
    if (m_thread_sync->Wait(1000) == false) {
        return 0;
    }
    while (true) {
        MqttMessageCallBack single_frame;
        s32 ret = m_message_content.Read(&single_frame, 1);
        if (ret <= 0) {
            break;
        }
        MqttFrame frame;
        frame.topic = single_frame.topic;
        //asn格式
        if (frame.topic.find("v1/devices") != std::string::npos) {
            frame.type = PT_JSON;
            JsonDataTranspond(single_frame, frame);
        }else {
            frame.type = PT_ASN;
            AsnDataTranspond(single_frame, frame);
        }

        //else {
        //    LogN(TAG, "MQTT收到未知帧协议 topic[%s], payload[%d]\n", single_frame.topic.c_str(), single_frame.payload_len);
        //}
    }
    return 0;
}

s32 MqttManager::SetClientIdUserNamePassword(const s8* user_name, const s8* password) {
    MqttLinkManager* mqtt_link = MqttLinkManager::GetInstance();
    return mqtt_link->SetClientIdUserNamePassword(user_name, password);
}

void MqttManager::MyMessageCallback(Mosq* mosq, void* obj, const MosqMes* message) {
    if (message->payloadlen <= 0) {
        return;
    }
    if (m_message_content.GetSurplusLen() <= 0) {
        LogN(TAG, "底层Mqtt缓冲区已满 无法接收新的数据\n");
        return;
    }
    MqttMessageCallBack single_frame;
    single_frame.topic = message->topic;
    single_frame.payload_len = message->payloadlen;
    single_frame.payload.reset(new u8[message->payloadlen]);
    memcpy(single_frame.payload.get(), message->payload, message->payloadlen);
    m_message_content.Write(&single_frame, 1);
    m_thread_sync->WakeUp();
    return;
}

s32 MqttManager::AsnDataTranspond(MqttMessageCallBack& message, MqttFrame& mqtt_frame) {
    //先解析
    u8* payload = message.payload.get();
    u8 prm = (payload[0] & 0x01);
    mqtt_frame.index = *((u16*)(&payload[1]));
    mqtt_frame.length = message.payload_len;
    mqtt_frame.asn_ptr = message.payload;
    //去除交采的app协议打印
    if (message.topic.find("acMeter") == std::string::npos) {
        LogD(TAG, "Recv topic[%s] index[%d] payload[%d][%s]\n", message.topic.c_str(), mqtt_frame.index,
            message.payload_len, HEX2ASC(message.payload.get(), message.payload_len));
    }

    //转发
    MqttManager* mqtt_manager = MqttManager::GetInstance();
    if (prm) {  //启动帧（主动）
        //LogD_P(TAG, "该帧为主动上报,唤醒处理主动上报的线程\n");
        auto thread_report = mqtt_manager->GetReportThread();
        if (thread_report == nullptr) {
            LogN_P(TAG, "进程未注册主动上报，丢弃\n");
            return -1;
        }
        if (thread_report->m_frames.GetSurplusLen()) {
            //获得即将接入的位置，如果该位置有内存未释放，则进行释放
            auto& next_frame = thread_report->m_frames[thread_report->m_frames.Next()];
            // LogD_P(TAG, "缓冲区有剩余空间[%d],写入下标:[%d], 原指针:[%p]\n", thread_report->m_frames.GetSurplusLen(), thread_report->m_frames.Next(), next_frame.asn_content);
            thread_report->m_frames.Write(&mqtt_frame, 1);
            thread_report->m_thread_sync->WakeUp();
        }else {
            LogN(TAG, "主动上报缓冲区满，丢弃\n");
        }
    }
    else {
        //LogD_C(TAG, "该帧为非主动上报，唤醒处理该帧对应线程\n");
        auto& list = mqtt_manager->GetThreadList();
        //如果是非主动上报的，说明要找到对应的发送线程
        for (auto& obj : list) {
            //LogD_C(TAG, "index[%d---%d]\n", obj->m_index, mqtt_frame.index);
            if (obj->m_index == mqtt_frame.index) {
                //LogD_C(TAG, "找到满足条件的线程\n");
                if (obj->m_frames.GetSurplusLen()) {
                    //获得即将接入的位置，如果该位置有内存未释放，则进行释放
                    auto& next_frame = obj->m_frames[obj->m_frames.Next()];
                    //LogD_C(TAG, "缓冲区有剩余空间,写入下标:[%d], 原指针:[%p]\n", obj->m_frames.Next(), f.payload);
                    obj->m_frames.Write(&mqtt_frame, 1);
                    obj->m_thread_sync->WakeUp();
                    return 0;
                }
                else {
                    LogN_C(TAG, "非主动上报缓冲区满 丢弃\n");
                }
            }
        }
        LogN_R(TAG, "找不到对应发送帧 丢弃 topic[%s] content(%s)\n",
               mqtt_frame.topic.c_str(), HEX2ASC(mqtt_frame.asn_ptr.get(), mqtt_frame.length) );
    }
    return 0;
}

s32 MqttManager::JsonDataTranspond(MqttMessageCallBack& message, MqttFrame& mqtt_frame) {
    mqtt_frame.json_ptr.reset(new JsonObject((const s8*)message.payload.get()));
    //LogD(TAG, "json MyMessageCallback topic[%s] json[\n%s\n]\n", message.topic.c_str(),
    //     mqtt_frame.json_ptr->ToFormattedString().c_str());
    //先判断token是否是字符串
    if (mqtt_frame.json_ptr->GetValueType("method") == cJSON_String) {
        mqtt_frame.json_ptr->Get("method", mqtt_frame.token);
    }
    else {
        s64 token = 0;
        mqtt_frame.json_ptr->Get("token", token);
        mqtt_frame.token = Convert::Figure2String(token);
    }
    MqttManager* mqtt_manager = MqttManager::GetInstance();
    bool prm = ActiveFrameJudge(mqtt_frame.topic);
    LogN(TAG, "prm[%d]\n", prm);
    if (prm) {//启动帧（主动）
        auto thread_report = mqtt_manager->GetReportThread();
        if (thread_report == nullptr) {
            LogN_P(TAG, "该进程并未注册主动上报线程处理，该帧丢弃\n");
            return -1;
        }
        if (thread_report->m_frames.GetSurplusLen()) {
            //获得即将接入的位置，如果该位置有内存未释放，则进行释放
            auto& next_frame = thread_report->m_frames[thread_report->m_frames.Next()];
            // LogD_P(TAG, "缓冲区有剩余空间[%d],写入下标:[%d], 原指针:[%p]\n", thread_report->m_frames.GetSurplusLen(), thread_report->m_frames.Next(),
            //        next_frame.json_content);
            thread_report->m_frames.Write(&mqtt_frame, 1);
            thread_report->m_thread_sync->WakeUp();
        }
        else {
            LogN(TAG, "主动上报缓冲区满，无法压入接收报文\n");
        }
    }
    else {
        auto& list = mqtt_manager->GetThreadList();
        for (auto& obj : list) {
            //LogD_C(TAG, "index[%d---%d], label:[%d---%d]\n", obj->m_index, frame.index, obj->m_label, frame.label);
            if (0 == obj->m_token.compare(mqtt_frame.token)) {
                //LogD_C(TAG, "找到满足条件的线程\n");
                if (obj->m_frames.GetSurplusLen()) {
                    //获得即将接入的位置，如果该位置有内存未释放，则进行释放
                    auto& next_frame = obj->m_frames[obj->m_frames.Next()];
                    //LogD_C(TAG, "缓冲区有剩余空间,写入下标:[%d], 原指针:[%p]\n", obj->m_frames.Next(), f.payload);
                    obj->m_frames.Write(&mqtt_frame, 1);
                    obj->m_thread_sync->WakeUp();
                    return 0;
                }
                else {
                    LogN_C(TAG, "非主动上报缓冲区满，无法压入接收报文\n");
                    return -1;
                }
            }
        }
        LogN_R(TAG, "该JSON帧找不到发送对应线程，丢弃 topic[%s](%s)\n", mqtt_frame.token.c_str(),
               mqtt_frame.json_ptr->ToFormattedString().c_str());
    }
    return 0;
}

bool MqttManager::ActiveFrameJudge(std::string& topic) {
    for (auto& ext_topic : m_active_frame_key) {
        // 去掉末尾的 "/#" 通配符
        std::string prefix = ext_topic;
        size_t pos = prefix.find("/#");
        if (pos != std::string::npos) {
            prefix = prefix.substr(0, pos);
        }
        
        // 检查 topic 是否以该前缀开头
        if (topic.find(prefix) == 0) {
            return true;
        }
    }
    return false;
}

MqttObject* MqttManager::GetReportThread() {
    return m_thread_report;
}

std::vector<MqttObject*>& MqttManager::GetThreadList() {
    return m_thread_list;
}

/*************************************************************/

ThreadObjectMqttTranspond::ThreadObjectMqttTranspond(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag)
    : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, monitor_flag) {

}

ThreadObjectMqttTranspond::~ThreadObjectMqttTranspond() {

}

