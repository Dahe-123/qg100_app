/****************************************************************
Copyright(c) 2021-2020 
文件名称:mqtt_transpond.h
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _MQTT_TRANSPOND_H_
#define _MQTT_TRANSPOND_H_
#include <memory>
#include "basic/basic_include_all.h"

typedef enum _tagPrototype {
    PT_UNKNOWN = 0,
    PT_ASN,
    PT_JSON
} Prototype;

typedef struct _tagMqttFrame {
    std::string topic;
    Prototype type;                         //当前帧协议类型
    /*********asn***********/
    u16 index;
    s32 length = 0;
    std::shared_ptr<u8> asn_ptr;
    /*********json***********/
    std::string token;
    std::shared_ptr<JsonObject> json_ptr;
} MqttFrame;

class MqttManager;

class MqttObject {
public:
    MqttObject(bool report_flag, MqttManager* handle, u32 cache_num);
    ~MqttObject();

    bool m_proc_report_flag;            //处理主动上报标记，一个进程只能一个线程置此标记
    ThreadSync* m_thread_sync;          //同步原语
    MqttManager* m_handle;              //操作句柄，填写this指针，可以调用send、recv函数
    Prototype m_proto_type;             //当前帧协议类型
    u16 m_index;                        //用于收发判断帧序号 asn
    std::string m_token;                //用于收发判断帧序号 json
    CirBuffer<MqttFrame> m_frames;      //接收缓冲帧
};

class MqttManager {
public:
    typedef struct _tagMqttMessageCallBack {
        std::string topic;
        u32 payload_len;
        std::shared_ptr<u8> payload;
    } MqttMessageCallBack;

    using MessageCallback = MqttLinkManager::MessageCallback;
    ~MqttManager();
    friend class Singleton<MqttManager>;
    static MqttManager* GetInstance();
    /********************************************************************
    * 函数名:
    * 输　入:proc_report_flag true:处理被动接收的 false:处理预期回复的
    * 输　出:
    * 返  回:
    * 功  能:注册一个MQTT句柄对象， 一个APP只能有一个处理被动接收的进行注册
    ********************************************************************/
    void* RegisterMqttObject(bool proc_report_flag = false);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:注销一个MQTT句柄对象
    ********************************************************************/
    s32 UnRegisterMqttObject(void* mqtt_object);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:注册json格式中主动上报主题关键字段
    ********************************************************************/
    s32 RegisterExtActiveFrameTopic(std::vector<std::string>& topic_keys);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:链接MQTT服务器
    ********************************************************************/
    s32 Connect(const s8* mqtt_id, MessageCallback mes_callback, const s8* broker_ip = BROKER_IP,
                const s8* local_ip = LOCAL_IP, s32 port = DEFAULT_MQTT_PORT, s32 keepalive = DEFAULT_MQTT_KEEPALIVE);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:是否已连接
    ********************************************************************/
    s32 ConnectedWait();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:主题订阅
    ********************************************************************/
    s32 AddSubscribeTopic(std::vector<std::string>& topics);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:发送
    ********************************************************************/
    //json广播发送，发完无需回复
    s32 Send(const std::string& topic, JsonObject& json);
    //json普通发送，发完等待回复
    s32 Send(void* obj, std::string& topic, JsonObject& json);
    //json广播发送，发完无需回复,json_buffer可以控制小数点
    s32 SendJsonRaw(std::string& topic, JsonObject& json, char *json_buffer, int size);
    //json普通发送，发完等待回复，json_buffer可以控制小数点
    s32 SendJsonRaw(void* obj, std::string& topic, JsonObject& json, char *json_buffer, int size);
    //Asn广播发送，发完无需回复
    s32 Send(const std::string& topic, void* payload, s32 payload_len);
    //Asn普通发送，发完等待回复
    s32 Send(void* obj, std::string& topic, void* payload, s32 payload_len);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:接收
    ********************************************************************/
    //未知协议收
    s32 Recv(void* obj, MqttFrame& recv_frame, u32 timeout);
    //确定是Json收
    s32 Recv(void* obj, JsonObject& recv_json, u32 timeout);
    //确定是ASN收
    void* Recv(void* obj, s32& read_len, u32 timeout);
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
    * 功  能:Mqtt消息接收及分发
    ********************************************************************/
    s32 MqttRecvAndTranspond();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:收到信息回调函数
    ********************************************************************/
    static void MyMessageCallback(Mosq* mosq, void* obj, const MosqMes* message);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:两种协议类型数据转发
    ********************************************************************/
    static s32 AsnDataTranspond(MqttMessageCallBack& message, MqttFrame& mqtt_frame);
    static s32 JsonDataTranspond(MqttMessageCallBack& message, MqttFrame& mqtt_frame);

    static bool ActiveFrameJudge(std::string& topic);

    s32 SetClientIdUserNamePassword(const s8* user_name, const s8* password);
private:
    MqttManager();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得主动上报的MQTT句柄
    ********************************************************************/
    MqttObject* GetReportThread();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得收发消息的MQTT句柄集合
    ********************************************************************/
    std::vector<MqttObject*>& GetThreadList();
    static MqttManager* m_instance;                             //实例句柄
    static CirBuffer<MqttMessageCallBack> m_message_content;    //后台消息接收总缓存
    static ThreadSync* m_thread_sync;                           //同步原语
    static std::vector<std::string> m_active_frame_key;         //主动上报帧关键字

    MutexLock m_lock;                                           //保护锁,保护多线程同时注册
    MqttLinkManager* m_mqtt_link;                               //mqtt底层链路句柄

    std::vector<MqttObject*> m_thread_list;                     //非主动上报线程注册信息
    MqttObject* m_thread_report;                                //主动上报线程注册信息
};

class ThreadObjectMqttTranspond : public ThreadObjectAbstract {
public:
    ThreadObjectMqttTranspond(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag = true);
    virtual ~ThreadObjectMqttTranspond();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:线程入口函数
    ********************************************************************/
    virtual s32 Run(void* argc) = 0;
    //protected:
    //    MqttLinkManager* m_mqtt_link_pointer;
};


#endif //_MQTT_TRANSPOND_H_