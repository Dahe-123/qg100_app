/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_seq_generator.cpp
创建作者:
创建日期:2020/9/2
文件功能:
文件版本:v1.0
****************************************************************/
#include "basic/auto_seq_generator.h"

std::atomic<u32>  SeqGenerator::m_value_32(1);
std::atomic<u16> SeqGenerator::m_value_16(1);

u32 SeqGenerator::operator()(u32) {
    return m_value_32++;
}

u16 SeqGenerator::operator()(u16) {
    return m_value_16++;
}

