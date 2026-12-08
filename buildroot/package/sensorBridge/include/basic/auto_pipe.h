/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_pipe.h
创建作者:
创建日期:2020/11/9
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_PIPE_H_
#define _AUTO_PIPE_H_
#include "system_define.h"

enum {
    FD_READ = 0,
    FD_WRITE,
    FD_NUM
};

//无名管道
class AnonymousPipe {
public:
    AnonymousPipe();
    ~AnonymousPipe();

    s32 Create();
    s32 Read(void* buffer, u32 size, u32 time_out/*毫秒*/);
    s32 Write(void* buffer, u32 size);
private:
    s32 m_fd[FD_NUM];
};

//有名管道
class NamedPipe {


};


#endif //_AUTO_PIPE_H_