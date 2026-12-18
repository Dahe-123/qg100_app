/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_convert.h
创建作者:
创建日期:2020/02/11
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_CONVERT_H_
#define _AUTO_CONVERT_H_
#include <vector>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include "system_define.h"
#include "basic/auto_array.h"

class Convert {
public:
    /********************************************************************
    * 函数名:Figure2String
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能: 给定两个整数，分别表示分数的分子 numerator 和分母 denominator，以字符串形式返回小数
    ********************************************************************/
    template<typename T, typename U>
    static std::string Figure2String(T numerator, U denominator);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:数字转字符串
    ********************************************************************/
    template<typename T>
    static std::string Figure2String(T figure);
    /********************************************************************
    * 函数名:String2Figure
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:字符串转数字
    ********************************************************************/
    static s32 String2Figure(const std::string& str, f32& figure);
    static s32 String2Figure(const std::string& str, f64& figure);
    static s32 String2Figure(const std::string& str, s32& figure);
    static s32 String2Figure(const std::string& str, u32& figure);
    static s32 String2Figure(const std::string& str, s64& figure);
    static s32 String2Figure(const std::string& str, u64& figure);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:16进制字符串转16进制数 "11223344" -> 0x11223344
    ********************************************************************/
    template<typename T>
    static s32 String2Hex(const std::string& str, T& hex_value);
    /********************************************************************
    * 函数名:StringReverse
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:字符串反转
    ********************************************************************/
    static std::string StringReverse(const std::string& str);
    /********************************************************************
    * 函数名:HexStrReverse
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:字节串反转
    ********************************************************************/
    static u8* HexStrReverse(u8* str, u32 len);
    static void HexStrReverse(DynamicArray& arr);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:字节串每个字节进行逆序 01 02 -> 80 40
    ********************************************************************/
    static void HexStrByteReverse(u8* str, u32 len);
    /********************************************************************
    * 函数名:HexStr2AscStr
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:16进制字节串转字符串
    ********************************************************************/
    static std::string HexStr2AscStr(const u8* hex_str, u32 len);
    /********************************************************************
    * 函数名:HexStr2Figure
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:16进制字节串转数字
    ********************************************************************/
    static s64 HexStr2Figure(const u8* hex_str, u32 len);
    /********************************************************************
    * 函数名:HexStr2AscStr
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:字符串转16进制字节串
    ********************************************************************/
    static s32 AscStr2HexStr(const s8* asc_str, u8* hex_str, u32 hex_len);
    static s32 AscStr2HexStr(const s8* asc_str, DynamicArray& arr);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:ip地址和字符串互相转换
    ********************************************************************/
    static std::string Ip2Str(const u8* ip_hex, u32 size);
    static s32 Str2Ip(std::string ip_str, u8* ip_hex, u32 size);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:查看指针空间是否是同一固定值
    ********************************************************************/
    static bool IsAllCertainValue(const void* buf, u32 size, u8 refer);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:MAC地址和字符串互相转换
    ********************************************************************/
    static std::string Mac2Str(const u8* mac_hex, u32 size);

    static int Str2Mac(const char *input,u8* mac_hex, u32 size);

    static s32 Str2Int(const s8 *str);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:去除字符串左侧的空白字符
    ********************************************************************/
    static void Ltrim(std::string& src_str);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:按指定字符分割字符串
    ********************************************************************/
    static std::vector<std::string> SplitString(const std::string& src_str, const std::string& delim_str, bool ignore_repeated);
    /********************************************************************
    * 函数名:
    * 输　入:lower_case 1 小写  0 大写
    * 输　出:
    * 返  回:
    * 功  能:转换大小写
    ********************************************************************/
    static std::string ChangeCase(const std::string &value, bool lower_case);
};

#endif

template<typename T, typename U>
inline std::string Convert::Figure2String(T numerator, U denominator) {
    s64 num = (s64)(numerator);
    s64 den = (s64)(denominator);
    std::string res;
    if (num * den < 0) {
        res += "-";
    }
    num = abs(num);
    den = abs(den);
    res += std::to_string(num / den);
    num %= den;
    if (num == 0) {
        return res;
    }
    res += ".";
    while (num != 0) {
        num *= 10;
        res += std::to_string(num / den);
        num %= den;
    }
    return res;
}

template<typename T>
inline std::string Convert::Figure2String(T figure) {
    /* 系统重载了多种类型
    string to_string (int val);
    string to_string (long val);
    string to_string (long long val);
    string to_string (unsigned val);
    string to_string (unsigned long val);
    string to_string (unsigned long long val);
    string to_string (float val);
    string to_string (double val);
    string to_string (long double val);
    */
    return std::to_string(figure);
}

template<typename T>
inline s32 Convert::String2Hex(const std::string& str, T& hex_value) {
    sscanf(str.c_str(), "%08x", &hex_value);
    return 0;
}
