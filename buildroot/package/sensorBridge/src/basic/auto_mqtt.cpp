/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_mqtt.cpp
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#include <memory>
#include <string.h>
#include "basic/auto_mqtt.h"
#include "basic/auto_exception.h"
#include "basic/auto_print.h"
#include "basic/auto_find.h"
#include "basic/auto_sleep.h"
#include "term_define.h"
#include "app_divide.h"
#include "app_msg/app_msg_transpond.h"

#undef TAG
#define TAG "Mqtt:"

MsgEssential::MsgEssential() {

}

MsgEssential::~MsgEssential() {

}

void MsgEssential::SetMsgParam(void* msg_handle, const s8* app_name) {
    m_msg_handle = msg_handle;
    m_app_name = app_name;
}

/*******************************************************/

MqttLinkManager* MqttLinkManager::m_instance = nullptr;

std::vector<std::string> MqttLinkManager::m_topic_list;

bool MqttLinkManager::m_connect_flag = false;

Mosq* MqttLinkManager::m_mqtt_handle = nullptr;

MqttLinkManager::MqttLinkManager() {
    m_allow_anonymous = true;
}

MqttLinkManager::~MqttLinkManager() {

}

MqttLinkManager* MqttLinkManager::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<MqttLinkManager>::Instance();
    }
    return m_instance;
}

