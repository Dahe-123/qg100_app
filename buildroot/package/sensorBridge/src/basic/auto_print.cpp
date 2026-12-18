/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_print.cpp
创建作者:
创建日期:2020/03/04
文件功能:
文件版本:v1.0
****************************************************************/
#include <string>
#include <sys/time.h>
#include <unistd.h>
#include "term_define.h"
#include "app_divide.h"
#include "file_path_define.h"
#include "basic/auto_print.h"
#include "basic/auto_thread.h"
#include "basic/auto_file.h"
#include "basic/auto_free.h"
#include "basic/auto_convert.h"
#include "basic/auto_sleep.h"
#include "basic/auto_common.h"

#undef TAG
#define TAG "Logger:"

LogManager* LogManager::m_instance = nullptr;

LogManager::LogManager()
    : m_current_normal_sn(0), m_current_error_sn(0), m_timer(nullptr), m_error_timer(nullptr),
      m_curr_total_len(0), m_curr_total_num(0), m_sync_flag(false), m_zipped_flag(false) { 

    //获取打印设备名
    memset(m_dev_name, 0x00, sizeof(m_dev_name));
    s32 r = ttyname_r(STDIN_FILENO, m_dev_name, sizeof(m_dev_name));
    if (r == 0) {
        printf("获取打印设备名%s\n", m_dev_name);
    }
    else {
        memcpy(m_dev_name, "/dev/pts/0", strlen("/dev/pts/0"));
        printf("获取打印设备名失败 默认使用网口0打印\n");
        //memcpy(m_dev_name, "/dev/console", strlen("/dev/console"));
        //printf("获取打印设备名失败 默认使用debug打印\n");
    }

    m_timer = new Timer(Timer::TIMER_SEC, NORMAL_SYNC);
    m_timer->Start();
    m_error_timer = new Timer(Timer::TIMER_MSEC, ERROR_SYNC);
    m_error_timer->Start();
    m_curr_buffer.reserve(MAX_LOG_POOL_BYTES);
    m_cache_buffer.reserve(MAX_LOG_POOL_BYTES);
    m_curr_error_buffer.reserve(DEFAULT_ERROR_LOG_BYTES);
    m_cache_error_buffer.reserve(DEFAULT_ERROR_LOG_BYTES);
}

LogManager::~LogManager() {
    if (m_timer) {
        delete m_timer;
        m_timer = nullptr;
    }
    if (m_error_timer) {
        delete m_error_timer;
        m_error_timer = nullptr;
    }
}

LogManager* LogManager::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<LogManager>::Instance();
    }
    return m_instance;
}

s32 LogManager::LoggerInit(std::string root_path) {
    m_log_root_path = root_path;
    DirFileBase::MakeDir(m_log_root_path.c_str());
    LogD(TAG, "日志目录[%s] 创建成功\n", m_log_root_path.c_str());
    m_current_normal_sn = ReadCurrentLogSn(LOG_LEVEL_NORMAL);
    m_current_error_sn = ReadCurrentLogSn(LOG_LEVEL_ERROR);
    if ((m_current_normal_sn < 0) || (m_current_error_sn < 0)) {
        LogD_C(TAG, "LoggerInit error, normal_sn(%d), error_sn(%d)\n", \
               m_current_normal_sn, m_current_error_sn);
        return false;
    }
    m_curr_normal_name = root_path;
    m_curr_normal_name += StringFormat(NORMAL_NAME, m_current_normal_sn);

    m_curr_error_name = root_path;
    m_curr_error_name += StringFormat(ERROR_NAME, m_current_error_sn);

    LogD_Y(TAG, "normal_sn(%s) error_sn:(%s)\n", m_curr_normal_name.c_str(), m_curr_error_name.c_str());
    return true;
}

s32 LogManager::Run() {
    if (m_error_timer->IsEnd()) {
        {
            MutexGuard lock(m_lock);
            m_curr_error_buffer.swap(m_cache_error_buffer);
        }
        WriteToFlash(LOG_LEVEL_ERROR, m_cache_error_buffer);
        m_error_timer->Reset(Timer::TIMER_MSEC, ERROR_SYNC);
    }
    if (m_sync_flag || m_timer->IsEnd()) {
        m_sync_flag = false;
        {
            MutexGuard lock(m_lock);
            m_curr_buffer.swap(m_cache_buffer);
        }
        WriteToFlash(LOG_LEVEL_NORMAL, m_curr_buffer);
        LogSwitch();
        LogClean();
        m_timer->Reset(Timer::TIMER_SEC, NORMAL_SYNC);
    }
    return 0;
}

