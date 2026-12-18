/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_socket.cpp
创建作者:
创建日期:2020/03/01
文件功能:
文件版本:v1.0
****************************************************************/
#include <sys/select.h>
#include <signal.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include "basic/auto_socket.h"
#include "basic/auto_exception.h"
#include "basic/auto_print.h"
#include "basic/auto_sleep.h"
#include "basic/auto_file.h"

#undef TAG
#define TAG "Socket::"


LinuxSocketAbstract::LinuxSocketAbstract() {
}

LinuxSocketAbstract::~LinuxSocketAbstract() {
}

s32 LinuxSocketAbstract::Close() {
    if (m_socket_desc > 0) {
        ::close(m_socket_desc);
        m_socket_desc = -1;
    }
    return 0;
}

s32 LinuxSocketAbstract::GetSocket() {
    return m_socket_desc;
}

s32 LinuxSocketAbstract::Read(CirBuffer<u8>& read_buffer) {
    try {
        if (m_socket_desc <= 0) {
            throw CommonException("socket error");
        }
        m_recv_size = ::recv(m_socket_desc, m_recv_buffer, sizeof(m_recv_buffer), 0);
        if (m_recv_size <= 0) {
            throw CommonException("recv error", true);
        }
        else {
            if (read_buffer.GetSurplusLen() < m_recv_size) {
                LogN_R(TAG, "收到数据过大 缓冲区剩余长度不足[%d] 报文丢弃\n", read_buffer.GetSurplusLen());
            }
            else {
                read_buffer.Write(m_recv_buffer, (u32)m_recv_size);
                LogD(TAG, "收到数据 写入缓冲[%d](%s)\n", m_recv_size, HEX2ASC(m_recv_buffer, m_recv_size));
            }
        }
        return m_recv_size;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "LinuxSocketAbstract::Read error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 LinuxSocketAbstract::Write(const void* buffer, u32 size) {
    u32 offset = 0;
    u32 send_len = 0;
    s32 remain_len = size;
    try {
        while (1) {
            send_len = (remain_len > 4096) ? 4096 : remain_len;
            s32 ret = ::send(m_socket_desc, (u8*)buffer + offset, send_len, 0);
            if (ret < 0) {
                throw CommonException("send error", true);
            }
            LogD(TAG, "socket分次发送一次[%d]字节\n", send_len);
            remain_len -= send_len;
            offset += send_len;
            if (remain_len <= 0) {
                break;
            }
        }
        return size;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "SocketAbstract::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

/*********************************************************/

TcpLinuxSocket::TcpLinuxSocket() {

}

TcpLinuxSocket::TcpLinuxSocket(s32 socket_desc) {
    m_socket_desc = socket_desc;
}

TcpLinuxSocket::~TcpLinuxSocket() {
    if (m_socket_desc > 0) {
        Close();
    }
}

s32 TcpLinuxSocket::CreateSocket() {
    try {
        if (m_socket_desc > 0) {
            LogN(TAG, "客户机socket[%d]已经存在 销毁后重新创建\n", m_socket_desc);
            Close();
        }
        m_socket_desc = socket(AF_INET, SOCK_STREAM, 0);
        if (m_socket_desc == -1) {
            throw CommonException("socket error", true);
        }
        LogN(TAG, "客户机socket[%d]创建成功\n", m_socket_desc);
        //设置信号，以防止服务器主动断开连接后，send函数直接报错退出，而非返回错误代码
        signal(SIGPIPE, SIG_IGN);
        //设置非阻塞,主要是将connect设置为非阻塞模式
        s32 flag = fcntl(m_socket_desc, F_GETFL, 0);
        if (fcntl(m_socket_desc, F_SETFL, flag | O_NONBLOCK) == -1) {
            throw CommonException("socket fcntl error", true);
        }
        //设置阻塞时间
#if 0
        struct timeval timeo;
        socklen_t len = sizeof(timeo);
        timeo.tv_sec = 10;
        if (setsockopt(m_socket_desc, SOL_SOCKET, SO_SNDTIMEO, &timeo, len) == -1) {
            //strcpy(reason, strerror(errno));
            //perror("setsockopt");
            LogN(TAG, "setsockopt err\n");
            return 0;
        }
#endif
        return 0;
    }
    catch (CommonException& obj) {
        LogN_R(TAG, "TcpLinuxSocket::CreateSocket %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 TcpLinuxSocket::Connect(const std::string& peer_ip, u16 peer_port) {
    SocketAddrIn ser_addr;
    memset(&ser_addr, 0, sizeof(struct sockaddr_in));
    ser_addr.sin_addr.s_addr = inet_addr(peer_ip.c_str());
    ser_addr.sin_port = htons(peer_port);
    ser_addr.sin_family = AF_INET;
    //LogD(TAG, "准备进行connect socket[%d] ip[%s] port[%d]\n", m_socket_desc, peer_ip, peer_port);
    //非阻塞模式，不可以判断异常
    s32 ret = connect(m_socket_desc, (sockaddr*)&ser_addr, sizeof(struct sockaddr_in));
    if (ret == 0) {
        LogN_R(TAG, "connect successfully\n");
    }
    else {
        if (errno == EINTR) {
            LogD(TAG, "connect signal interrupt\n");
        }
        else if (errno == EINPROGRESS) {
            //LogD(TAG, "connecting ...\n");
        }
        else if (errno == EISCONN) {
            LogN_R(TAG, "connect successfully\n");
        }
        else {
            //LogD(TAG, "connect other error[%d](%s)\n", errno, strerror(errno));
        }
    }
    return 1;
}

s32 TcpLinuxSocket::CreateServerSocket(u16 listen_port) {
    try {
        if (m_socket_desc > 0) {
            LogN(TAG, "服务器socket[%d]已经存在 释放后重新创建\n", m_socket_desc);
            Close();
        }
        m_socket_desc = socket(AF_INET, SOCK_STREAM, 0);
        if (m_socket_desc < 0) {
            throw CommonException("socket error", true);
        }
        LogD(TAG, "服务器socket[%d]创建成功\n", m_socket_desc);
        s32 yes = 1;
        //socket断开后，想继续重用该socket,SO_REUSEADDR 允许重用本地地址和端口
        if (setsockopt(m_socket_desc, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
            throw CommonException("setsockopt error", true);
        }
        SocketAddrIn server_addr;
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(listen_port);
        server_addr.sin_addr.s_addr = INADDR_ANY;
        memset(server_addr.sin_zero, 0x00, sizeof(server_addr.sin_zero));

        if (bind(m_socket_desc, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
            throw CommonException("bind error", true);
        }
        //最大侦听数量 可能不起效果
        if (listen(m_socket_desc, 5) == -1) {
            throw CommonException("listen error", true);
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "TcpLinuxSocket::CreateServerSocket error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

TcpLinuxSocket* TcpLinuxSocket::Accept() {
    try {
        SocketAddrIn client_addr;
        socklen_t sin_size = sizeof(client_addr);
        s32 new_fd = accept(m_socket_desc, (struct sockaddr*)&client_addr, &sin_size);
        if (new_fd <= 0) {
            throw CommonException("accept error", true);
        }
        else {
            TcpLinuxSocket* new_sock_link = new TcpLinuxSocket(new_fd);
            LogN_R(TAG, "有一个客户机链接socket[%d] ip[%s] port[%d]\n", new_fd,
                   inet_ntoa(client_addr.sin_addr), client_addr.sin_port);
            return new_sock_link;
        }
    }
    catch (CommonException& obj) {
        LogN_R(TAG, "error %s\n", obj.GetErrorMessage());
        return nullptr;
    }
}

/*********************************************************/

UdpLinuxSocket::UdpLinuxSocket() {

}

UdpLinuxSocket::~UdpLinuxSocket() {

}

s32 UdpLinuxSocket::CreateSocket() {
    try {
        if (m_socket_desc > 0) {
            LogN(TAG, "udp socket[%d]已经存在 销毁后重新创建\n", m_socket_desc);
            Close();
        }
        m_socket_desc = socket(AF_INET, SOCK_DGRAM, 0);
        if (m_socket_desc < 0) {
            m_socket_desc = -1;
            throw CommonException("socket error", true);
        }
        LogN(TAG, "udp socket[%d]创建成功\n", m_socket_desc);
        return 0;
    }
    catch (CommonException& obj) {
        LogN_R(TAG, "UdpLinuxSocket::CreateSocket %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 UdpLinuxSocket::Read(CirBuffer<u8>& read_buffer) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        s32 ret = recvfrom(m_socket_desc, m_recv_buffer, sizeof(m_recv_buffer), 0, nullptr, nullptr);
        if (ret < 0) {
            throw CommonException("recvfrom error", true);
        }
        else {
            if (read_buffer.GetSurplusLen() < m_recv_size) {
                LogN_R(TAG, "收到数据过大 缓冲区剩余长度不足[%d] 报文丢弃\n", read_buffer.GetSurplusLen());
            }
            else {
                read_buffer.Write(m_recv_buffer, (u32)m_recv_size);
                LogD(TAG, "收到数据 写入缓冲[%d](%s)\n", m_recv_size, HEX2ASC(m_recv_buffer, m_recv_size));
            }
        }
        return m_recv_size;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Read error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 UdpLinuxSocket::Write(const void* buffer, u32 size, const std::string& dest_host, u16 port) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        SocketAddrIn dest_addr;
        memset(&dest_addr, 0, sizeof(struct sockaddr_in));
        dest_addr.sin_family = AF_INET;
        dest_addr.sin_port = htons(port);
        if (inet_aton(dest_host.c_str(), &dest_addr.sin_addr) == 0) {
            throw CommonException("Invalid address.");
        }
        s32 ret = sendto(m_socket_desc, buffer, size, 0, (struct sockaddr*)&dest_addr, sizeof(struct sockaddr_in));
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpLinuxSocket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

/*********************************************************/

Socket::Socket(SocketType type, s32 domain, u16 max_connection)
    : m_socket_desc(-1), m_type(type), m_domain(domain), m_max_connect_num(max_connection) {

}

Socket::~Socket() {

}

s32 Socket::Create() {
    try {
        if (m_socket_desc < 0) {
            m_socket_desc = socket(m_domain, m_type, 0/*自动选择type类型对应的默认协议*/);
            if (m_socket_desc < 0) {
                m_socket_desc = -1;
                throw CommonException("socket error", true);
            }
        }
        else {
            throw CommonException("Socket is already created");
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Create error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 Socket::Bind(u16 port) {
    return (Bind(port, "0.0.0.0"));
}

s32 Socket::Bind(u16 port, const s8* ip_addr) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        s32 reuse = 1;
        if ((setsockopt(m_socket_desc, SOL_SOCKET, SO_REUSEADDR, (setsockopt_4_t)&reuse, sizeof(reuse))) < 0) {
            throw CommonException("setsockopt error", true);
        }
        if (m_domain == IP_V4) {
            m_port = port;
            SocketAddrIn  addr_ipv4;
            memset(&addr_ipv4, 0x00, sizeof(addr_ipv4));
            addr_ipv4.sin_family = IP_V4;
            addr_ipv4.sin_port = htons(port);
            addr_ipv4.sin_addr.s_addr = inet_addr(ip_addr);
            if ((::bind(m_socket_desc, (struct sockaddr*)&addr_ipv4, sizeof(struct sockaddr))) < 0) {
                throw CommonException("bind error", true);
            }
        }
        else {
            throw CommonException("m_domain is not support now");
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Bind error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 Socket::Bind(u16 port, std::string& ip_addr) {
    return (Bind(port, ip_addr.c_str()));
}

s32 Socket::Listen() {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        if (listen(m_socket_desc, m_max_connect_num) < 0) {
            throw CommonException("listen error", true);
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Listen error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 Socket::Connect(const s8* ip_addr, u16 port) {
    try {
        s32 ret = 0;
        if (m_socket_desc < 0) {
            throw CommonException("Socket::Connect Socket is not created");
        }
        if (m_domain == IP_V4) {
            SocketAddrIn  addr_ipv4;
            memset(&addr_ipv4, 0, sizeof(struct sockaddr_in));
            addr_ipv4.sin_family = m_domain;
            addr_ipv4.sin_port = htons(port);
            addr_ipv4.sin_addr.s_addr = inet_addr(ip_addr);
            memset(&addr_ipv4.sin_zero, 0, sizeof(addr_ipv4.sin_zero));
            if ((ret = connect(m_socket_desc, (struct sockaddr*)&addr_ipv4, sizeof(struct sockaddr))) != 0) {
                throw CommonException("Socket::Connect error", true);
            }
        }
        else {
            throw CommonException("Domain unset");
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Connect error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 Socket::Connect(std::string& ip_addr, u16 port) {
    return (Connect(ip_addr.c_str(), port));
}

s32 Socket::SelectBlock(u32 timeout) {
    FD_ZERO(&m_rfd);
    FD_SET(m_socket_desc, &m_rfd);
    timeval tv = { 0 };
    tv.tv_sec = timeout / 1000;
    tv.tv_usec = timeout % 1000 * 1000;
    s32 ret = -1;
    while (true) {
        if ((ret = select(m_socket_desc + 1, &m_rfd, nullptr, nullptr, timeout == 0 ? nullptr : &tv)) < 0) {
            if (errno == EINTR) {//系统中断
                SleepMSec(100);
                continue;
            }
            else {
                throw CommonException("Socket::Block select other error", true);
            }
        }
        if (ret == 0) {//超时无数据
            return 0;
        }
        else {
            return 1;//有数据可读或断链
        }
    }
}

bool Socket::Close() {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("Socket::Close socket is not created nor connected");
        }
        if (close(m_socket_desc) == -1) {
            throw CommonException("close error", true);
        }
        m_socket_desc = -1;
        return true;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Close error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

/*******************************************************************/

LocalSocket::LocalSocket(SocketType type)
    : Socket(type, IP_LOCAL) {

}

LocalSocket& LocalSocket::CreateLocalSocketObject(const s8* path) {
    LocalSocket* udp_sock = new LocalSocket();
    udp_sock->Create();
    udp_sock->Bind(path);
    LogD(TAG, "创建本地socket(%s)对象成功\n", path);
    return *udp_sock;
}

s32 LocalSocket::Bind(const s8* path) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        m_path = path;
        unlink(path);
        SocketAddrUn addr_ip_local;
        bzero(&addr_ip_local, sizeof(addr_ip_local));
        addr_ip_local.sun_family = m_domain;
        strcpy(addr_ip_local.sun_path, path);
        socklen_t len = sizeof(addr_ip_local.sun_family) + strlen(addr_ip_local.sun_path);
        s32 ret = ::bind(m_socket_desc, (struct sockaddr*)&addr_ip_local, len);
        if (ret < 0) {
            throw CommonException("bind error", true);
        }
        return 0;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Bind error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 LocalSocket::Bind(std::string& path) {
    return Bind(path.c_str());;
}

s32 LocalSocket::Read(void* buffer, s32 size, u32 timeout) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        s32 ret = -1;
        ret = SelectBlock(timeout);
        if (ret == 0) { //超时无数据
            return 0;
        }
        if (!FD_ISSET(m_socket_desc, &m_rfd)) {
            throw CommonException("Socket::Block FD_ISSET error", true);
        }
        bzero(&m_client_addr, sizeof(m_client_addr));
        m_client_addr_len = sizeof(SocketAddrUn);
        ret = recvfrom(m_socket_desc, (s8*)buffer, size, 0, (struct sockaddr*)&m_client_addr,
                       (recvfrom_6_t)&m_client_addr_len);
        if (ret < 0) {
            throw CommonException("recvfrom error", true);
        }
        LogN_R(TAG, "addr[%s] client_addr len[%d]\n", m_client_addr.sun_path, m_client_addr_len);
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogD_R(TAG, "LocalSocket::Read error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 LocalSocket::Write(const void* buffer, s32 size, const s8* path) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        SocketAddrUn addr_ip_local;
        memset(&addr_ip_local, 0x00, sizeof(addr_ip_local));
        addr_ip_local.sun_family = m_domain;
        //strcpy(addr_ip_local.sun_path, path);
        sprintf(addr_ip_local.sun_path, path);
        //socklen_t len = strlen(addr_ip_local.sun_path) + sizeof(addr_ip_local.sun_family);
        socklen_t len = sizeof(addr_ip_local);
        s32 ret = sendto(m_socket_desc, (sendto_2_t)buffer, size, 0, (struct sockaddr*)&addr_ip_local, len);
        LogN_R(TAG, "sendto: %d size:%d\n", ret,size);
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Write error path is (%s) %s\n", path, obj.GetErrorMessage());
        return -1;
    }
}

s32 LocalSocket::Write(const void* buffer, s32 size) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        //m_client_addr_len = sizeof(struct sockaddr_un);
        //m_client_addr_len = sizeof(struct sockaddr_un);
        //m_client_addr_len = sizeof(SocketAddrIn);
        //LogD(TAG, "family[%d] client_addr len[%d], ip[%s], port[%d]\n", m_client_addr.sin_family, m_client_addr_len,
        //     inet_ntoa(m_client_addr.sin_addr), m_client_addr.sin_port);
        s32 ret = sendto(m_socket_desc, (sendto_2_t)buffer, size, 0, (struct sockaddr*)&m_client_addr, m_client_addr_len);
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 LocalSocket::Write(const void* buffer, s32 size, ClientInfo& client_info) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        //m_client_addr_len = sizeof(struct sockaddr_un);
        //m_client_addr_len = sizeof(struct sockaddr_un);
        //m_client_addr_len = sizeof(SocketAddrIn);
        LogN_R(TAG, "addr[%s] client_addr len[%d]\n", m_client_addr.sun_path, m_client_addr_len);
        s32 ret = sendto(m_socket_desc, (sendto_2_t)buffer, size, 0, (struct sockaddr*) &client_info.m_client_addr,
                         client_info.m_client_addr_len);
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 LocalSocket::GetClientInfo(ClientInfo& client_info) {
    memcpy(&client_info.m_client_addr, &m_client_addr, sizeof(client_info.m_client_addr));
    client_info.m_client_addr_len = m_client_addr_len;
    return 0;
}

/*******************************************************************/

UdpSocket::UdpSocket(s32 domain)
    : Socket(Socket::UDP, domain) {
}

UdpSocket::~UdpSocket() {
    Socket::Close();
}

s32 UdpSocket::Read(void* buffer, s32 size, u32 timeout) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        s32 ret = SelectBlock(timeout);
        if (ret == 0) { //超时无数据
            return 0;
        }
        if (!FD_ISSET(m_socket_desc, &m_rfd)) {
            throw CommonException("Socket::Block FD_ISSET error", true);
        }
        socklen_t len = 0;
        ret = recvfrom(m_socket_desc, (char*)buffer, size, 0, (struct sockaddr*)&m_client_addr, (recvfrom_6_t)&len);
        if (ret < 0) {
            throw CommonException("recvfrom error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Read error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 UdpSocket::Write(const void* buffer, s32 size, const s8* dest_host, u16 port) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        SocketAddrIn dest_addr;
        memset(&dest_addr, 0, sizeof(struct sockaddr_in));
        dest_addr.sin_family = AF_INET;
        dest_addr.sin_port = htons(port);
        if (dest_host != nullptr) {
#ifdef _MSC_VER
            dest_addr.sin_addr.s_addr = inet_addr(dest_host);
#else
            if (inet_aton(dest_host, &dest_addr.sin_addr) == 0) {
                throw CommonException("Invalid address.");
            }
#endif
        }
        s32 ret = sendto(m_socket_desc, (sendto_2_t)buffer, size, 0, (struct sockaddr*)&dest_addr, sizeof(struct sockaddr_in));
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 UdpSocket::Read(void* buffer, s32 size, const s8* path, u32 timeout) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        s32 ret = SelectBlock(timeout);
        if (ret == 0) { //超时无数据
            return 0;
        }
        if (!FD_ISSET(m_socket_desc, &m_rfd)) {
            throw CommonException("FD_ISSET error", true);
        }
        // SocketAddrUn addr_ip_local;
        // addr_ip_local.sun_family = m_domain;
        // strcpy(addr_ip_local.sun_path, path);
        //u32 len = strlen(addr_ip_local.sun_path) + sizeof(addr_ip_local.sun_family);
        socklen_t len = sizeof(struct sockaddr_un);
        if (path) {
            ret = recvfrom(m_socket_desc, (char*)buffer, size, 0, (struct sockaddr*)&m_client_addr, (recvfrom_6_t)&len);
        }
        else {
            ret = recvfrom(m_socket_desc, (char*)buffer, size, 0, NULL, NULL);
        }

        if (ret < 0) {
            throw CommonException("recvfrom error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Read error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 UdpSocket::Write(const void* buffer, s32 size, const s8* path) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        // SocketAddrUn addr_ip_local;
        // addr_ip_local.sun_family = m_domain;
        // strcpy(addr_ip_local.sun_path, path);
        //u32 len = strlen(addr_ip_local.sun_path) + sizeof(addr_ip_local.sun_family);
        socklen_t len = sizeof(struct sockaddr_un);
        s32 ret = sendto(m_socket_desc, (sendto_2_t)buffer, size, 0, (struct sockaddr*)&m_client_addr, len);
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 UdpSocket::Write(const void* buffer, s32 size, const SocketAddrIn& sockaddr) {
    try {
        if (m_socket_desc < 0) {

            throw CommonException("socket is not created");
        }
        // SocketAddrUn addr_ip_local;
        // addr_ip_local.sun_family = m_domain;
        // strcpy(addr_ip_local.sun_path, path);
        //u32 len = strlen(addr_ip_local.sun_path) + sizeof(addr_ip_local.sun_family);
        socklen_t len = sizeof(struct sockaddr_un);
        s32 ret = sendto(m_socket_desc, (sendto_2_t)buffer, size, 0, (struct sockaddr*)&sockaddr, len);
        if (ret < 0) {
            throw CommonException("sendto error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "UdpSocket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

/*******************************************************************************************/
/*
TcpSocket::TcpSocket(s32 domain)
    : Socket(Socket::TCP, domain) {

}

TcpSocket::TcpSocket(s32 socket_desc, u32 ip_addr, u16 port, s32 domain)
    : Socket(Socket::TCP, domain) {
    m_socket_desc = socket_desc;
    m_port = port;
    m_ip_addr = ip_addr;
}

TcpSocket::~TcpSocket() {
    Socket::Close();
}

TcpSocket* TcpSocket::Accept() {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        SocketAddrIn remote;
        socklen_t struct_size;
        s32 remote_socket;
        struct_size = sizeof(SocketAddrIn);
        remote_socket = accept(m_socket_desc, (struct sockaddr*)&remote, &struct_size);
        if (remote_socket < 0) {
            throw CommonException("accept error", true);
        }
        u32 ip_addr;
        memcpy(&ip_addr, &remote.sin_addr.s_addr, 4);
        u16 port = htons(remote.sin_port);
        TcpSocket* new_client = new TcpSocket(remote_socket, ip_addr, port);
        LogD(TAG, "有一个TCP客户机链接，ip[%s],port[%d]\n", inet_ntoa(remote.sin_addr), port);
        return new_client;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "TcpSocket::Accept error %s\n", obj.GetErrorMessage());
        return nullptr;
    }
}

s32 TcpSocket::Read(void* buffer, s32 size, u32 timeout) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("socket is not created");
        }
        s32 ret = SelectBlock(timeout);
        if (ret == 0) { //超时无数据
            return 0;
        }
        if (!FD_ISSET(m_socket_desc, &m_rfd)) {
            throw CommonException("FD_ISSET error", true);
        }
        ret = recv(m_socket_desc, (void*)buffer, size, 0);
        if (ret == 0) { //关闭链接
            return -100;
        }
        if (ret < 0) {
            LogN_R(TAG, "ret[%d]\n", ret);
            throw CommonException("recv error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "TcpSocket::Read error %s\n", obj.GetErrorMessage());
        return -1;
    }
}

s32 TcpSocket::Write(const void* buffer, s32 size, const s8* dest_host, u16 port) {
    try {
        if (m_socket_desc < 0) {
            throw CommonException("Socket is not created");
        }
        s32 ret = send(m_socket_desc, buffer, size, 0);
        if (ret < 0) {
            throw CommonException("send error", true);
        }
        return ret;
    }
    catch (ExceptionAbstract& obj) {
        LogN_R(TAG, "Socket::Write error %s\n", obj.GetErrorMessage());
        return -1;
    }

}
*/


