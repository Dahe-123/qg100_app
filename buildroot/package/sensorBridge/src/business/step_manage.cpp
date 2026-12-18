#include <fcntl.h>      // 提供 O_RDWR, O_RDONLY, O_WRONLY 等
#include <unistd.h>     // 提供 close(), read(), write() 等
#include <sys/ioctl.h>  // 提供 ioctl()

#include "business/step_manage.h"
#include "basic/auto_print.h"
#include "config/config.h"



#undef TAG
#define TAG "step:"

ThreadStepManage::ThreadStepManage(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag)
      : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, monitor_flag) {
    };

s32 ThreadStepManage::Run(void* argc) {
    BY48Ctrl* by48_step_ctrl = BY48Ctrl::GetInstance();

    MqttManager* mqtt_manager = MqttManager::GetInstance();
    void* mqtt_obj_hb = mqtt_manager->RegisterMqttObject();
    LogN_Y(TAG, "Stepper starting main loop\n");
    while (1) {
        Clear();
        by48_step_ctrl->Run();
        SleepMSec(100);
    }
    return 0;
}

BY48Ctrl* BY48Ctrl::m_instance = nullptr;

BY48Ctrl::BY48Ctrl(): m_trigger_flag(false), m_timer(Timer::TIMER_SEC, BY48CCTRL_SLEEP_TIME) {
    m_prefix = "v1/devices/me/rpc/response/";
    m_state = SLEEP;
    m_device_name = "42BY48HG";
}

BY48Ctrl::~BY48Ctrl() {

}


BY48Ctrl* BY48Ctrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<BY48Ctrl>::Instance();
    }
    return m_instance;
}

void BY48Ctrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

int BY48Ctrl::GetFaultStatus(int fd)
{
	__u8 fault = 0;

	if (DoIoctl(fd, QG100_STEPPER_IOC_GET_FAULT, &fault, "GET_FAULT"))
		return -1;

    LogN(TAG, "fault status[%s]\n", fault ? "ACTIVE (motor driver abnormal)" : "normal");
	return fault ? 1 : 0;
}

int BY48Ctrl::DoIoctl(int fd, unsigned long cmd, void *arg, const char *name)
{
	if (ioctl(fd, cmd, arg) == 0)
		return 0;

	fprintf(stderr, "%s failed: %s\n", name, strerror(errno));
	return -1;
}

int BY48Ctrl::SetValue(int fd, unsigned long cmd, __u8 value, const char *name)
{
	return DoIoctl(fd, cmd, &value, name);
}

int BY48Ctrl::StepMove(int fd, bool forward, __u32 turns)
{
	__u8 dir = forward ? 1 : 0;
	int fault;
	fault = GetFaultStatus(fd);
	if (fault < 0) {
        LogN(TAG, "StepMove GetFaultStatus failed\n");
		return -1;
    }
	if (fault > 0) {
        LogN(TAG, "Refusing to move while nFAULT is active\n");
		return -1;
	}

    int ret2 = SetValue(fd, QG100_STEPPER_IOC_SET_SLEEP, 0, "WAKE");
    int ret3 = SetValue(fd, QG100_STEPPER_IOC_SET_DIRECTION, dir, "SET_DIRECTION");
    int ret1 = SetValue(fd, QG100_STEPPER_IOC_SET_ENABLE, 1, "ENABLE");
    if(ret1 || ret2 || ret3) {
        LogN(TAG, "StepMove SetValue failed [%d][%d][%d]\n", ret1, ret2, ret3);
        return -1;
    }
    sleep(1);  //先等1秒在下发转的命令，否则有概率不转
    // printf("moving %s: %d turn(s), %d STEP rising edges\n",
    //     forward ? "forward" : "reverse", turns, turns * 3200U);
    LogN(TAG, "step[%s] begin to move\n", m_device_name.c_str());
	if (DoIoctl(fd, QG100_STEPPER_IOC_MOVE_TURNS, &turns, "MOVE_TURNS")) {
        LogN(TAG, "StepMove DoIoctl failed\n");
        return -1;
    }
    // sleep(1);//反转
    // int ret4 = SetValue(fd, QG100_STEPPER_IOC_SET_DIRECTION, !dir, "SET_DIRECTION");
	// if (DoIoctl(fd, QG100_STEPPER_IOC_MOVE_TURNS, &turns, "MOVE_TURNS")) {
    //     LogN(TAG, "StepMove DoIoctl failed\n");
    //     return -1;
    // }
    LogN(TAG, "step[%s] move completed\n", m_device_name.c_str());

	return 0;
}