void LogManager::LogPrintf(LogLevel log_level, const s8* tag, s32 color, const s8* format, ...) {
    if (tag == nullptr || format == nullptr) {
        return;
    }
    s8 tmp[MAX_SINGLE_LOG_COUNT] = {0};
    u32 log_total_len;
    s8* log_buffer;
    u32 fix_pre_len;
    va_list ap;
    va_start(ap, format);

    int dicey_len = vsnprintf(tmp, MAX_SINGLE_LOG_COUNT, format, ap);
    if (dicey_len >= MAX_SINGLE_LOG_COUNT) { //说明内容会被截断，
        dicey_len = MAX_SINGLE_LOG_COUNT;
        tmp[dicey_len - 2] = '\n'; //倒数第二个字符 强制写成换行符
    } else if (dicey_len < 0) {//说明vsnprintf遇到错误
        return;
    }
    //tmp[dicey_len - 1] = '\0'; //不需要，vsnprintf自动在[dicey_len - 1]处填充结束符'\0'
    log_total_len = dicey_len + 128;
    log_buffer = new s8[log_total_len + 1];

    memset(log_buffer, 0, log_total_len +1);
    AutoFree auto_free([ = ] { delete[] log_buffer; });
    fix_pre_len = log_total_len;
    CreateLogPreFix(tag, log_buffer, fix_pre_len);
    log_buffer[20] = (log_level == LOG_LEVEL_NORMAL) ? 'N' \
                    : ((log_level == LOG_LEVEL_DEBUG) ? 'D' : 'E');
    strcpy(log_buffer + fix_pre_len, tmp); //包括结尾的'\0'字符, 并在'\0'字符处停止拷贝

    va_end(ap);
    PrintfToDev(color, log_buffer);
    if (log_level == LOG_LEVEL_DEBUG) {
        MutexGuard lock(m_lock);
        m_curr_total_num++;
        m_curr_total_len += dicey_len + fix_pre_len;
        m_cache_buffer.append(log_buffer);
        return;
    }else if (log_level == LOG_LEVEL_NORMAL) {
        MutexGuard lock(m_lock);
        m_curr_total_num++;
        m_curr_total_len += dicey_len + fix_pre_len;
        m_cache_buffer.append(log_buffer);
    }else if(log_level == LOG_LEVEL_ERROR) {
        MutexGuard lock(m_lock);
        m_curr_total_num++;
        m_curr_total_len += dicey_len + fix_pre_len;
        m_cache_error_buffer.append(log_buffer);
        m_cache_buffer.append(log_buffer);
    }else{
        return;
    }

    if (m_curr_total_num >= MAX_LOG_CACHE_COUNT || m_curr_total_len >= MAX_LOG_POOL_BYTES) {
        m_curr_total_num = 0;
        m_curr_total_len = 0;
        Sync();
    }else{
        m_sync_flag = true;
    }
    return;
}

std::unique_ptr<s8> LogManager::HexStr2AscStr(const u8* hex_str, u32 hex_len) {
    if (hex_str == nullptr || hex_len == 0) {
        //return std::shared_ptr<s8>(nullptr);
        return std::unique_ptr<s8>();
    }
    const u8* anchor = hex_str;
    u32 malloc_size = hex_len * 2 + 1;
    u32 convert_size = hex_len;
    //如果打印长度过长，只打印前面2500字节，后面的用...打印
    if (hex_len >= MAX_BYTE_BUNCH_SIZE) {
        malloc_size = MAX_BYTE_BUNCH_SIZE * 2 + 256;
        convert_size = MAX_BYTE_BUNCH_SIZE;
    }
    std::unique_ptr<s8> pointer(new s8[malloc_size]);

    s8* p = pointer.get();
    for (u32 i = 0; i < convert_size; ++i) {
        *p++ = H2A(*hex_str / 16);
        *p++ = H2A(*hex_str % 16);
        hex_str++;
    }
    if (hex_len >= MAX_BYTE_BUNCH_SIZE) {
        const s8* omit = " ... ... ";
        memcpy(p, omit, strlen(omit));
        p += strlen(omit);
        //打印尾巴上的100字节
        const u8* tail_pointer = &anchor[hex_len - 100];
        for (u32 i = 0; i < 100; ++i) {
            *p++ = H2A(*tail_pointer / 16);
            *p++ = H2A(*tail_pointer % 16);
            tail_pointer++;
        }
    }
    *p = 0;//结束符
    return pointer;
}

