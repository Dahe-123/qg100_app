



#ifndef _GPS_H
#define _GPS_H


#include <stdio.h>
#include <stdlib.h>

#define SOCK_PATH   "/tmp/wireless_dcm.sock"
#define RECV_BUF    512


/* 拨号状态 */
#define DIAL_STATUS_IDLE     0   /* 未拨号 */
#define DIAL_STATUS_DIALING  1   /* 拨号中 */
#define DIAL_STATUS_ONLINE   2   /* 已上线 (usb0 up) */




/* GPS 定位信息结构体 (由 GPS 读取线程更新，socket 服务线程读取) */
typedef struct {
    int   fixed;        /* 0=未定位, 1=定位成功 */
    char  latDir;       /* 纬度方向标志 'N' / 'S' */
    int   latInt;       /* 纬度整数值(度) */
    float latFloat;     /* 纬度浮点值(分) */
    char  lonDir;       /* 经度方向标志 'E' / 'W' */
    int   lonInt;       /* 经度整数值(度) */
    float lonFloat;     /* 经度浮点值(分) */
} GpsInfo;


int do_query(const char *req, char *resp, int resp_size, int timeout_ms);


#endif