/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_base64.h
创建作者:
创建日期:2021/9/25
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_BASE64_H_
#define _AUTO_BASE64_H_
#include <string>
#include "system_define.h"

class Base64 {
public:
    static inline bool IsBase64(unsigned char c) {
        return (isalnum(c) || (c == '+') || (c == '/'));
    }
    static u32 Encode(const u8* bytes_to_encode, u32 in_len, u8* encoded_buffer, u32& out_len);
    static u32 Decode(const u8* encoded_string, u32 in_len, u8* decoded_buffer, u32& out_len);
    static std::string base64_chars;
};


#endif //_AUTO_BASE64_H_