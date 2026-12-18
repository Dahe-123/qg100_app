/****************************************************************
Copyright(c) 2021-2020 
文件名称:interface_abstract.h
创建作者:
创建日期:2021/11/06
文件功能:
文件版本: v1.0
****************************************************************/
#ifndef _INTERFACE_ABSTRACT_H_
#define _INTERFACE_ABSTRACT_H_
#include <atomic>
#include "basic/basic_include_all.h"

class InterfaceAbstract {
public:
    InterfaceAbstract(void* msg_handle, const s8* app_name, u32 timeout);
    ~InterfaceAbstract();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:通用消息回复 适用于仅回复一个ack（bool）的情况
    ********************************************************************/
    s32 UniversalAck(u8 ack, u32 tag, u16 index, u16 label, const std::string& dest_app);

protected:
    void* m_msg_handle;
    const s8* m_app_name;
    u32 m_timeout;
    static std::atomic<u16> m_index;
};

#endif  // _INTERFACE_ABSTRACT_H_