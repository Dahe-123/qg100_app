/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_thread.cpp
创建作者:
创建日期:2020/04/23
文件功能:
文件版本: v1.0
****************************************************************/
#include <unistd.h>
#include <sys/syscall.h>
#include <thread>
#include "app_divide.h"
#include "basic/auto_thread.h"
#include "basic/auto_print.h"
#include "basic/auto_file.h"
#include "basic/auto_sleep.h"
#include "basic/auto_common.h"

#undef TAG
#define TAG "ThreadObject::"

__thread s32 ThreadObjectAbstract::m_tid = 0;

ThreadObjectAbstract::ThreadObjectAbstract(ThreadArgc argc, u32 max_abnormal_cycle,
        const s8* thread_name, bool monitor_flag)
    : m_thread(nullptr), m_argc(argc), m_max_abnormal_cycle(max_abnormal_cycle), m_thread_name(thread_name),
      m_monitor_flag(monitor_flag), m_count(0), m_continuous_abnormal_count(0), m_finish_flag(false) {

};

ThreadObjectAbstract::~ThreadObjectAbstract() {

};

s32 ThreadObjectAbstract::Start() {
    m_thread = new std::thread(&ThreadObjectAbstract::Run, this, m_argc);
    m_thread->detach();
    return 0;
}

void ThreadObjectAbstract::Clear() {
    m_count = 0;
    m_continuous_abnormal_count = 0;
    m_finish_flag = true;
};

std::string ThreadObjectAbstract::GetCurrProcessPath() {
    return FileBase::ReadLink("/proc/self/exe");
}

std::string ThreadObjectAbstract::GetCurrProcessName() {
    std::string path = ThreadObjectAbstract::GetCurrProcessPath();
    LogD(TAG, "GetCurrProcessName[%s]\n", path.c_str());
    return path.substr(path.rfind("/") + 1);
}

s32 ThreadObjectAbstract::GetPid() {
    return getpid();
}

s32 ThreadObjectAbstract::GetTid() {
    if (__builtin_expect(m_tid == 0, 0)) {
        m_tid = syscall(SYS_gettid);
    }
    return m_tid;
}

s32 ThreadObjectAbstract::FindPidByName(const std::string& name) {
    DirFileBase dir_file("/proc", true);
    s32 pid = -1;
    while (1) {
        Dirent* dirent = dir_file.ReadDir(4);
        if (!dirent) {
            break;
        }
        pid = atoi(dirent->d_name);
        if (pid == 0) {
            continue;
        }
        std::string&& exe_path = StringFormat("/proc/%s/exe", dirent->d_name);
        std::string&& real_exe_path = FileBase::ReadLink(exe_path.c_str());
        auto n = real_exe_path.find_last_of("/");
        real_exe_path = (n == std::string::npos) ? real_exe_path : real_exe_path.substr(n + 1);
        if (real_exe_path.find(name) == std::string::npos) {
            continue;
        }
        else {
            return pid;
        }
    }
    return -1;
}

ThreadManager::ThreadManager()
    : m_timer(nullptr) {
}

ThreadManager::~ThreadManager() {
    if (m_timer) {
        delete m_timer;
        m_timer = nullptr;
    }
}

s32 ThreadManager::CreateThreadObject(ThreadObjectAbstract* thread_object) {
    LogN_R(TAG, "Thread %s Start\n", thread_object->m_thread_name);
    if (thread_object->Start() < 0) {
        LogN_R(TAG, "Thread %s Start Failed!\n", thread_object->m_thread_name);
        return -1;
    }
    //线程有序启动 开始喂线程狗则认为线程启动完成
    while (1) {
        if (thread_object->m_finish_flag == true) {
            LogN_R(TAG, "Thread %s Init Done\n", thread_object->m_thread_name);
            break;
        }
        //LogD_G(TAG, "等待线程[%s]启动完成中...\n", thread_object->m_thread_name);
        SleepMSec(100);
    }
    m_thread_list.push_back(thread_object);
    return 0;
};

s32 ThreadManager::ThreadMonitor() {
    if (m_timer == nullptr) {
        m_timer = new Timer(Timer::TIMER_MSEC, 1000);
        m_timer->Start();
    }
    if (!m_timer->IsEnd()) {
        return 0;
    }
    //LogD_R(TAG, "监控线程状态\n");
    for (auto& thread : m_thread_list) {
        //如果线程注册时申请不监控 则跳过监控
        if (!thread->m_monitor_flag) {
            continue;
        }
        thread->m_count++;
        if (thread->m_count >= thread->m_max_abnormal_cycle) {
            LogE_R(TAG, "线程[%s]长时间不喂狗 喂狗周期[%d]秒\n", thread->m_thread_name, thread->m_max_abnormal_cycle);
            thread->m_continuous_abnormal_count++;
            thread->m_count = 0;
        }
        
        if (thread->m_continuous_abnormal_count >= 3) {
            LogE_R(TAG, "线程[%s]连续3个喂狗周期异常\n", thread->m_thread_name);
            return -1;
        }
    }
    m_timer->Restart();
    return 0;
};

