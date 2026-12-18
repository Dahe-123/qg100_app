/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_find.h
创建作者:
创建日期:2020/04/30
文件功能:
文件版本: v1.0
****************************************************************/
#ifndef _AUTO_FIND_H_
#define _AUTO_FIND_H_
#include <string>
#include <string.h>
#include <vector>
#include "system_define.h"

template<typename T>
bool default_compare(const T& a, const T& b) {
   return a < b;
}

/********************************************************************
* 函数名:BinarySearch
* 输　入:elements：   待查找的数组
*       length：     数组元素个数
*       target：     查找目标
*       less：       默认查找函数
* 输　出:
* 返  回:>=0:找到的元素数组下标 <0 没找到
* 功  能:二分查找算法，输入数组必须经过排序
********************************************************************/
template<typename T>
s32 BinarySearch(const T elements[], u32 length, const T& target,
                 bool(*less)(const T& a, const T& b) = default_compare<T>) {
   s32 low, mid, height;
   low = 0;
   height = length - 1;

   while (low <= height) {
      mid = (low + height) / 2;
      if (less(elements[mid], target)) {
         low = mid + 1;
      }
      else if (less(target, elements[mid])) {
         height = mid - 1;
      }
      else {
         return mid;
      }
   }
   return -1;
}

//高级查找
class AdvancedSearch {
public:
    /********************************************************************
    * 函数名:Search
    * 输　入:source 需要被查找的字节串
    *       dest   查找字节串
    * 输　出:
    * 返  回:
    * 功  能:
    ********************************************************************/
    static s32 Search(const std::string& source, const std::string& dest);
    static s32 Search(const s8* source, const s8* dest);
    /********************************************************************
    * 函数名:Search
    * 输　入:source 需要被查找的字节串  R"(../../devices/soc.0/1c1c000.ehci2-controller/usb2/2-1/2-1.1/2-1.1:1.0/tty/ttyACM0)";
    *       partten 模式匹配字符串 R"(2-1/2-1.(\d)/.*2-1.\1:1.([0-9])/.*ttyACM)";
    *       match_strings 匹配字符捕获集合
    * 输　出:
    * 返  回:
    * 功  能:用正则表达式匹配字符串，并获得捕获字符内容
    ********************************************************************/
    //进行模式匹配时，请先用类MTracer测试通过后再写！
    static s32 Search(const std::string& source, const std::string& partten, std::vector<std::string>& match_strings);
};

/*  demo
    string line = R"(../../devices/soc.0/1c1c000.ehci2-controller/usb2/2-1/2-1.1/2-1.1:1.0/tty/ttyACM0)";
    string partten = R"(2-1/2-1.(\d)/.*2-1.\1:1.([0-9])/.*ttyACM)";
    std::vector<std::string> match_strings;
    s32 ret = AdvancedSearch::Search(line, partten, 2, match_strings);
*/

#endif