



#ifndef _DEBUG_H_
#define _DEBUG_H_

#include <deque>
#include "basic/basic_include_all.h"


class ThreadDebugObject : public ThreadObjectAbstract {
public:
    ThreadDebugObject(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag = true);
    s32 Run(void* argc);

private:

};


class RunCmd {
public:
    ~RunCmd();
    friend class Singleton<RunCmd>;
    static RunCmd* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(const std::string &cmd_str);
    
private:
    RunCmd();
    s32 DevRegister();
    std::string m_prefix;
    static RunCmd* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;
    std::deque<std::string> m_cmd_queue;
    
};



#endif








