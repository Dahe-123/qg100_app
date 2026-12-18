/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_seq_generator.h
创建作者:
创建日期:2020/9/2
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_SEQ_GENERATOR_H_
#define _AUTO_SEQ_GENERATOR_H_
#include <atomic>
#include "system_define.h"

//序列号生成器
class SeqGenerator {
public:
    u16 operator()(u16);
    u32 operator()(u32);
private:
    static std::atomic<u32> m_value_32;
    static std::atomic<u16> m_value_16;
};

#endif //_AUTO_SEQ_GENERATOR_H_
