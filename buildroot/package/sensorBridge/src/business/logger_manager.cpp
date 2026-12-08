/****************************************************************
Copyright(c) 2021-2020 
文件名称:logger_manager.cpp
创建作者:
创建日期:2021/11/2
文件功能:
文件版本:v1.0
****************************************************************/
#include <cstdlib>
#include "business/logger_manager.h"

#undef TAG
#define TAG "Logger:"

ThreadObjectLogger::ThreadObjectLogger(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag)
    : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, true) {

}

ThreadObjectLogger::~ThreadObjectLogger() {
}

s32 ThreadObjectLogger::Run(void* argc) {
    std::string log_path = (const s8*)argc;
    LogManager* log_pointer = LogManager::GetInstance();
    LogD(TAG, "日志初始化，路径[%s]\n", log_path.c_str());
    if (log_pointer->LoggerInit(log_path.c_str()) < 0) {
        LogD_R(TAG, "%s logger is can not init\n", log_path.c_str());
        exit(-1);
    }
    while (true) {
        Clear();
        log_pointer->Run();
        SleepMSec(100);
    }
    return 0;
}