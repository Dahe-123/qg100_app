/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_convert.cpp
创建作者:
创建日期:2020/02/11
文件功能:
文件版本:v1.0
****************************************************************/
#include <stdlib.h>
#include <string.h>
#include "basic/auto_convert.h"
#include "basic/auto_free.h"
#include "basic/auto_exception.h"
#include "basic/auto_common.h"

s32 Convert::String2Figure(const std::string& str, f32& figure) {
    figure = (f32)atof(str.c_str());
    return figure == 0.0 ? -1 : 0;
}

s32 Convert::String2Figure(const std::string& str, f64& figure) {
    figure = atof(str.c_str());
    return figure == 0.0 ? -1 : 0;
}

s32 Convert::String2Figure(const std::string& str, s32& figure) {
    figure = atoi(str.c_str());
    return 0;
}

s32 Convert::String2Figure(const std::string& str, u32& figure) {
    figure = (u32)atoi(str.c_str());
    return 0;
}

s32 Convert::String2Figure(const std::string& str, s64& figure) {
    figure = atoll(str.c_str());
    return 0;
}

s32 Convert::String2Figure(const std::string& str, u64& figure) {
    figure = (u64)atoll(str.c_str());
    return 0;
}

std::string Convert::StringReverse(const std::string& str) {
    std::string s(str.rbegin(), str.rend());
    return std::move(s);
}

u8* Convert::HexStrReverse(u8* str, u32 len) {
    u8* temp = new u8[len];
    AutoFree auto_free([ = ] { delete[] temp; });
    u8* anchor = temp;
    for (s32 i = len - 1; i >= 0; --i) {
        *temp++ = str[i];
    }
    memcpy(str, anchor, len);
    return str;
}

void Convert::HexStrReverse(DynamicArray& arr) {
    u8* temp = new u8[arr.Size()];
    AutoFree auto_free([ = ] { delete[] temp; });
    u8* anchor = temp;
    for (s32 i = arr.Size() - 1; i >= 0; --i) {
        *temp++ = arr[i];
    }
    memcpy(arr.Get(), anchor, arr.Size());
}

void Convert::HexStrByteReverse(u8* str, u32 len) {
    for (u32 i = 0; i < len; ++i) {
        u8 src = str[i];
        u8 des = 0;
        for (u8 j = 0; j < 8; j++) {
            if (src & 0x1) {
                des |= 1 << (7 - j);
            }
            else {
                des &= ~(1 << (7 - j));
            }
            src >>= 1;
        }
        str[i] = des;
    }
}

std::string Convert::HexStr2AscStr(const u8* hex_str, u32 len) {
    u8* temp = new u8[len * 2 + 1];
    memset(temp, 0x00, len * 2 + 1);
    AutoFree auto_free([ = ] { delete[] temp; });
    u8* proc_pointer = temp;
    for (u32 i = 0; i < len; i++) {
        *proc_pointer++ = H2A(*hex_str / 16);
        *proc_pointer++ = H2A(*hex_str % 16);
        hex_str++;
    }
    return std::move(std::string(ForceCast<s8*>(temp)));
}

s64 Convert::HexStr2Figure(const u8* hex_str, u32 len) {
    std::string&& str = HexStr2AscStr(hex_str, len);
    s64 x = 0;
    String2Figure(str, x);
    return x;
}

s32 Convert::AscStr2HexStr(const s8* asc_str, u8* hex_str, u32 hex_len) {
    if (asc_str == nullptr || hex_str == nullptr) {
        throw CommonException("buf null");
    }
    u32 str_len = strlen(asc_str);
    if ((str_len % 2) != 0 || hex_len < str_len / 2) {
        throw CommonException(0, "buf len invalid %d %d", str_len, hex_len);
    }

    const s8* s = asc_str;
    u8 h, l;
    hex_len = 0;
    while (str_len) {
        if (IS_SPACE(*s)) {
            s++;
            str_len -= 1;
            continue;
        }
        if (IS_FIGURE(*s)) {
            h = (*s - 48) << 4;
        }
        else if (IS_LOWERCASE(*s)) {
            h = (*s - 65 + 10) << 4;
        }
        else if (IS_UPPERCASE(*s)) {
            h = (*s - 97 + 10) << 4;
        }
        s++;
        if (IS_FIGURE(*s)) {
            l = (*s - 48);
        }
        else if (IS_LOWERCASE(*s)) {
            l = (*s - 65 + 10);
        }
        else if (IS_UPPERCASE(*s)) {
            l = (*s - 97 + 10);
        }
        s++;
        *hex_str++ = h + l;
        str_len -= 2;
        hex_len++;
    }
    return hex_len;
}

