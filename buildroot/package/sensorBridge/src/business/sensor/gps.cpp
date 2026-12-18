


/*
 * wireless_dcm 本地查询客户端
 *
 * 连接 wireless_dcm 守护进程提供的 unix domain socket 服务
 * (路径 /tmp/wireless_dcm.sock)，依次查询 cell_info 与 gps_info 并打印应答。
 *
 * 注意：服务端是 AF_UNIX 的流式 socket（虽常被口语称为 "TCP server"，
 * 但实际走本地文件系统套接字，而非 AF_INET TCP），因此客户端使用
 * AF_UNIX 连接。且服务端对每个连接只处理一次请求后关闭，故每条请求
 * 都要重新建立连接。
 */


#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>

#include "basic/auto_print.h"

#include "business/sensor/gps.h"

#undef TAG
#define TAG "gps:"

/* 连接到本地 socket 服务，返回 fd（<0 表示失败） */
static int connect_server(void) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("[client] socket");
        return -1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("[client] connect");
        close(fd);
        return -1;
    }
    return fd;
}

/* 建立一次连接，发送请求，阻塞等待应答并打印；结束后关闭连接 */
int do_query(const char *req, char *resp, int resp_size, int timeout_ms) {
    int fd = connect_server();
    if (fd < 0) {
        return -1;
    }

    // 发送请求
    if (send(fd, req, strlen(req), 0) < 0) {
        perror("[client] send");
        close(fd);
        return -1;
    }

    // 设置 socket 为非阻塞模式
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);

    int total_received = 0;
    int remaining = resp_size - 1;
    
    while (remaining > 0) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(fd, &read_fds);

        struct timeval timeout;
        timeout.tv_sec = timeout_ms / 1000;
        timeout.tv_usec = (timeout_ms % 1000) * 1000;

        int ret = select(fd + 1, &read_fds, NULL, NULL, &timeout);
        if (ret < 0) {
            perror("[client] select");
            close(fd);
            return -1;
        } else if (ret == 0) {
            // 超时，没有更多数据
            if (total_received > 0) {
                printf("[client] recv partial data, timeout\n");
                break;  // 已经有数据，跳出循环
            } else {
                printf("[client] recv timeout (%d ms)\n", timeout_ms);
                close(fd);
                return 0;
            }
        }

        // 有数据可读
        int n = recv(fd, resp + total_received, remaining, 0);
        if (n > 0) {
            total_received += n;
            remaining -= n;
        } else if (n == 0) {
            printf("[client] server closed connection\n");
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;  // 非阻塞模式下，没有数据时重试
            }
            perror("[client] recv");
            close(fd);
            return -1;
        }
    }

    if (total_received > 0) {
        resp[total_received] = '\0';
        fwrite(resp, 1, total_received, stdout);
        fputc('\n', stdout);
    }

    close(fd);
    return total_received;
}


