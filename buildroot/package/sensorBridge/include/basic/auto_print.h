/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_print.h
创建作者:
创建日期:2020/03/04
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_PRINT_H_
#define _AUTO_PRINT_H_
#include <memory>
#include <atomic>
#include <vector>
#include "system_define.h"
#include "term_define.h"
#include "basic/auto_singleton.h"
#include "basic/auto_pipe.h"
#include "basic/auto_mutex.h"
#include "basic/auto_timer.h"

#define NONE    0
#define RED     31
#define GREEN   32
#define YELLOW  33
#define BLUE    34
#define PINK    35
#define CYAN    36
#define WHITE   37

#define MAX_BYTE_BUNCH_SIZE 2500

#define HEX2ASC(hex_str, hex_len)   LogManager::HexStr2AscStr(hex_str, hex_len).get()

#define LogD(TAG, format, ...)  do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, NONE,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN(TAG, format, ...)  do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, NONE,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE(TAG, format, ...)  do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, NONE,  format, ##__VA_ARGS__);    \
} while (0);

#define LogD_R(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, RED,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN_R(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, RED,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE_R(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, RED,  format, ##__VA_ARGS__);    \
} while (0);

#define LogD_G(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, GREEN,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN_G(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, GREEN,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE_G(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, GREEN,  format, ##__VA_ARGS__);    \
} while (0);

#define LogD_Y(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, YELLOW,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN_Y(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, YELLOW,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE_Y(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, YELLOW,  format, ##__VA_ARGS__);    \
} while (0);

#define LogD_B(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, BLUE,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN_B(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, BLUE,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE_B(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, BLUE,  format, ##__VA_ARGS__);    \
} while (0);

#define LogD_P(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, PINK,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN_P(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, PINK,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE_P(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, PINK,  format, ##__VA_ARGS__);    \
} while (0);

#define LogD_C(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, CYAN,  format, ##__VA_ARGS__);    \
} while (0);

#define LogN_C(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, CYAN,  format, ##__VA_ARGS__);    \
} while (0);

#define LogE_C(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, CYAN,  format, ##__VA_ARGS__);    \
} while (0);

/****************************************************************************************************/

#define LOGD(TAG, format, ...)  do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, NONE,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN(TAG, format, ...)  do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, NONE,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE(TAG, format, ...)  do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, NONE,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGD_R(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, RED,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN_R(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, RED,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE_R(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, RED,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGD_G(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, GREEN,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN_G(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, GREEN,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE_G(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, GREEN,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGD_Y(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, YELLOW,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN_Y(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, YELLOW,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE_Y(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, YELLOW,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGD_B(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, BLUE,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN_B(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, BLUE,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE_B(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, BLUE,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGD_P(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, PINK,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN_P(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, PINK,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE_P(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, PINK,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGD_C(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_DEBUG,    TAG, CYAN,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGN_C(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_NORMAL,    TAG, CYAN,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOGE_C(TAG, format, ...)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->LogPrintf(LOG_LEVEL_ERROR,    TAG, CYAN,  format" \t<%s:%d>", ##__VA_ARGS__, __FILE__, __LINE__);    \
} while (0);

#define LOG_SYNC(TAG)    do {    \
    LogManager* p = LogManager::GetInstance();    \
    p->Sync();    \
    SleepMSec(2000);    \
} while (0);


//日志级别分类
typedef enum _tagLogLevel {
    LOG_LEVEL_DEBUG = 1,        //仅打印，不保存 保存普通流程打印信息
    LOG_LEVEL_NORMAL,           //定期保存至文件的日志，带缓存，掉电后没同步的会丢失
    LOG_LEVEL_ERROR,            //立即保存至文件的日志
    LOG_LEVEL_NUM
} LogLevel;

#define MAX_SINGLE_LOG_COUNT             5000       //单条日志最大长度

#define NORMAL_NAME             "logn-%07u-normal.txt"
#define ERROR_NAME              "loge-%07u-error.txt"

