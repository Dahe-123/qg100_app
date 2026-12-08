/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_exception.cpp
创建作者:
创建日期:2020/03/01
文件功能:
文件版本:v1.0
****************************************************************/
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <stdarg.h>
#include <signal.h>
#include <execinfo.h>
#include "basic/auto_exception.h"
#include "basic/auto_print.h"
#include "basic/auto_print.h"
#include "basic/auto_sleep.h"

#undef TAG
#define TAG "Exception:"

const s8* CommonException::m_fix_head_tag = " Exception:";

CommonException::CommonException(const s8* user_message, bool sys_error) {
    s8* sys_err_str = nullptr;
    u32 sys_err_str_len = 0;
    if (sys_error) {
        sys_err_str = strerror(errno);
        sys_err_str_len = strlen(sys_err_str);
        m_error_message = new s8[strlen(m_fix_head_tag) + strlen(user_message) + sys_err_str_len + 10];
        sprintf(m_error_message, "%s%s,[%d]%s", m_fix_head_tag, user_message, errno, sys_err_str ? sys_err_str : " ");
    }
    else {
        m_error_message = new s8[strlen(m_fix_head_tag) + strlen(user_message) + 1];
        sprintf(m_error_message, "%s%s", m_fix_head_tag, user_message);
    }
}

CommonException::CommonException(u8 placeholder, const s8* format_message, ...) {
    va_list marker;
    va_start(marker, format_message);
    s32 num_of_chars = vsnprintf(0, 0, format_message, marker);
    va_end(marker);

    va_start(marker, format_message);
    m_error_message = new s8[strlen(m_fix_head_tag) + num_of_chars + 1];
    memcpy(m_error_message, m_fix_head_tag, strlen(m_fix_head_tag));
    vsnprintf(m_error_message + strlen(m_fix_head_tag), num_of_chars + 1, format_message, marker);
    va_end(marker);
}

CommonException::~CommonException() {
    if (m_error_message) {
        delete[] m_error_message;
        m_error_message = nullptr;
    }
}

s8* CommonException::GetErrorMessage() {
    return m_error_message;
}

/*********************************************************/

BacktraceCatcher* BacktraceCatcher::m_instance = nullptr;

BacktraceCatcher::BacktraceCatcher() {
    signal(SIGILL, HandlerFunc);
    signal(SIGABRT, HandlerFunc);
    signal(SIGBUS, HandlerFunc);
    signal(SIGFPE, HandlerFunc);
    signal(SIGKILL, HandlerFunc);
    signal(SIGSEGV, HandlerFunc);
    signal(SIGPIPE, HandlerFunc);
    signal(SIGTERM, HandlerFunc);
    signal(SIGSTKFLT, HandlerFunc);
}

BacktraceCatcher::~BacktraceCatcher() {

}

BacktraceCatcher* BacktraceCatcher::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<BacktraceCatcher>::Instance();
    }
    return m_instance;
}

void BacktraceCatcher::Restore() {
    signal(SIGILL, SIG_DFL);
    signal(SIGABRT, SIG_DFL);
    signal(SIGBUS, SIG_DFL);
    signal(SIGFPE, SIG_DFL);
    signal(SIGKILL, SIG_DFL);
    signal(SIGSEGV, SIG_DFL);
    signal(SIGPIPE, SIG_DFL);
    signal(SIGTERM, SIG_DFL);
    signal(SIGSTKFLT, SIG_DFL);
}

void BacktraceCatcher::HandlerFunc(s32 sig) {
    LogN(TAG, "系统出错码[%d](%s)\n", sig, GetInstance()->SignalToStr(sig));

    void* array[10];
    size_t size;
    s8** func_name_cache;

    size = backtrace(array, 10);
    func_name_cache = backtrace_symbols(array, size);

    for (size_t i = 0; i < size; i++) {
        std::string tmp_str = func_name_cache[i];
        LogN(TAG, "%s\n", tmp_str.c_str());
    }

    free(func_name_cache);
    LOG_SYNC(TAG);
    GetInstance()->Restore();
    exit(1);
}

const s8* BacktraceCatcher::SignalToStr(s32 sig) {
    switch (sig) {
    case 2:     return "正常终止进程ctrl + c";
    case 4:     return "非法指令";
    case 6:     return "由abort发出的退出指令";
    case 7:     return "异常终止进程 硬件错误";
    case 8:     return "错误的算术运算 比如除数为0";
    case 9:     return "Kill信号";
    case 11:    return "异常终止进程 访问无效的地址";
    case 13:    return "向没有读权限的管道文件写操作";
    case 15:    return "终止信号";
    case 16:    return "Linux专用 数学协处理器的栈异常";
    default:    return "未知错误";
    }
}