s32 Convert::AscStr2HexStr(const s8* asc_str, DynamicArray& arr) {
    if (asc_str == nullptr) {
        return -1;
    }
    u32 str_len = strlen(asc_str);

    const s8* s = asc_str;
    u8 h, l, add;

    while (str_len) {
        if (IS_SPACE(*s)) {
            s++;
            str_len -= 1;
            continue;
        }
        if (IS_FIGURE(*s)) {
            h = (*s - 48) << 4;
        }
        else if (IS_LOWERCASE(*s)) {
            h = (*s - 65 + 10) << 4;
        }
        else if (IS_UPPERCASE(*s)) {
            h = (*s - 97 + 10) << 4;
        }
        s++;
        if (IS_FIGURE(*s)) {
            l = (*s - 48);
        }
        else if (IS_LOWERCASE(*s)) {
            l = (*s - 65 + 10);
        }
        else if (IS_UPPERCASE(*s)) {
            l = (*s - 97 + 10);
        }
        s++;
        add = h + l;
        arr.PushBack(&add, sizeof(add));
        str_len -= 2;
    }
    return arr.Size();
}

std::string Convert::Ip2Str(const u8* ip_hex, u32 size) {
    std::string str;
    for (u32 i = 0; i < size; ++i) {
        str += Convert::Figure2String<u8>(*ip_hex);
        str += ".";
        ip_hex++;
    }
    str.erase(str.rfind("."), 1);//去除最后一个.
    return str;
}

s32 Convert::Str2Ip(std::string ip_str, u8* ip_hex, u32 size) {
    if (ip_hex == nullptr || size != 4) {
        return -1;
    }
    sscanf(ip_str.c_str(), "%d.%d.%d.%d", &ip_hex[0], &ip_hex[1], &ip_hex[2], &ip_hex[3]);
    return 0;
}

bool Convert::IsAllCertainValue(const void* buf, u32 size, u8 refer) {
    const u8* p = (const u8*)buf;
    for (u32 i = 0; i < size; ++i) {
        if (p[i] != refer) {
            return false;
        }
    }
    return true;
}

std::string Convert::Mac2Str(const u8* mac_hex, u32 size) {
    std::string&& str = StringFormat("%02x:%02x:%02x:%02x:%02x:%02x", mac_hex[0], mac_hex[1], mac_hex[2], mac_hex[3],
                                     mac_hex[4], mac_hex[5]);
    return str;
}

int Convert::Str2Mac(const char *input, u8 *mac_hex, u32 size) {
    if(input == nullptr){
        return 0;
    }
    int i = 0;
    int count = strlen(input);
    for (i = 0; i+1 < count; i +=2 ) {
        if(input[i] < '0' || input[i] > '9' || input[i+1] < '0' || input[i+1] > '9'){
            return 0;
        }
        if(i/2 >= size){
            return size;
        }
        mac_hex[i/2] = (input[i] - '0');
        mac_hex[i/2] = (mac_hex[i/2] << 4) + (input[i+1] - '0');
    }
    return i/2;
}

inline void Convert::Ltrim(std::string& src_str) {
    src_str.erase(src_str.begin(), std::find_if(src_str.begin(), src_str.end(), [](int ch) {
        return !std::isspace(ch);
    }));
}

std::vector<std::string> Convert::SplitString(const std::string& src_str, const std::string& delim_str,
        bool ignore_repeated) {
    std::string str_copy = src_str;
    std::vector<std::string> str_vec_result;
    std::replace_if(str_copy.begin(), str_copy.end(), [&](const char& c) {
        if (delim_str.find(c) != std::string::npos) {
            return true;
        }
        else {
            return false;
        }
    }, delim_str.at(0));
    std::size_t pos = str_copy.find(delim_str.at(0));
    std::string added_string = "";
    while (pos != std::string::npos) {
        added_string = str_copy.substr(0, pos);
        if (!added_string.empty() || !ignore_repeated) {
            str_vec_result.push_back(added_string);
        }
        str_copy.erase(str_copy.begin(), str_copy.begin() + pos + 1);
        pos = str_copy.find(delim_str.at(0));
    }
    added_string = str_copy;
    if (!added_string.empty() || !ignore_repeated) {
        str_vec_result.push_back(added_string);
    }
    return str_vec_result;
}

std::string Convert::ChangeCase(const std::string& value, bool lower_case) {
    int32_t len = value.length();
    std::string new_value(value);
    for (std::string::size_type i = 0, l = new_value.length(); i < l; ++i) {
        new_value[i] = lower_case ? tolower(new_value[i]) : toupper(new_value[i]);
    }
    return new_value;
}

s32 Convert::Str2Int(const s8 *str) {
    int len = strlen(str);
    if(len >10){
        return 0;
    }
    for(int i = 0;i < len;++i){
        if(str[i] < '0' || str[i] > '9'){
            return 0;
        }
    }
    return atoi(str);
}