void LogManager::Sync() {
    LogN(TAG, "log sync\n");
    m_sync_flag = true;
    //SleepMSec(2000);
}

void LogManager::PrintfToDev(s32 color, const s8* content) {
    if (FileBase::Exists(m_dev_name) == false ||
        FileBase::Exists(LOG_INDICATE) == false) {
        return;
    }
    FILE* fp = fopen(m_dev_name, "w");
    fprintf(fp, "\033[%dm%s\033[0m", color, content);
    fclose(fp);
}

s32 LogManager::ReadCurrentLogSn(LogLevel log_level) {
    std::string path = m_log_root_path;
    path += (log_level == LOG_LEVEL_NORMAL) ? NORMAL_SN : ERR_SN;
    FileBase file(path.c_str());
    //如果文件不存在，则新创建，然后序号从1开始
    if (file.Exists() == false) {
        LogD_C(TAG, "LogSn(%s) not exist\n", path.c_str());
        if (file.Open() == false) {
            LogD_C(TAG, "LogSn(%s) Open error\n", path.c_str());
            return -1;
        }
        if (file.Write("1\n") == false) {
            LogD_C(TAG, "LogSn(%s) Write error\n", path.c_str());
            return -1;
        }
        return 1;
    }
    else {
        if (file.Open() == false) {
            LogD_C(TAG, "LogSn(%s) Open error\n", path.c_str());
            return -1;
        }
        s8 sn_str[10] = { 0 };
        file.Seek(0);
        u8 read_len = file.Read(sn_str, sizeof(sn_str));
        if (read_len < 0) {
            LogD_C(TAG, "LogSn(%s) Read error\n", path.c_str());
            return -1;
        }
        return atoi(sn_str);
    }
}

void LogManager::CreateLogPreFix(const s8* tag, s8* buffer, u32& buffer_size) {
    struct timeval  tv;
    struct tm time;
    gettimeofday(&tv, nullptr);
    localtime_r(&tv.tv_sec, &time);
    buffer_size = snprintf(buffer, 35, "[%02d-%02d %02d:%02d:%02d.%03ld D %u-%u %s", \
                           1 + time.tm_mon, \
                           time.tm_mday, \
                           time.tm_hour, \
                           time.tm_min, \
                           time.tm_sec, \
                           tv.tv_usec / 1000, \
                           ThreadObjectAbstract::GetPid(), \
                           ThreadObjectAbstract::GetTid(), \
                           tag);
    if(buffer_size < 34){
        memset(buffer+buffer_size,' ',34-buffer_size);
    }
    buffer_size = 34;
    buffer[buffer_size++] = ']';
    buffer[buffer_size++] = ' ';
    return ;
}

s32 LogManager::WriteToFlash(LogLevel log_level, std::string& buffer) {
    if (buffer.size() == 0) {
        return 0;
    }
    std::string& str_name = log_level == LOG_LEVEL_NORMAL ? m_curr_normal_name : m_curr_error_name;
    FileBase file(str_name.c_str(), true);
    file.Seek(0, FileBase::SEEK_TYPE_END);
    file.Write(buffer.data(), buffer.size());
    file.Close();
    buffer.clear();
    buffer.reserve(log_level == LOG_LEVEL_NORMAL ? MAX_LOG_POOL_BYTES : DEFAULT_ERROR_LOG_BYTES);
    //system("sync");
    return 0;
}

