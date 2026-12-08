/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_socket.h
创建作者:
创建日期:2020/03/01
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_SOCKET_H_
#define _AUTO_SOCKET_H_
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "system_define.h"
#include "auto_cirbuffer.h"

#ifdef _MSC_VER
typedef const char* setsockopt_4_t;
typedef const char* sendto_2_t;
typedef int	*		accept_4_t;
typedef int	*		recvfrom_6_t;
#else
typedef void *		setsockopt_4_t;
typedef void *		sendto_2_t;
#define				accept_4_t		socklen_t *
#define				recvfrom_6_t	socklen_t *
#endif // _MSC_VER

typedef struct sockaddr_in  SocketAddrIn;
typedef struct sockaddr_un  SocketAddrUn;

class LinuxSocketAbstract {
public:
    LinuxSocketAbstract();
    virtual ~LinuxSocketAbstract();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:关闭socket
    ********************************************************************/
    s32 Close();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得socket
    ********************************************************************/
    s32 GetSocket();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:读写数据
    ********************************************************************/
    virtual s32 Read(CirBuffer<u8>& read_buffer);
    virtual s32 Write(const void* buffer, u32 size);
protected:
    s32 m_socket_desc;
    u8 m_recv_buffer[1024 * 8];
    s32 m_recv_size;
};

class TcpLinuxSocket final : public LinuxSocketAbstract {
public:
    TcpLinuxSocket();
    TcpLinuxSocket(s32 socket_desc);
    ~TcpLinuxSocket();
    s32 CreateSocket();
    s32 Connect(const std::string& peer_ip, u16 peer_port);
    s32 CreateServerSocket(u16 listen_port);
    TcpLinuxSocket* Accept();
private:

};

class UdpLinuxSocket final : public LinuxSocketAbstract {
public:
    UdpLinuxSocket();
    ~UdpLinuxSocket();
    s32 CreateSocket();
    s32 Read(CirBuffer<u8>& read_buffer);
    s32 Write(const void* buffer, u32 size, const std::string& dest_host, u16 port);
};




#define MAX_CONNECT_NUM     20

class Socket {
public:
    typedef enum _tagSocketDomain {
        IP_LOCAL = AF_UNIX,
        IP_V4 = AF_INET,
    } SocketDomain;

    typedef enum _tagSocketType {
        TCP = SOCK_STREAM,
        UDP = SOCK_DGRAM
    } SocketType;

public:
    Socket(SocketType type, s32 domain = IP_V4, u16 max_connection = MAX_CONNECT_NUM);
    virtual ~Socket();

    s32 Create();

    s32 Bind(u16 port);
    s32 Bind(u16 port, const s8* ip_addr);
    s32 Bind(u16 port, std::string& ip_addr);
    s32 Listen();
    s32 Connect(const s8* ip_addr, u16 port);
    s32 Connect(std::string& ip_addr, u16 port);
    s32 SelectBlock(u32 timeout);
    //virtual s32 Read(void* buffer, s32 size, u32 timeout) = 0;
    //virtual s32 Write(const void* buffer, s32 size, const s8* dest_host, u16 port)  = 0;

    bool Close();

protected:
    s32 m_socket_desc;
    s32 m_domain;       //协议域 常用的协议族有，AF_INET、AF_INET6、AF_LOCAL
    SocketType m_type;  //socket类型 常用的socket类型有，SOCK_STREAM、SOCK_DGRAM
    u16 m_port;         //绑定端口
    u32 m_ip_addr;      //绑定IP
    fd_set m_rfd;
    u16 m_max_connect_num;
};

//目前仅实现了udp格式的域协议
class LocalSocket : public Socket {
public:
    typedef struct _tagClientInfo {
        SocketAddrUn m_client_addr;
        socklen_t m_client_addr_len;
    } ClientInfo;

    LocalSocket(SocketType type = UDP);
    ~LocalSocket() {};
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:创建一个本地socket对象
    ********************************************************************/
    static LocalSocket& CreateLocalSocketObject(const s8* path);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:服务器调用绑定
    ********************************************************************/
    s32 Bind(const s8* path);
    s32 Bind(std::string& path);
    s32 Read(void* buffer, s32 size, u32 timeout);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:用于客户机请求
    ********************************************************************/
    s32 Write(const void* buffer, s32 size, const s8* path);
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:用于服务器回复
    ********************************************************************/
    s32 Write(const void* buffer, s32 size);
    s32 Write(const void* buffer, s32 size, ClientInfo& client_info);

    s32 GetClientInfo(ClientInfo& client_info);
private:
    std::string m_path;
    SocketAddrUn m_client_addr;
    socklen_t m_client_addr_len;
    //u32 m_client_addr_len;
};

class UdpSocket : public Socket {
public:
    UdpSocket(s32 domain = IP_V4);
    ~UdpSocket();
    s32 Read(void* buffer, s32 size, u32 timeout);
    s32 Write(const void* buffer, s32 size, const s8* dest_host, u16 port);
    //IP_LOCAL-AF_UNIX 专用
    s32 Read(void* buffer, s32 size, const s8* path, u32 timeout);
    s32 Write(const void* buffer, s32 size, const s8* path);
    s32 Write(const void *buffer, s32 size, const SocketAddrIn &sockaddr);
    SocketAddrIn &GetClientSockAddr() { return m_client_addr; }
protected:
    SocketAddrIn m_client_addr;
};

/*
class TcpSocket : public Socket {
public:
    TcpSocket(s32 domain = IP_V4);
    TcpSocket(s32 socket_desc, u32 ip_addr, u16 port, s32 domain = IP_V4);
    ~TcpSocket();
    TcpSocket* Accept();
    s32 Read(void* buffer, s32 size, u32 timeout);
    s32 Write(const void* buffer, s32 size, const s8* dest_host, u16 port);
private:

};
*/


/*demo*/
//UDP AF_UNIX示例：
//服务端
/*
s32 main(s32 argc, s8* argv[]) {

    UdpSocket* udp_sock = new UdpSocket(Socket::IP_LOCAL);  //step1
    LogD(TAG, "TEST1 Create socket begin\n");
    udp_sock->Create();                                     //step2
    LogD(TAG, "TEST1 Create socket ok\n");
    udp_sock->Bind(PATH);                                   //step3
    LogD(TAG, "TEST1 Bind ok\n");
    u8 a[256];
    while (1) {
        memset(a, 0, 256);
        s32 ret = udp_sock->Read(a, 256, PATH, 1000);       //step4
        if (ret) {
            LogD(TAG, "read[%d]:%s\n", ret, HEX2ASC(a, ret));
        }
        LogD(TAG, "TEST1 loop\n");
        //SleepMSec(1000);
    }

    LogD(TAG, "test1 run over!!!!!\n");
    return 0;
}
*/
//客户端
/*
s32 main(void* argc) {
    LogD_R(TAG, "TEST Run!!!!!!!!!\n");
    SleepSec(3);
    u8 a[3] = { 0x11, 0x22, 0x33 };

    UdpSocket* udp_sock = new UdpSocket(Socket::IP_LOCAL);  //step1
    LogD_R(TAG, "TEST Create socket begin\n");
    udp_sock->Create();                                     //step2
    LogD_R(TAG, "TEST Create socket ok\n");
    while (1) {
        udp_sock->Write(a, 3, PATH);                        //step3
        //LogD_R(TAG, "TEST Write loop\n");
        SleepMSec(2000);
    }

}
*/

#endif // __AUTO_SOCKET_H__