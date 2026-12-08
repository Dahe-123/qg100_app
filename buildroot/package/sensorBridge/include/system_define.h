/****************************************************************
    Copyright(c) 2021-2020 
    文件名称:   system_define.h
    创建作者:   
    创建日期:   2019/12/30
    文件功能:   系统最基础定义
    文件版本:v1.0
****************************************************************/
#ifndef _SYSTEM_DEFINE_H_
#define _SYSTEM_DEFINE_H_

//using namespace std;

//布尔型请使用系统自带的bool
typedef unsigned char           u8;
typedef char                    s8;
typedef unsigned short          u16;
typedef short                   s16;
typedef unsigned int            u32;
typedef int                     s32;
typedef unsigned long long      u64;
typedef long long               s64;
typedef float                   f32;
typedef double                  f64;

/*******************************************************************************
  基础宏函数
********************************************************************************/
//获得相应类型的极值
#define MAX_UINT8               ((u8)  ~((u8) 0))
#define MAX_UINT16              ((u16) ~((u16)0))
#define MAX_UINT32              ((u32) ~((u32)0))
#define MAX_UINT64              ((u64) ~((u64)0))

#define MAX_INT8                ((s8)  (MAX_UINT8  >> 1))
#define MAX_INT16               ((s16) (MAX_UINT16 >> 1))
#define MAX_INT32               ((s32) (MAX_UINT32 >> 1))
#define MAX_INT64               ((s64) (MAX_UINT64 >> 1))

#define MIN_INT8                ((s8)  ~MAX_INT8)
#define MIN_INT16               ((s16) ~MAX_INT16)
#define MIN_INT32               ((s32) ~MAX_INT32)
#define MIN_INT64               ((s64) ~MAX_INT64)

#define STR_OFF(str, item)      ((unsigned int)((unsigned long long)(&((str)0)->item)))             //获取结构体元素偏移量
#define STR_SIZE(str, item)     ((unsigned int)((unsigned long long)(sizeof(((str)0)->item))))       //获取结构体元素大小
#define ARR_SIZE(a)             ((unsigned int)((unsigned long long)(sizeof((a))/sizeof((a[0])))))   //获取数据元素个数
#define STR_SIZE0(str, item)    ((unsigned int)(sizeof(((str)0)->item[0])))     //获取结构体数组元素的单个大小
#define OFF(str, item)          STR_OFF(str, item)
#define SIZE(str, item)         STR_SIZE(str, item)

#define TEST_BIT(a, b)          ((a) & (1 << (b)))                              //测试位([0, 31])
#define SET_BIT(a, b)           ((a) |= (1 << (b)))                             //置位([0, 31])
#define CLR_BIT(a, b)           ((a) &= (~(1 << (b))))                          //清位([0, 31])

#define GET_MIN(a, b)           (((a) <= (b)) ? (a) : (b))                      //获取最小值
#define GET_MAX(a, b)           (((a) >= (b)) ? (a) : (b))                      //获取最大值

#define BCD2DEC(x)              (((x)&0x0F)+((x)>>4)*10)
#define DEC2BCD(x)              ((((x)/10)<<4)+(x)%10)

#define H2A(x)                  ((x) >= 0 && (x) <= 9) ? (48 + (x)) : (65 + (x) - 10);

#define IS_SPACE(a)             (a == 0x20)
#define IS_FIGURE(a)            (a >= 48 && a <=  57)
#define IS_LOWERCASE(a)         (a >= 65 && a <=  90)
#define IS_UPPERCASE(a)         (a >= 97 && a <= 122)

#define GET_U32_BYTE1(x)        ((x >> 24) & 0x000000FF)
#define GET_U32_BYTE12(x)       ((x >> 16) & 0x0000FFFF)
#define GET_U32_BYTE34(x)       ((x) & 0x0000FFFF)
#define GET_U32_BYTE123(x)      ((x >> 8) & 0x00FFFFFF)
#define GET_U32_BYTE3(x)        ((x >> 8) & 0x000000FF)
#define GET_U32_BYTE4(x)        (x & 0x000000FF)
#define ARRAY_SIZE(a)           (sizeof(a) / sizeof(a[0]))

#define INVALID_1BYTE           0xEE
#define INVALID_2BYTE           0xEEEE
#define INVALID_4BYTE           0xEEEEEEEE
#define INVALID_8BYTE           0xEEEEEEEEEEEEEEEE

//禁止构造函数
#define DISALLOW_CONSTRUCTOR(Type) \
    Type() = delete

//禁止拷贝构造和赋值构造
#define DISALLOW_COPY_AND_ASSIGN(Type) \
    Type(const Type&) = delete; \
    Type& operator=(const Type&) = delete

//设置该类只能是单例类，即内存中有且只能有一份
#define ONLY_SINGLETON_CLASS(Type) \
    DISALLOW_CONSTRUCTOR(Type); \
    DISALLOW_COPY_AND_ASSIGN(Type)

/********************************************************************
    函数名:ForceCast
    输　入:From:原类型
    输　出:
    返  回:To:转换后类型
    功  能:C类型强制转换替代模板函数
********************************************************************/
template<typename To, typename From>
inline To ForceCast(From f) {
    //TODO()未来可考虑使用static_cast实现
    return (To)f;
}

#endif