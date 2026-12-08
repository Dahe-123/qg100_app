/****************************************************************
Copyright(c) 2021-2020 
文件名称:logger_manager.h
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _LOGGER_MANAGER_H_
#define _LOGGER_MANAGER_H_
#include "basic/basic_include_all.h"

class ThreadObjectLogger : public ThreadObjectAbstract {
public:
    ThreadObjectLogger(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name = "日志", bool monitor_flag = true);
    ~ThreadObjectLogger();
    s32 Run(void* argc);
};


#endif //_LOGGER_MANAGER_H_