s32 MqttLinkManager::Connect(const s8* mqtt_id, MessageCallback mes_callback, const s8* broker_ip, const s8* local_ip,
                             s32 port, s32 keepalive) {
    try {
        mosquitto_lib_init();
        m_mqtt_handle = mosquitto_new(mqtt_id, true, nullptr);
        if (m_mqtt_handle == nullptr) {
            throw CommonException(0, "mosquitto_new error[%s]", mqtt_id);
        }

        LogN_Y(TAG, "mqtt m_allow_anonymous[%d] name[%s] password[%s]\n", m_allow_anonymous, m_user, m_password);
        if(!m_allow_anonymous) {
            s32 ret = mosquitto_username_pw_set(m_mqtt_handle, m_user, m_password);
            if (MOSQ_ERR_SUCCESS != ret) {
                throw CommonException(0, "mosquitto_username_pw_set error[%s]", MqttLinkManager::MosquittoErrorCode2String(ret));
            }
        }



        mosquitto_connect_callback_set(m_mqtt_handle, MqttLinkManager::MyConnectCallback);
        mosquitto_disconnect_callback_set(m_mqtt_handle, MqttLinkManager::MyDisconnectCallback);
        mosquitto_message_callback_set(m_mqtt_handle, mes_callback);
        s32 ret = MOSQ_ERR_SUCCESS;
        while (1) {
            ret = mosquitto_connect_bind(m_mqtt_handle, broker_ip, port, keepalive, local_ip);
            if (MOSQ_ERR_SUCCESS != ret) {
                LogN(TAG, "%s\n", MosquittoErrorCode2String(ret));
                SleepMSec(2000);
                continue;
            }
            break;
        }
        //开启后台线程监控
        ret = mosquitto_loop_start(m_mqtt_handle);
        if (MOSQ_ERR_SUCCESS != ret) {
            throw CommonException(MosquittoErrorCode2String(ret), true);
        }
        while (1) {
            if (m_connect_flag) {
                LogN_Y(TAG, "mqtt connect success\n");
                break;
            }
            //LogN_Y(TAG, "wait for connect mqtt broker\n");
            SleepMSec(100);
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "%s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 MqttLinkManager::Send(const s8* topic, const void* payload, s32 payload_len) {
    s32 mid = 0;
    //LogD(TAG, "MqttManager::Send[%s](%s)\n", topic, HEX2ASC((u8*)payload, payload_len));
    s32 ret = mosquitto_publish(m_mqtt_handle, &mid, topic, \
                                payload_len, payload, DEFAULT_MQTT_QOS, 0);
    if (MOSQ_ERR_SUCCESS != ret) {
        LogN_R(TAG, "mosquitto_publish error", MosquittoErrorCode2String(ret));
        return -1;
    }
    return 0;
}

s32 MqttLinkManager::AddSubscribeTopic(std::vector<std::string>& topics) {
    m_topic_list = topics;
    return 0;
}

bool MqttLinkManager::IsConnected() {
    return m_connect_flag;
}

s32 MqttLinkManager::Stop() {
    try {
        s32 ret = mosquitto_disconnect(m_mqtt_handle);
        if (MOSQ_ERR_SUCCESS != ret) {
            throw CommonException(MosquittoErrorCode2String(ret));
        }
        ret = mosquitto_loop_stop(m_mqtt_handle, false);
        if (MOSQ_ERR_SUCCESS != ret) {
            throw CommonException(MosquittoErrorCode2String(ret));
        }
        mosquitto_destroy(m_mqtt_handle);
        mosquitto_lib_cleanup();
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogD_R(TAG, "%s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 MqttLinkManager::SetClientIdUserNamePassword(const s8* user_name, const s8* password) {
    m_allow_anonymous = false;
    
    strncpy(m_user, user_name, sizeof(m_user) - 1);
    m_user[sizeof(m_user) - 1] = '\0';
    
    strncpy(m_password, password, sizeof(m_password) - 1);
    m_password[sizeof(m_password) - 1] = '\0';
    return 0;
}

const s8* MqttLinkManager::MosquittoErrorCode2String(s32 err_code) {
    switch (err_code) {
    case MOSQ_ERR_CONN_PENDING:         return "MOSQ_ERR_CONN_PENDING";
    case MOSQ_ERR_SUCCESS:              return "成功";
    case MOSQ_ERR_NOMEM:                return "发生内存不足的情况";
    case MOSQ_ERR_PROTOCOL:             return "与代理通信时出现协议错误";
    case MOSQ_ERR_INVAL:                return "输入参数无效";
    case MOSQ_ERR_NO_CONN:              return "客户机未连接到代理";
    case MOSQ_ERR_CONN_REFUSED:         return "MOSQ_ERR_CONN_REFUSED";
    case MOSQ_ERR_NOT_FOUND:            return "MOSQ_ERR_NOT_FOUND";
    case MOSQ_ERR_CONN_LOST:            return "与代理的连接丢失";
    case MOSQ_ERR_TLS:                  return "MOSQ_ERR_TLS";
    case MOSQ_ERR_PAYLOAD_SIZE:         return "payloadlen太大";
    case MOSQ_ERR_NOT_SUPPORTED:        return "线程支持不可用";
    case MOSQ_ERR_AUTH:                 return "身份验证有效但未成功";
    case MOSQ_ERR_ACL_DENIED:           return "未授予访问权限";
    case MOSQ_ERR_UNKNOWN:              return "特定于应用程序的错误";
    case MOSQ_ERR_ERRNO:                return "系统调用返回错误";
    case MOSQ_ERR_EAI:                  return "MOSQ_ERR_EAI";
    case MOSQ_ERR_PROXY:                return "MOSQ_ERR_PROXY";
    default:                            return "unknown error code!";
    };
}

void MqttLinkManager::MyConnectCallback(Mosq* mosq, void* obj, s32 rc) {
    //在回调函数中，如果订阅失败，则线程会死机
    try {
        if (rc == 0) {
            LogD_Y(TAG, "mqtt broker connect success!\n");
            //链接成功后开始订阅
            s32 ret = 0;
            for (auto& topic : m_topic_list) {
                LogD_Y(TAG, "MQTT订阅主题[%s]\n", topic.c_str());
                s32 ret = mosquitto_subscribe(m_mqtt_handle, nullptr, topic.c_str(), DEFAULT_MQTT_QOS);
                if (MOSQ_ERR_SUCCESS != ret) {
                    throw CommonException(0, "MQTT订阅主题[%s]失败[%s]:", topic.c_str(), MosquittoErrorCode2String(ret));
                }
            }
            m_connect_flag = true;
            //m_topic_list.clear();
        }
        else {
            throw CommonException(0, "MQTT无法连接Broker,rc[%d]:", rc);
            //1 - connection refused(unacceptable protocol version)
            //2 - connection refused(identifier rejected)
            //3 - connection refused(broker unavailable)
            //4 - 255 - reserved for future use
        }
    }
    catch (ExceptionAbstract& obj) {
        LogD_R(TAG, "%s\n", obj.GetErrorMessage());
        return;
    }
}

void MqttLinkManager::MyDisconnectCallback(Mosq* mosq, void* obj, s32 rc) {
    m_connect_flag = false;
    if (rc == 0) {
        LogE_R(TAG, "Mqtt正常断链\n");
    }
    else {
        LogE_R(TAG, "Mqtt异常断链\n");
    }
}

/*********************************************************/

MqttRemoteLinkManager* MqttRemoteLinkManager::m_instance = nullptr;

Mosq* MqttRemoteLinkManager::m_mqtt_handle = nullptr;

std::vector<std::string> MqttRemoteLinkManager::m_topic_list;

bool MqttRemoteLinkManager::m_connect_flag = false;

MqttRemoteLinkManager::ConnectSuccCallBack MqttRemoteLinkManager::m_succ_connect_callback;

MqttRemoteLinkManager::DisconnectCallBack MqttRemoteLinkManager::m_disconnect_callback;

MqttRemoteLinkManager::RecvCallBack MqttRemoteLinkManager::m_recv_callback;

MqttRemoteLinkManager::MqttRemoteLinkManager() {

}

MqttRemoteLinkManager::~MqttRemoteLinkManager() {

}

MqttRemoteLinkManager* MqttRemoteLinkManager::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<MqttRemoteLinkManager>::Instance();
    }
    return m_instance;
}

s32 MqttRemoteLinkManager::SetClientIdUserNamePassword(const s8* mqtt_id, const s8* user_name, const s8* password) {
    try {
        mosquitto_lib_init();
        m_mqtt_handle = mosquitto_new(mqtt_id, true, nullptr);
        if (m_mqtt_handle == nullptr) {
            throw CommonException(0, "mosquitto_new error[%s]", mqtt_id);
        }
        s32 ret = mosquitto_username_pw_set(m_mqtt_handle, user_name, password);
        if (MOSQ_ERR_SUCCESS != ret) {
            throw CommonException(0, "mosquitto_username_pw_set error[%s]", MqttLinkManager::MosquittoErrorCode2String(ret));
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "%s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 MqttRemoteLinkManager::Connect(const ConnectSuccCallBack& connect_callback,
                                   const DisconnectCallBack& disconnect_callback,
                                   const RecvCallBack& recv_callback,
                                   const s8* broker_ip, s32 port, s32 keepalive) {
    try {
        m_succ_connect_callback = connect_callback;
        m_disconnect_callback = disconnect_callback;
        m_recv_callback = recv_callback;

        mosquitto_connect_callback_set(m_mqtt_handle, MqttRemoteLinkManager::MyConnectCallback);
        mosquitto_disconnect_callback_set(m_mqtt_handle, MqttRemoteLinkManager::MyDisconnectCallback);
        mosquitto_message_callback_set(m_mqtt_handle, MqttRemoteLinkManager::MyMessageCallback);
        s32 ret = MOSQ_ERR_SUCCESS;
        ret = mosquitto_connect_bind(m_mqtt_handle, broker_ip, port, keepalive, nullptr);
        if (MOSQ_ERR_SUCCESS != ret) {
            LogN(TAG, "远程 mosquitto_connect error %s\n", MqttLinkManager::MosquittoErrorCode2String(ret));
            return -1;
        }
        //开启后台线程监控
        ret = mosquitto_loop_start(m_mqtt_handle);
        if (MOSQ_ERR_SUCCESS != ret) {
            throw CommonException(MqttLinkManager::MosquittoErrorCode2String(ret), true);
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "%s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 MqttRemoteLinkManager::ConnectedWait() {
    while (1) {
        if (IsConnected() == true) {
            break;
        }
        SleepSec(1);
    }
    return 0;
}

void* MqttRemoteLinkManager::RegisterMqttObject(bool proc_report_flag) {
    /*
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
    */
}

bool MqttRemoteLinkManager::IsConnected() {
    return m_connect_flag;
}

s32 MqttRemoteLinkManager::AddSubscribeTopic(std::vector<std::string>& topics) {
    m_topic_list = topics;
    return 0;
}

s32 MqttRemoteLinkManager::Send(void* obj, std::string& topic, JsonObject& json) {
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

s32 MqttRemoteLinkManager::Send(const s8* topic, const void* payload, s32 payload_len) {
    s32 mid = 0;
    //LogD(TAG, "MqttManager::Send[%s](%s)\n", topic, HEX2ASC((u8*)payload, payload_len));
    s32 ret = mosquitto_publish(m_mqtt_handle, &mid, topic, \
                                payload_len, payload, DEFAULT_MQTT_QOS, 0);
    if (MOSQ_ERR_SUCCESS != ret) {
        LogN_R(TAG, "远程 mosquitto_publish error[%s]\n", MqttLinkManager::MosquittoErrorCode2String(ret));
        return -1;
    }
    return 0;
}

s32 MqttRemoteLinkManager::Recv(void* obj, JsonObject& recv_json, u32 timeout) {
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

void MqttRemoteLinkManager::MyConnectCallback(Mosq* mosq, void* obj, s32 rc) {
    //在回调函数中，如果订阅失败，则线程会死机
    try {
        if (rc == 0) {
            LogD_Y(TAG, "远程 mqtt broker connect success!\n");
            //链接成功后开始订阅
            s32 ret = 0;
            for (auto& topic : m_topic_list) {
                LogD_Y(TAG, "MQTT订阅主题[%s]\n", topic.c_str());
                s32 ret = mosquitto_subscribe(m_mqtt_handle, nullptr, topic.c_str(), DEFAULT_MQTT_QOS);
                if (MOSQ_ERR_SUCCESS != ret) {
                    throw CommonException(0, "MQTT订阅主题[%s]失败[%s]:", topic.c_str(),
                                          MqttLinkManager::MosquittoErrorCode2String(ret));
                }
            }
            m_connect_flag = true;
            m_succ_connect_callback();
        }
        else {
            throw CommonException(0, "远程 MQTT无法连接Broker,rc[%d]:", rc);
            //1 - connection refused(unacceptable protocol version)
            //2 - connection refused(identifier rejected)
            //3 - connection refused(broker unavailable)
            //4 - 255 - reserved for future use
        }
    }
    catch (ExceptionAbstract& obj) {
        LogD_R(TAG, "%s\n", obj.GetErrorMessage());
        return;
    }
}

void MqttRemoteLinkManager::MyDisconnectCallback(Mosq* mosq, void* obj, s32 rc) {
    m_connect_flag = false;
    if (rc == 0) {
        LogE_R(TAG, "远程 Mqtt正常断链\n");
    }
    else {
        LogE_R(TAG, "远程 mqtt异常断链\n");
    }
    m_disconnect_callback();
}

void MqttRemoteLinkManager::MyMessageCallback(Mosq* mosq, void* obj, const MosqMes* message) {
    m_recv_callback(message->topic, message->payload, message->payloadlen);
}