s32 BY48Ctrl::PowerOnInit() {
    DeviceConfig g_params;
    Config* config = Config::GetInstance();
    config->getConfig(g_params);

	int fd = open(STEPPER_DEVICE_NODE, O_RDWR | O_CLOEXEC);
	if (fd < 0) {
        LogN(TAG, "open[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
		return -1;
	}
    GetFaultStatus(fd);
    s32 ret = SetValue(fd, QG100_STEPPER_IOC_SET_ENABLE, 0, "DISABLE");
    if(ret < 0) {
        LogN(TAG, "disable[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
        close(fd);
        return ret;
    }
    ret = SetValue(fd, QG100_STEPPER_IOC_SET_SLEEP, 1, "SLEEP");
    if(ret < 0) {
        LogN(TAG, "sleep[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
        close(fd);
        return ret;
    }

    uint32_t duty = 0;
    if (ioctl(fd, QG100_STEPPER_IOC_GET_CURRENT_DUTY, &duty) < 0) {
        LogN(TAG, "get_duty[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
        close(fd);
    }
    if(duty != g_params.duty.value) {
        ret = ioctl(fd, QG100_STEPPER_IOC_SET_CURRENT_DUTY, &g_params.duty.value);
        if(ret < 0) {
            LogN(TAG, "set_duty[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
            close(fd);
            return ret;
        }
        duty = 0;
        if (ioctl(fd, QG100_STEPPER_IOC_GET_CURRENT_DUTY, &duty) < 0) {
            LogN(TAG, "get_duty-2[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
        }
        if(g_params.duty.value == duty) {
            LogN(TAG, "set_duty[%s] sucess value[%d]\n", STEPPER_DEVICE_NODE, duty);
        }  
    } else {
        LogN(TAG, "get_duty[%s] sucess value[%d]\n", STEPPER_DEVICE_NODE, duty);
    }

    close(fd);
    return ret;
}

void BY48Ctrl::Trigger() {
    m_trigger_flag = true;
}

s32 BY48Ctrl::Init() {
    s32 ret = 0;

    return ret;
}

void BY48Ctrl::Run() {
    int ret = -1;

    switch (m_state)
    {
    case SLEEP:
        ret = RunIdle();
        if(ret < 0) {
            m_state = SLEEP;
        } else {
            m_state = WAIT_TRIGGER;
        }
        break;
    case WAIT_TRIGGER:
        if(m_trigger_flag) {
            m_state = TURN;
        } else {
            m_state = WAIT_TRIGGER;
        }
        break;
    case TURN:
        if(m_trigger_flag) {
            int fd = open(STEPPER_DEVICE_NODE, O_RDWR | O_CLOEXEC);
            if (fd < 0) {
                LogN(TAG, "open[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
                break;
            }
            //本函数是阻塞的，电机转完执行完才返回
            StepMove(fd, 1, 2);//forward：0是逆时针， 1是顺时针?    turns的单位是0.5圈，比如1是转半圈，2是转一圈

            close(fd);
            m_timer.Reset(Timer::TIMER_SEC, BY48CCTRL_SLEEP_TIME);
            m_trigger_flag = false;
        }
        if(m_timer.IsEnd()) {
            m_state = SLEEP;
            LogN(TAG, "step[%s] go to sleep\n", m_device_name.c_str());
        } else {
            m_state = TURN;
        }
        break;
    default:
        break;
    }

}

s32 BY48Ctrl::RunIdle() {
	int fd = open(STEPPER_DEVICE_NODE, O_RDWR | O_CLOEXEC);
	if (fd < 0) {
        LogN(TAG, "open[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
		return -1;
	}
    GetFaultStatus(fd);
    s32 ret = SetValue(fd, QG100_STEPPER_IOC_SET_ENABLE, 0, "DISABLE");
    if(ret < 0) {
        LogN(TAG, "disable[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
        close(fd);
        return ret;
    }
    ret = SetValue(fd, QG100_STEPPER_IOC_SET_SLEEP, 1, "SLEEP");
    if(ret < 0) {
        LogN(TAG, "sleep[%s] failed[%s]\n", STEPPER_DEVICE_NODE, strerror(errno));
    }
    close(fd);
    return ret;
}



