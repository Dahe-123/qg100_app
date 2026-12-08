/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_crc.h
创建作者:
创建日期:2020/6/8
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_CRC_H_
#define _AUTO_CRC_H_
#include "basic/basic_include_all.h"

extern u16 ppp_fcs_16(u16 fcs, u8* cp, s32 len);
extern u16 CalcCRC16(const u8* cp, s32 len);
extern bool CheckCRC16(u16 crc, const u8* cp, s32 len);
//安全加固校验计算
extern u32 SecCrc32(const u8* buf, s32 len);
//校验和计算
extern u8 CheckSum(const u8* buf, s32 len);
//控制模块crc
extern u16 CalcControlCrc(u8* puch_msg, u16 data_len);

#endif //_AUTO_CRC_H_