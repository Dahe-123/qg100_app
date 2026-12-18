/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_mutex.h
创建作者:
创建日期:2020/01/01
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_MUTEX_H_
#define _AUTO_MUTEX_H_
#include <mutex>
#include <stdio.h>
#include <sys/types.h>
#include "system_define.h"

class MutexGuard;
class MutexLock {
    friend class MutexGuard;
private:
    void Lock();
    void Unlock();
	//DISALLOW_COPY_AND_ASSIGN(MutexLock);
    std::recursive_mutex m_mutex;
};

class MutexGuard {
public:
    explicit MutexGuard(MutexLock& mutex);
    ~MutexGuard();
private:
    DISALLOW_COPY_AND_ASSIGN(MutexGuard);
	MutexLock& m_mutex;
};

/*示例：
系统锁加锁保护,自动释放
MutexLock mutex;
MutexGuard lock(mutex);
*/

#endif