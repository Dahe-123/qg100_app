/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_thread_sync.h
创建作者:
创建日期:2020/04/27
文件功能:
文件版本: v1.0
****************************************************************/
#ifndef _AUTO_THREAD_SYNC_H_
#define _AUTO_THREAD_SYNC_H_
#include "system_define.h"
#include "basic/auto_timer.h"
#include "basic/auto_pipe.h"

class ThreadSync {
public:
    ThreadSync();
    ~ThreadSync();
    /********************************************************************
    * 函数名:WakeUp
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:线程唤醒
    ********************************************************************/
    void WakeUp();
    /********************************************************************
    * 函数名:Wait
    * 输　入:ms 超时时间，单位毫秒
    * 输　出:
    * 返  回:true 被外界唤醒 false 超时唤醒
    * 功  能:线程等待
    ********************************************************************/
    bool Wait(u32 ms);

private:
    AnonymousPipe* m_pipe;
};


#endif  // _AUTO_THREAD_SYNC_H_