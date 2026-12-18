/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_free.cpp
创建作者:
创建日期:2020/01/01
文件功能:	提供通用释放资源相关操作
文件版本:v1.0
****************************************************************/
#include "basic/auto_free.h"

AutoFree::AutoFree(std::function<void()> free_behavior)
    : m_free_behavior(free_behavior) {

};

AutoFree::AutoFree(std::function<int()> free_behavior)
    : m_free_behavior(free_behavior) {
};

AutoFree::~AutoFree() {
    m_free_behavior();
};
