/****************************************************************
Copyright(c) 2021-2020 
文件名称:interface_abstract.cpp
创建作者:
创建日期:2021/11/06
文件功能:
文件版本: v1.0
****************************************************************/

#include "interface/interface_abstract.h"


#undef TAG
#define TAG "Interface:"

std::atomic<u16> InterfaceAbstract::m_index(0);

InterfaceAbstract::InterfaceAbstract(void* msg_handle, const s8* app_name, u32 timeout)
    : m_msg_handle(msg_handle), m_app_name(app_name), m_timeout(timeout) {

}

InterfaceAbstract::~InterfaceAbstract() {

}

s32 InterfaceAbstract::UniversalAck(u8 ack, u32 tag, u16 index, u16 label, const std::string& dest_app) {
    try {
        // DynamicArray arr_payload;
        // DynamicArray arr_session;
        // MqttManager* mqtt_manager = MqttManager::GetInstance();

        // std::string topic;
        // topic += m_app_name;
        // topic += "/";
        // topic += dest_app;

        // arr_payload.PushBack(ack);

        // IidAbstract::SessionEncode(arr_session, 0, index, label, m_app_name, dest_app, tag, arr_payload.Size(), arr_payload.Get());

        // mqtt_manager->Send(topic, arr_session.Get(), arr_session.Size());
        return 1;
    }
    catch (ExceptionAbstract& obj) {
        LogE_R(TAG, "UniversalAck error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

