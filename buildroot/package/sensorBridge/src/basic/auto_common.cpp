/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_common.cpp
创建作者:
创建日期:2022/09/02
文件功能:
文件版本:v1.0
****************************************************************/
#include <string>
#include "basic/auto_common.h"
#include "basic/auto_free.h"

bool IsAllBcd(const u8* data, u16 len) {
    u16 i = 0;
    if ((nullptr == data) || (len == 0)) {
        return false;
    }
    for (i = 0; i < len; i++) {
        if (!IsBcd(data[i])) {
            return false;
        }
    }
    return true;
}

bool IsBcd(u8 data) {
    u8 n = 0;
    n = data & 0x0F;
    if (n > 9) {
        return false;
    }
    n = (data & 0xF0) >> 4;
    if (n > 9) {
        return false;
    }
    return true;
}

std::string StringFormat(const s8* format, ...) {
    va_list marker;
    va_start(marker, format);
    s32 num_of_chars = vsnprintf(0, 0, format, marker);
    va_end(marker);
    //防止出现格式化%07d这种，字节数会越界的，所以，申请内存需多申请一些

    va_start(marker, format);
    s8* str = new s8[num_of_chars + 32];
    AutoFree auto_free([=] { delete[] str; });
    vsnprintf(str, num_of_chars + 32, format, marker);
    va_end(marker);
    return str;
}