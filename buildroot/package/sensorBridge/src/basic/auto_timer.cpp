/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_timer.cpp
创建作者:
创建日期:2020/01/01
文件功能:	提供定时器相关操作
文件版本:v1.0
****************************************************************/
#include <time.h>
#include "basic/auto_timer.h"

Timer::Timer()
    : m_stat(false), m_tick_begin(0) {

}

Timer::Timer(TimerType type, u32 duration)
    : m_type(type), m_stat(false), m_tick_begin(0) {
    switch (m_type) {
    case TIMER_MSEC:
        m_duration = duration;
        break;
    case TIMER_SEC:
        m_duration = duration * 1000;
        break;
    case TIMER_MIN:
        m_duration = duration * 1000 * 60;
        break;
    }
}

Timer::~Timer() {

}

bool Timer::GetStat() {
    return m_stat;
}

bool Timer::Start() {
    m_stat = true;
    m_tick_begin = Timer::GetSysTicks();
    return true;
}

bool Timer::IsEnd() {
    if (!m_stat) {
        return false;
    }
    u32 tick_end = Timer::GetSysTicks();
    if ((tick_end - m_tick_begin) > m_duration) {
        m_stat = false;
        return true;
    }
    else {
        return false;
    }
}

bool Timer::Restart() {
    return this->Start();
}

u32 Timer::GetRemainingTime() {
    if (!m_stat) {
        //已经定时结束或未在定时
        return 0;
    }
    u32 now_tick = Timer::GetSysTicks();
    u32 remain_interval = m_duration - (now_tick - m_tick_begin);

    switch (m_type) {
    case TIMER_MSEC:
        return remain_interval;
    case TIMER_SEC:
        return (remain_interval / 1000);
    case TIMER_MIN:
        return (remain_interval / (1000 * 60));
    default:
        return 0;
    }
}

u32 Timer::GetElapseTime() {
    u32 now_tick = Timer::GetSysTicks();
    u32 interval = now_tick - m_tick_begin;
    switch (m_type) {
    case TIMER_MSEC:
        return interval;
    case TIMER_SEC:
        return (interval / 1000);
    case TIMER_MIN:
        return (interval / (1000 * 60));
    default:
        return 0;
    }
}

bool Timer::Reset(TimerType type, u32 duration) {
    m_type = type;
    m_stat = false;
    m_tick_begin = 0;
    switch (m_type) {
    case TIMER_MSEC:
        m_duration = duration;
        break;
    case TIMER_SEC:
        m_duration = duration * 1000;
        break;
    case TIMER_MIN:
        m_duration = duration * 1000 * 60;
        break;
    }
    return this->Start();
}

void Timer::Stop() {
    m_stat = false;
    m_tick_begin = 0;
}

u32 Timer::GetSysTicks() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec * 1000 + (ts.tv_nsec / 1000000));
}
