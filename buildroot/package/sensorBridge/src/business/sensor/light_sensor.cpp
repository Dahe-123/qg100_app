

#include "business/sensor/light_sensor.h"
#include <cstring>
#include <cstdio>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/time.h>
#include <cerrno>

#include "basic/auto_convert.h"
#include "basic/auto_print.h"

#define TAG "com:"

LightSensor::LightSensor(const std::string& device, int baudrate, 
                         uint8_t addr, std::string parity, int range_max)
    : m_device(device)
    , m_baudrate(baudrate)
    , m_addr(addr)
    , m_parity(parity)
    , m_range_max(range_max)
    , m_fd(-1)
    , m_is_open(false) {
}

LightSensor::~LightSensor() {
    Close();
}

int LightSensor::Open() {
    // 打开串口
    m_fd = open(m_device.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (m_fd < 0) {
        fprintf(stderr, "Failed to open serial port %s: %s\n", 
                m_device.c_str(), strerror(errno));
        return -1;
    }

    // 配置串口
    if (ConfigureSerialPort(m_fd, m_baudrate) < 0) {
        close(m_fd);
        m_fd = -1;
        return -1;
    }

    m_is_open = true;
    printf("Serial port %s opened successfully (baudrate: %d)\n", 
           m_device.c_str(), m_baudrate);
    return 0;
}

void LightSensor::Close() {
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
    m_is_open = false;
}

int LightSensor::ConfigureSerialPort(int fd, int baudrate) {
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fd, &tty) != 0) {
        fprintf(stderr, "Failed to get serial attributes: %s\n", strerror(errno));
        return -1;
    }

    // 设置波特率
    speed_t speed;
    switch (baudrate) {
        case 1200:   speed = B1200;   break;
        case 2400:   speed = B2400;   break;
        case 4800:   speed = B4800;   break;
        case 9600:   speed = B9600;   break;
        case 19200:  speed = B19200;  break;
        case 38400:  speed = B38400;  break;
        case 57600:  speed = B57600;  break;
        case 115200: speed = B115200; break;
        default:
            fprintf(stderr, "Unsupported baudrate: %d\n", baudrate);
            return -1;
    }

    cfsetispeed(&tty, speed);
    cfsetospeed(&tty, speed);

    // 8 数据位，1 停止位（8N1）
    if(m_parity == "N") {
        tty.c_cflag &= ~PARENB;   // 无校验
    } else if(m_parity == "E") {
        tty.c_cflag |= PARENB;    // 使能奇偶校验
        tty.c_cflag &= ~PARODD;   // 偶校验（Even）
    } else if(m_parity == "O") {
        tty.c_cflag |= PARENB;    // 使能奇偶校验
        tty.c_cflag |= PARODD;   // 奇校验（Odd）
    }

    tty.c_cflag &= ~CSTOPB;   // 1 停止位
    tty.c_cflag &= ~CSIZE;    // 清除数据位设置
    tty.c_cflag |= CS8;       // 8 数据位
    tty.c_cflag &= ~CRTSCTS;  // 禁用硬件流控

    // 本地模式
    tty.c_cflag |= CREAD | CLOCAL;

    // 原始模式输入
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_iflag &= ~(INLCR | ICRNL | IGNCR);

    // 原始模式输出
    tty.c_oflag &= ~OPOST;

    // 读取超时设置
    tty.c_cc[VMIN] = 0;      // 非阻塞
    tty.c_cc[VTIME] = 10;    // 1 秒超时（单位：0.1秒）

    // 应用设置
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        fprintf(stderr, "Failed to set serial attributes: %s\n", strerror(errno));
        return -1;
    }

    // 清空缓冲区
    tcflush(fd, TCIOFLUSH);

    return 0;
}

uint16_t LightSensor::CalculateCRC16(const uint8_t* data, uint16_t length) {
    uint16_t crc = 0xFFFF;
    
    for (uint16_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }
    
    return crc;
}

