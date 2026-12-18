/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_exception.h
创建作者:
创建日期:2020/03/01
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_EXCEPTION_H_
#define _AUTO_EXCEPTION_H_
#include <string>
#include <stdarg.h>
#include "system_define.h"
#include "basic/auto_free.h"
#include "basic/auto_singleton.h"

class ExceptionAbstract {
public:
    virtual ~ExceptionAbstract() {};
    virtual s8* GetErrorMessage() = 0;
protected:
    s8* m_error_message;
};

class CommonException : public ExceptionAbstract {
public:
    /********************************************************************
    * 函数名:
    * 输　入:user_message:用户异常信息
    *       strerror： 是否打印系统异常
    * 输　出:
    * 返  回:
    * 功  能:
    ********************************************************************/
    CommonException(const s8* user_message, bool strerror = false);
    CommonException(u8 placeholder, const s8* format_message, ...);
    ~CommonException();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得异常信息内容
    ********************************************************************/
    s8* GetErrorMessage();
private:
    static const s8* m_fix_head_tag;
};

class BacktraceCatcher {
public:
    friend class Singleton<BacktraceCatcher>;
private:    
    BacktraceCatcher();
public:    
    ~BacktraceCatcher();
    static BacktraceCatcher* GetInstance();
    void Restore();
    static void HandlerFunc(s32 sig);
private:
    const s8* SignalToStr(s32 sig);
    static BacktraceCatcher* m_instance;
};

#endif
