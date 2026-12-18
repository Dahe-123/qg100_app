




#ifndef _STEP_MANAGE_H
#define _STEP_MANAGE_H

#include <linux/types.h>  // 包含 __u8 的定义
#include "basic/basic_include_all.h"
#include "app_msg/app_msg_transpond.h"


class ThreadStepManage : public ThreadObjectAbstract {
public:
    ThreadStepManage(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag = true);
    s32 Run(void* argc);

private:

};

#define STEPPER_DEVICE_NODE "/dev/qg100-stepper"
#define QG100_STEPPER_IOC_MAGIC          'M'
#define QG100_STEPPER_IOC_MOVE_TURNS     _IOW(QG100_STEPPER_IOC_MAGIC, 0, __u32)
#define QG100_STEPPER_IOC_SET_DIRECTION  _IOW(QG100_STEPPER_IOC_MAGIC, 1, __u8)
#define QG100_STEPPER_IOC_SET_SLEEP      _IOW(QG100_STEPPER_IOC_MAGIC, 2, __u8)
#define QG100_STEPPER_IOC_GET_FAULT      _IOR(QG100_STEPPER_IOC_MAGIC, 3, __u8)
#define QG100_STEPPER_IOC_SET_ENABLE     _IOW(QG100_STEPPER_IOC_MAGIC, 4, __u8)
#define QG100_STEPPER_IOC_SET_CURRENT_DUTY _IOW('M', 5, __u32)
#define QG100_STEPPER_IOC_GET_CURRENT_DUTY _IOR('M', 6, __u32)
#define QG100_STEPPER_IOC_STOP          _IO('M', 7)


#define BY48CCTRL_SLEEP_TIME       2
class BY48Ctrl {
public:
    typedef enum _tagRunState {
        SLEEP = 0,
        WAIT_TRIGGER,
        TURN,
    } RunState;

    ~BY48Ctrl();
    friend class Singleton<BY48Ctrl>;
    static BY48Ctrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    s32 PowerOnInit();
    void Trigger();
    int GetFaultStatus(int fd);
    int DoIoctl(int fd, unsigned long cmd, void *arg, const char *name);
    int SetValue(int fd, unsigned long cmd, __u8 value, const char *name);
    int StepMove(int fd, bool forward, __u32 turns);
private:
    s32 Init();
    BY48Ctrl();
    s32 RunIdle();


    std::atomic_bool m_trigger_flag;
    std::string m_prefix;
    std::string m_device_name;

    static BY48Ctrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;
    u8 m_state;
    Timer m_timer;

};

#endif