s32 LogManager::LogSwitch() {
    //LogD_C("LogSwitch", "log file name(%s),size:(%d)\n", m_curr_normal_name.c_str(), FileBase::Size(m_curr_normal_name.c_str()));
    if (FileBase::Size(m_curr_normal_name.c_str()) > LOG_SWITCH_BYTE) {
        LogD_C(TAG, "switch normal log:%d->%d\n", m_current_normal_sn, m_current_normal_sn + 1);
        LogCompress(LOG_LEVEL_NORMAL, m_current_normal_sn);
        m_current_normal_sn++;
        WriteCurrentLogSn(LOG_LEVEL_NORMAL, m_current_normal_sn);
        m_curr_normal_name = m_log_root_path;
        m_curr_normal_name += StringFormat(NORMAL_NAME, m_current_normal_sn);
        m_zipped_flag = true;
    }
    //LogD_C("LogSwitch", "log file name(%s),size:(%d)\n", m_curr_error_name.c_str(), FileBase::Size(m_curr_error_name.c_str()));
    if (FileBase::Size(m_curr_error_name.c_str()) > LOG_SWITCH_BYTE) {
        LogD_C(TAG, "switch error log:%d->%d\n", m_current_error_sn, m_current_error_sn + 1);
        LogCompress(LOG_LEVEL_ERROR, m_current_error_sn);
        m_current_error_sn++;
        WriteCurrentLogSn(LOG_LEVEL_ERROR, m_current_error_sn);
        m_curr_error_name = m_log_root_path;
        m_curr_error_name += StringFormat(ERROR_NAME, m_current_error_sn);
        m_zipped_flag = true;
    }
    return 0;
}

s32 LogManager::LogCompress(LogLevel log_level, u32 sn) {
    std::string compress_command = "cd ";
    compress_command += m_log_root_path;
    compress_command += ";gzip -f ";
    if (log_level == LOG_LEVEL_NORMAL) {
        compress_command += NORMAL_NAME;
    }
    else {
        compress_command += ERROR_NAME;
    }
    compress_command += "; rm ";
    if (log_level == LOG_LEVEL_NORMAL) {
        compress_command += NORMAL_NAME;
    }
    else {
        compress_command += ERROR_NAME;
    }
    compress_command = StringFormat(compress_command.c_str(), sn, sn);
    m_zipped_flag = true;

    LogD_C(TAG, "压缩 command is (%s)\n", compress_command.c_str());
    if (system(compress_command.c_str()) != 0) {
        //LogN_C(TAG, "压缩 command(%s) exec error.\n", compress_command.c_str());
        return -1;
    }
    return 0;
}

s32 LogManager::WriteCurrentLogSn(LogLevel log_level, u32 log_sn) {
    std::string path = m_log_root_path;
    path += (log_level == LOG_LEVEL_NORMAL) ? NORMAL_SN : ERR_SN;
    FileBase file(path.c_str(), true);
    file.Seek(0);
    std::string figure_str = Convert::Figure2String(log_sn);
    LogD_C(TAG, "WriteCurrentLogSn(%s) in file(%s)\n", figure_str.c_str(), path.c_str());
    return file.Write(figure_str.c_str(), figure_str.size());
}

s32 LogManager::LogClean() {
    //没有压缩，也就没有必要清理
    if (m_zipped_flag == false) {
        return 0;
    }
    m_zipped_flag = false;
    DirFileBase dir(m_log_root_path.c_str(), true);
    Dirent* file = nullptr;
    u32 figure = 0;
    while ((file = dir.ReadDir(0, ".txt")) != nullptr) {
        //清理normal日志
        if (nullptr != strstr(file->d_name, "normal.txt")) {
            //logn-xxxxxxx-normal.txt.gz  和 logn-xxxxxxx-normal.txt
            figure = atoi(&file->d_name[5]);
            if ((m_current_normal_sn > MAX_NORMAL_ZIP_LOGS_ON_DISK) && \
                (figure <= m_current_normal_sn - MAX_NORMAL_ZIP_LOGS_ON_DISK - 1)) {
                std::string rm_file_name = m_log_root_path;
                rm_file_name += file->d_name;
                FileBase::Remove(rm_file_name.c_str());
                LogD_C("LogClean", "file:%s need to be delete\n", rm_file_name.c_str());
            }
        }
        //清理error日志
        if (nullptr != strstr(file->d_name, "error.txt")) {
            //loge-xxxxxx-all-error.txt.gz 和 loge-xxxxxx-all-error.txt
            figure = atoi(&file->d_name[5]);
            if ((m_current_error_sn > MAX_ERROR_ZIP_LOGS_ON_DISK) && \
                (figure <= m_current_error_sn - MAX_ERROR_ZIP_LOGS_ON_DISK - 1)) {
                std::string rm_file_name = m_log_root_path;
                rm_file_name += file->d_name;
                FileBase::Remove(rm_file_name.c_str());
                LogD_C("LogClean", "file:%s need to be delete\n", file->d_name);
            }
        }
    }
    return 0;
}