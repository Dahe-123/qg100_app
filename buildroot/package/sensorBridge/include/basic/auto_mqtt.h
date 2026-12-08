/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_mqtt.h
创建作者:
创建日期:2020/03/02
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_MQTT_H_
#define _AUTO_MQTT_H_
#include <string>
#include <vector>
#include <functional>
#include "system_define.h"
#include "term_define.h"
#include "basic/auto_thread_sync.h"
#include "basic/auto_singleton.h"
#include "basic/auto_cirbuffer.h"
#include "basic/auto_mutex.h"
#include "basic/auto_array.h"
#include "mosquitto/mosquitto.h"
#include "basic/auto_cjson.h"

#define DEFAULT_MQTT_PORT       1883
#define DEFAULT_MQTT_KEEPALIVE  60
#define DEFAULT_MQTT_QOS        0

class MsgEssential {
public:
    MsgEssential();
    virtual ~MsgEssential();
    void SetMsgParam(void* msg_handle, const s8* app_name);
protected:
    void* m_msg_handle;             //消息句柄
    const s8* m_app_name;           //发送消息的app名称
};

//为符合命名规范，重新定义
typedef struct mosquitto Mosq;
typedef struct mosquitto_message MosqMes;

class MqttLinkManager {
public:
    using MessageCallback = void (*)(Mosq*, void*, const MosqMes*);

    ~MqttLinkManager();
    friend class Singleton<MqttLinkManager>;
    static MqttLinkManager* GetInstance();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:mqtt连接
    ********************************************************************/
    s32 Connect(const s8* mqtt_id, MessageCallback mes_callback, const s8* broker_ip = BROKER_IP,
                const s8* local_ip = LOCAL_IP, s32 port = DEFAULT_MQTT_PORT, s32 keepalive = DEFAULT_MQTT_KEEPALIVE);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:发送接口
    ********************************************************************/
    s32 Send(const s8* topic, const void* payload, s32 payload_len);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:添加订阅主题
    ********************************************************************/
    s32 AddSubscribeTopic(std::vector<std::string>& topics);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:返回是否已经连接
    ********************************************************************/
    bool IsConnected();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:停止MQTT服务器
    ********************************************************************/
    s32 Stop();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:mqtt错误码中文
    ********************************************************************/
    static const s8* MosquittoErrorCode2String(s32 err_code);

    s32 SetClientIdUserNamePassword(const s8* user_name, const s8* password);
private:
    MqttLinkManager();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:连接成功回调函数
    ********************************************************************/
    static void MyConnectCallback(Mosq* mosq, void* obj, s32 rc);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:断开连接回调函数
    ********************************************************************/
    static void MyDisconnectCallback(Mosq* mosq, void* obj, s32 rc);

    static MqttLinkManager* m_instance;
    static std::vector<std::string> m_topic_list;       //订阅主题列表
    static bool m_connect_flag;                         //连接成功标识
    static Mosq* m_mqtt_handle;                         //mqtt句柄
    bool m_allow_anonymous;                               //false: 必须有账号-密码, true: 没有账号-密码
    char m_user[64];                         //用户名
    char m_password[64];                      //密码
};

//mqtt远程链接主站管理
class MqttRemoteLinkManager {
public:
    using ConnectSuccCallBack = std::function<void(void)>;
    using DisconnectCallBack = std::function<void(void)>;
    using RecvCallBack = std::function<void(const std::string& topic, const void* payload, u32 size) > ;
    friend class Singleton<MqttRemoteLinkManager>;
    ~MqttRemoteLinkManager();
    static MqttRemoteLinkManager* GetInstance();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:用户名，密码，id设置
    ********************************************************************/
    s32 SetClientIdUserNamePassword(const s8* mqtt_id, const s8* user_name, const s8* password);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:mqtt连接
    ********************************************************************/
    s32 Connect(const ConnectSuccCallBack& connect_callback, const DisconnectCallBack& disconnect_callback,
                const RecvCallBack& recv_callback,
                const s8* broker_ip, s32 port = DEFAULT_MQTT_PORT, s32 keepalive = DEFAULT_MQTT_KEEPALIVE);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:返回是否已经连接
    ********************************************************************/
    bool IsConnected();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:发送接口
    ********************************************************************/
    s32 Send(void* obj, std::string& topic, JsonObject& json);
    s32 Send(const s8* topic, const void* payload, s32 payload_len);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:接收接口
    ********************************************************************/
    s32 Recv(void* obj, JsonObject& recv_json, u32 timeout);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:添加订阅主题
    ********************************************************************/
    s32 AddSubscribeTopic(std::vector<std::string>& topics);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:连接成功回调函数
    ********************************************************************/
    static void MyConnectCallback(Mosq* mosq, void* obj, s32 rc);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:断开连接回调函数
    ********************************************************************/
    static void MyDisconnectCallback(Mosq* mosq, void* obj, s32 rc);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:收到消息回调
    ********************************************************************/
    static void MyMessageCallback(Mosq* mosq, void* obj, const MosqMes* message);

    s32 ConnectedWait();
    void* RegisterMqttObject(bool proc_report_flag = false);
private:
    MqttRemoteLinkManager();
    static MqttRemoteLinkManager* m_instance;
    static std::vector<std::string> m_topic_list;       //订阅主题列表
    static Mosq* m_mqtt_handle;                         //mqtt句柄
    static bool m_connect_flag;                         //连接成功标识
    static ConnectSuccCallBack m_succ_connect_callback;
    static DisconnectCallBack m_disconnect_callback;
    static RecvCallBack m_recv_callback;

};


#endif