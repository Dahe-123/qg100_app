/****************************************************************
Copyright(c) 2021-2020 
文件名称:thread_manager.h
创建作者:
创建日期:2020/04/23
文件功能:
文件版本: v1.0
****************************************************************/
#ifndef _AUTO_THREAD_H_
#define _AUTO_THREAD_H_
#include <functional>
#include <vector>
#include <string>
#include <thread>
#include <atomic>
//#include <pthread.h>
#include "system_define.h"
#include "basic/auto_timer.h"

//线程相关定义
//线程参数
typedef void* ThreadArgc;
////线程初始化函数 初始化成功返回>=0,<0线程创建失败
//typedef std::function<s32(ThreadArgc)> ThreadInit;
////线程死循环函数 如果线程需要自主退出运行，返回-1;
//typedef std::function<s32 (ThreadArgc)> ThreadLoop;
//
//typedef std::function<s32(ThreadArgc)> ThreadFunc;

//线程对象
class ThreadManager;
class ThreadObjectAbstract {
public:
    friend class ThreadManager;
    ThreadObjectAbstract(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name = "未知线程", bool monitor_flag = true);
    virtual ~ThreadObjectAbstract();
    s32 Start();
    void Clear();
    virtual s32 Run(void* argc) = 0;
    static std::string GetCurrProcessPath();
    static std::string GetCurrProcessName();
    static s32 GetPid();
    static s32 GetTid();
    static s32 FindPidByName(const std::string& name);
protected:
    //线程创建相关
    std::thread* m_thread;              //线程指针对象
    ThreadArgc m_argc;                  //函数参数
    const u32 m_max_abnormal_cycle;     //最大异常周期，超过此周期判断线程已经异常
    const s8* m_thread_name;            //线程名称
    //线程维护相关
    bool m_monitor_flag;                //线程是否开启监控标记
    std::atomic<u8> m_count;            //线程运行计数
    std::atomic<u8> m_continuous_abnormal_count;     //连续异常次数
    std::atomic_bool m_finish_flag;     //现场启动完成标记 开始喂线程狗则认为线程启动完成
    static __thread s32 m_tid;
};

class ThreadManager {
public:
    ThreadManager();
    ~ThreadManager();
    s32 CreateThreadObject(ThreadObjectAbstract* thread_object);
    s32 ThreadMonitor();
private:
    std::vector<ThreadObjectAbstract*> m_thread_list;
    Timer* m_timer;
};

/*
//demo
class ThreadObjectExample : public ThreadObjectAbstract {
public:
    //构造函数统一写成此形式
    ThreadObjectExample(ThreadArgc argc, u32 max_abnormal_cycle)
        : ThreadObjectAbstract(argc, max_abnormal_cycle) {

    };
    s32 Run(void* argc) {
        while (true) {
            Clear();
            LogD("TEST:", "this is[%d] test loop\n", *((u32*)argc));
            sleep(1);
        }
        return 0;
    }
};

int main() {
    LogD(TAG, "Run!!!!!!!!!\n");
    ThreadManager tm;
    u32 a = 1;
    u32 b = 2;
    ThreadObjectExample* thread1 = new ThreadObjectExample(&a, 5);
    ThreadObjectExample* thread2 = new ThreadObjectExample(&b, 5);
    tm.CreateThreadObject(thread1);
    tm.CreateThreadObject(thread2);
    while (1) {
        if (tm.ThreadMonitor() < 0) {
            LogD_R(TAG, "线程监控异常，重启\n");
            exit(-1);
        }
        sleep(1);
    }
    return 0;
}
 */
#endif  // _AUTO_THREAD_H_