#define ERR_SN                  "sn-error-record.txt"   //错误日志的序号文件
#define NORMAL_SN               "sn-normal-record.txt"  //一般日志的序号文件

#define LOG_SWITCH_BYTE                 1024 * 5120                //日志切换最大字节数
#define MAX_NORMAL_ZIP_LOGS_ON_DISK     10                        //普通日志压缩包保留数量
#define MAX_ERROR_ZIP_LOGS_ON_DISK      2                          //错误日志压缩包保留数量
#define MAX_LOG_CACHE_COUNT             20                         //普通日志最大缓存条数，超出此值，写入FLASH
#define MAX_LOG_POOL_BYTES              (MAX_LOG_CACHE_COUNT * 128) //普通日志缓存池最大缓存字节数
#define DEFAULT_ERROR_LOG_BYTES         1024                        //错误日志默认大小
#define MAX_LOG_DIR_SPACE               1024*1024*30                //日志目录最大给定空间，用于发生致命错误时，保护终端存储空间不会被占满
#define NORMAL_SYNC                     60                          //普通日志同步时间 秒
#define ERROR_SYNC                      200                         //错误日志同步时间 毫秒

class LogManager {
public:
    friend class Singleton<LogManager>;
    ~LogManager();
    static LogManager* GetInstance();
    s32 Run();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:日志初始化
    ********************************************************************/
    s32 LoggerInit(std::string root_path);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:标准日志输出接口
    ********************************************************************/
    void LogPrintf(LogLevel log_level, const s8* tag, s32 color, const s8* format, ...);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:格式化hex串，转换成字符串打印，最多转换MAX_BYTE_BUNCH_SIZE字节，
    *        后续用...表示
    ********************************************************************/
    static std::unique_ptr<s8> HexStr2AscStr(const u8* hex_str, u32 hex_len);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:立即同步
    ********************************************************************/
    void Sync();
private:
    LogManager();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:打印日志到设备
    ********************************************************************/
    void PrintfToDev(s32 color, const s8* content);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:读取日志记录序号
    ********************************************************************/
    s32 ReadCurrentLogSn(LogLevel log_level);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:创建标准日志头
    ********************************************************************/
    void CreateLogPreFix(const s8* tag, s8* buffer, u32& buffer_size);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:
    ********************************************************************/
    s32 WriteToFlash(LogLevel log_level, std::string& buffer);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:日志序号-文件切换
    ********************************************************************/
    s32 LogSwitch();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:日志压缩
    ********************************************************************/
    s32 LogCompress(LogLevel log_level, u32 sn);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:写日志序号文件
    ********************************************************************/
    s32 WriteCurrentLogSn(LogLevel log_level, u32 log_sn);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:日志清理
    ********************************************************************/
    s32 LogClean();

    static LogManager* m_instance;
    std::string m_log_root_path;            //日志根路径
    std::string m_curr_normal_name;         //当前普通日志文件名
    std::string m_curr_error_name;          //当前错误日志文件名

    s8 m_dev_name[32];                      //打印设备的名称
    MutexLock m_lock;
    u32 m_curr_total_num;                   //当前日志缓存条数
    u32 m_curr_total_len;                   //当前日志缓存池中字节总长度
    Timer* m_timer;                         //定时器
    Timer* m_error_timer;                   //错误定时器
    std::string m_curr_buffer;              //当前日志buffer
    std::string m_curr_error_buffer;        //当前错误日志buffer
    std::string m_cache_buffer;             //待写入磁盘的buffer
    std::string m_cache_error_buffer;       //待写入磁盘的错误buffer

    u32 m_current_normal_sn;                //当前普通日志sn
    u32 m_current_error_sn;                 //当前错误日志sn
    bool m_sync_flag;                       //log立即同步标志(写flash)
    bool m_zipped_flag;                     //log被压缩标志，0未压缩 1 被压缩
};

#endif