int LightSensor::SendCommand(const std::vector<uint8_t>& cmd, 
                              std::vector<uint8_t>& response, int timeout_ms) {
    if (!m_is_open || m_fd < 0) {
        fprintf(stderr, "Serial port not opened\n");
        return -1;
    }

    // 清空缓冲区
    tcflush(m_fd, TCIOFLUSH);

    // 发送命令
    ssize_t written = write(m_fd, cmd.data(), cmd.size());
    LogN(TAG, "light tx[%d][%s] send_size[%d]\n", cmd.size(), Convert::HexStr2AscStr(cmd.data(), cmd.size()).c_str(), written);
    if (written != (ssize_t)cmd.size()) {
        fprintf(stderr, "Failed to send command: %s\n", strerror(errno));
        return -1;
    }

    // 等待响应
    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(m_fd, &read_fds);

    struct timeval timeout;
    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;

    int ret = select(m_fd + 1, &read_fds, NULL, NULL, &timeout);
    if (ret < 0) {
        fprintf(stderr, "Select error: %s\n", strerror(errno));
        return -1;
    } else if (ret == 0) {
        fprintf(stderr, "Response timeout\n");
        return -1;
    }

    // 读取响应
    uint8_t buffer[256];
    ssize_t nread = read(m_fd, buffer, sizeof(buffer));
    LogN(TAG, "light rx[%d][%s]\n", nread, Convert::HexStr2AscStr(buffer, nread).c_str());
    if (nread <= 0) {
        fprintf(stderr, "Failed to read response: %s\n", strerror(errno));
        return -1;
    }

    response.assign(buffer, buffer + nread);
    return 0;
}

int LightSensor::ReadIlluminance(int& lux) {
    // 根据量程选择不同的读取方式
    if (m_range_max == 65535) {
        // 读取寄存器 0x0006，单位 1Lux
        // 命令: 01 03 00 06 00 01 64 0B
        std::vector<uint8_t> cmd = {
            m_addr,          // 地址
            0x03,            // 功能码：读取保持寄存器
            0x00, 0x06,      // 起始寄存器地址：0x0006
            0x00, 0x01,      // 寄存器数量：1
            0x00, 0x00       // CRC16 占位
        };

        // 计算 CRC16
        uint16_t crc = CalculateCRC16(cmd.data(), cmd.size() - 2);
        cmd[cmd.size() - 2] = crc & 0xFF;        // CRC 低字节
        cmd[cmd.size() - 1] = (crc >> 8) & 0xFF; // CRC 高字节

        // 发送命令
        std::vector<uint8_t> response;
        if (SendCommand(cmd, response) < 0) {
            return -1;
        }

        // 解析响应
        if (response.size() < 5) {
            fprintf(stderr, "Response too short: %zu bytes\n", response.size());
            return -1;
        }

        if (response[0] != m_addr || response[1] != 0x03) {
            fprintf(stderr, "Invalid response header\n");
            return -1;
        }

        if (response[2] != 2) {  // 数据长度应为 2 字节（1 个寄存器）
            fprintf(stderr, "Invalid data length: %d\n", response[2]);
            return -1;
        }

        // 解析光照度值
        uint16_t raw = (response[3] << 8) | response[4];
        lux = raw;  // 单位 1Lux
        
    } else if (m_range_max == 200000) {
        // 读取寄存器 0x0002~0x0003，单位 1Lux
        // 命令: 01 03 00 02 00 02 65 CB
        std::vector<uint8_t> cmd = {
            m_addr,          // 地址
            0x03,            // 功能码：读取保持寄存器
            0x00, 0x02,      // 起始寄存器地址：0x0002
            0x00, 0x02,      // 寄存器数量：2
            0x00, 0x00       // CRC16 占位
        };

        // 计算 CRC16
        uint16_t crc = CalculateCRC16(cmd.data(), cmd.size() - 2);
        cmd[cmd.size() - 2] = crc & 0xFF;
        cmd[cmd.size() - 1] = (crc >> 8) & 0xFF;

        // 发送命令
        std::vector<uint8_t> response;
        if (SendCommand(cmd, response) < 0) {
            return -1;
        }

        // 解析响应
        if (response.size() < 7) {
            fprintf(stderr, "Response too short: %zu bytes\n", response.size());
            return -1;
        }

        if (response[0] != m_addr || response[1] != 0x03) {
            fprintf(stderr, "Invalid response header\n");
            return -1;
        }

        if (response[2] != 4) {  // 数据长度应为 4 字节（2 个寄存器）
            fprintf(stderr, "Invalid data length: %d\n", response[2]);
            return -1;
        }

        // 解析光照度值（4 字节，高字节在前）
        uint32_t raw = ((uint32_t)response[3] << 24) | 
                       ((uint32_t)response[4] << 16) | 
                       ((uint32_t)response[5] << 8) | 
                       (uint32_t)response[6];
        lux = raw;  // 单位 1Lux
    }

    return 0;
}



