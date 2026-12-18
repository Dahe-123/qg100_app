

#ifndef _HEARTBEAT_H_
#define _HEARTBEAT_H_

#include "basic/basic_include_all.h"
#include "app_msg/app_msg_transpond.h"


class ThreadHeartBeat : public ThreadObjectAbstract {
public:
    ThreadHeartBeat(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag = true);
    s32 Run(void* argc);

private:

};

class HeartBeatManager {
public:
    ~HeartBeatManager();
    friend class Singleton<HeartBeatManager>;
    static HeartBeatManager* GetInstance();
    
    s32 PowerOnInit();
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(MqttFrame &frame);
    void SetRegisterReply(int flag);
    void GetRegisterReply(bool &flag);

    
private:
    HeartBeatManager();
    s32 DevRegister();
    s32 DevHeartBeat();

    bool m_register_status;
    std::atomic_bool m_register_reply_flag;
    std::string m_prefix;

    static HeartBeatManager* m_instance;
    void* m_msg_handle;
    MutexLock m_lock;

    Timer m_timer;
    int m_interval;
};



#endif