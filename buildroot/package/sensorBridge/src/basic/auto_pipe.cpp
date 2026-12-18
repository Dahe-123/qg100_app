/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_pipe.cpp
创建作者:
创建日期:2020/11/9
文件功能:
文件版本:v1.0
****************************************************************/
#include <string.h>
#include <unistd.h>
#include "sys/time.h"
#include "basic/auto_pipe.h"
#include "basic/auto_exception.h"
#include "basic/auto_print.h"

#undef TAG
#define TAG "Pipe::"


AnonymousPipe::AnonymousPipe() {

}

AnonymousPipe::~AnonymousPipe() {
    close(m_fd[FD_READ]);
    close(m_fd[FD_WRITE]);
//    LogN_R(TAG, "destroy pipe\n");
}

s32 AnonymousPipe::Create() {
    try {
        if (pipe(m_fd) == -1) {
            throw CommonException("create pipe fail", true);
        }
        return 0;
    }catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 AnonymousPipe::Read(void* buffer, u32 size, u32 time_out) {
    try {
        fd_set read_fd;
        FD_ZERO(&read_fd);
        FD_SET(m_fd[FD_READ], &read_fd);
        struct timeval tv;
        tv.tv_sec = time_out / 1000;
        tv.tv_usec = time_out % 1000 * 1000;
        while (true) {
            s32 ret = select(m_fd[FD_READ] + 1, &read_fd, nullptr, nullptr, &tv);
            if (ret < 0) {
                if (errno == EINTR) {//系统中断
                    LogD_Y(TAG, "AnonymousPipe::Read select EINTR\n");
                    continue;
                }
                else {
                    throw CommonException("AnonymousPipe::Read select error", true);
                }
            }
            else if (ret == 0) {
                //超时
                return 0;
            }
            else {
                ret = read(m_fd[FD_READ], buffer, size);
                return ret;
            }
        }
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "error %s\n", obj.GetErrorMessage());
        return false;
    }
}

s32 AnonymousPipe::Write(void* buffer, u32 size) {
    try {
        s32 ret = write(m_fd[FD_WRITE], buffer, size);
        if (ret < 0) {
            throw CommonException("AnonymousPipe::Write", true);
        }
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "error %s\n", obj.GetErrorMessage());
        return -1;
    }
    return 0;
}
