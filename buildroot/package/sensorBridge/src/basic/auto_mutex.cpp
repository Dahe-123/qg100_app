/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_mutex.cpp
创建作者:
创建日期:2020/01/01
文件功能:	提供系统锁相关操作
文件版本:v1.0
****************************************************************/
#include <pthread.h>
#include "basic/auto_mutex.h"

void MutexLock::Lock() {
    m_mutex.lock();
}

void MutexLock::Unlock() {
    m_mutex.unlock();
}

MutexGuard::MutexGuard(MutexLock& mutex)
    : m_mutex(mutex) {
    m_mutex.Lock();
}

MutexGuard::~MutexGuard() {
    m_mutex.Unlock();
}

