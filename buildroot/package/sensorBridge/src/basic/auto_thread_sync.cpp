/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_thread_sync.cpp
创建作者:
创建日期:2020/04/27
文件功能:
文件版本: v1.0
****************************************************************/
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include "sys/time.h"
#include "basic/auto_exception.h"
#include "basic/auto_thread_sync.h"
#include "basic/auto_free.h"
#include "basic/auto_print.h"

#undef TAG
#define TAG "ThreadSync::"

ThreadSync::ThreadSync() {
    m_pipe = new AnonymousPipe();
    m_pipe->Create();
}

ThreadSync::~ThreadSync() {
    if (m_pipe) {
        delete m_pipe;
    }
}

void ThreadSync::WakeUp() {
    u16 chart = 0xABAB;
    m_pipe->Write(&chart, sizeof(chart));
}

bool ThreadSync::Wait(u32 ms) {
    u8 buffer[4];
    while (1) {
        s32 ret = m_pipe->Read(buffer, sizeof(buffer), ms);
        if (ret <= 0) {
            return false;
        }
        else {
            u16* chart = (u16*)buffer;
            if (*chart != 0xABAB) {
                LogN_R(TAG, "唤醒字不是0xABAB,重新等待\n")
                continue;
            }
            else {
                return true;
            }
        }
    }
}
