/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_common.h
创建作者:
创建日期:2022/09/02
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_COMMON_H_
#define _AUTO_COMMON_H_
#include <stdarg.h>
#include "system_define.h"

bool IsAllBcd(const u8* data, u16 len);
bool IsBcd(u8 data);

std::string StringFormat(const s8* format, ...);

#endif //_AUTO_COMMON.H_
