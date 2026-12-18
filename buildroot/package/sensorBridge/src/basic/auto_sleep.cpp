/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_sleep.cpp
创建作者:
创建日期:2020/05/26
文件功能:
文件版本: v1.0
****************************************************************/
#include "basic/auto_sleep.h"

void SleepSec(u32 sec) {
    std::this_thread::sleep_for(std::chrono::seconds(sec));
}

void SleepMSec(u32 msec) {
    std::this_thread::sleep_for(std::chrono::milliseconds(msec));
}
