


#include <cstring>
#include <cstdio>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/select.h>
#include <cerrno>

#include "business/sensor/osa3l_sensor.h"
#include "basic/auto_convert.h"
#include "basic/auto_print.h"

#undef TAG
#define TAG "com:"

OSA3LSensor::OSA3LSensor(const std::string& device, int baudrate, uint8_t addr, std::string parity)
    : m_device(device)
    , m_baudrate(baudrate)
    , m_addr(addr)
    , m_parity(parity)
    , m_fd(-1)
    , m_is_open(false) {
}

OSA3LSensor::~OSA3LSensor() {
    Close();
}

int OSA3LSensor::Open() {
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

void OSA3LSensor::Close() {
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
    m_is_open = false;
}

int OSA3LSensor::ConfigureSerialPort(int fd, int baudrate) {
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fd, &tty) != 0) {
        fprintf(stderr, "Failed to get serial attributes: %s\n", strerror(errno));
        return -1;
    }

    // 设置波特率
    speed_t speed;
    switch (baudrate) {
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

uint16_t OSA3LSensor::CalculateCRC16(const uint8_t* data, uint16_t length) {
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

int OSA3LSensor::SendCommand(const std::vector<uint8_t>& cmd, 
                              std::vector<uint8_t>& response, int timeout_ms) {
    if (!m_is_open || m_fd < 0) {
        fprintf(stderr, "Serial port not opened\n");
        return -1;
    }

    // 清空缓冲区
    tcflush(m_fd, TCIOFLUSH);

    // 发送命令
    ssize_t written = write(m_fd, cmd.data(), cmd.size());
    LogN(TAG, "temper tx[%d][%s] send_size[%d]\n", cmd.size(), Convert::HexStr2AscStr(cmd.data(), cmd.size()).c_str(), written);
    if (written != (ssize_t)cmd.size()) {
        LogN(TAG, "temper failed to send command\n");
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
    LogN(TAG, "temper rx[%d][%s]\n", nread, Convert::HexStr2AscStr(buffer, nread).c_str());
    if (nread <= 0) {
        fprintf(stderr, "Failed to read response: %s\n", strerror(errno));
        return -1;
    }
    response.assign(buffer, buffer + nread);
    return 0;
}

int OSA3LSensor::ReadTempHum(float& temp, float& hum) {
    // 构建 Modbus 命令：读取 2 个寄存器（温度 + 湿度）
    // 地址 0x01, 功能码 0x03, 起始地址 0x0000, 长度 0x0002
    std::vector<uint8_t> cmd = {
        m_addr,          // 地址
        0x03,            // 功能码：读取保持寄存器
        0x00, 0x00,      // 起始寄存器地址：0x0000（温度）
        0x00, 0x02,      // 寄存器数量：2（温度 + 湿度）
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
    // 响应格式：地址(1) + 功能码(1) + 数据长度(1) + 数据(n) + CRC(2)
    if (response.size() < 5) {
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

    // 解析温度（寄存器 0x0000）
    // 温度：1 位小数，负数用补码表示
    int16_t temp_raw = (response[3] << 8) | response[4];
    temp = temp_raw / 10.0f;

    // 解析湿度（寄存器 0x0001）
    uint16_t hum_raw = (response[5] << 8) | response[6];
    hum = hum_raw / 10.0f;

    return 0;
}

int OSA3LSensor::ReadAll(OSASensorData& data) {
    // 构建 Modbus 命令：读取 3 个寄存器（温度 + 湿度 + 露点温度）
    std::vector<uint8_t> cmd = {
        m_addr,          // 地址
        0x03,            // 功能码：读取保持寄存器
        0x00, 0x00,      // 起始寄存器地址：0x0000
        0x00, 0x03,      // 寄存器数量：3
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
    if (response.size() < 9) {
        fprintf(stderr, "Response too short: %zu bytes\n", response.size());
        return -1;
    }

    if (response[0] != m_addr || response[1] != 0x03) {
        fprintf(stderr, "Invalid response header\n");
        return -1;
    }

    if (response[2] != 6) {  // 数据长度应为 6 字节（3 个寄存器）
        fprintf(stderr, "Invalid data length: %d\n", response[2]);
        return -1;
    }

    // 解析温度（寄存器 0x0000）
    int16_t temp_raw = (response[3] << 8) | response[4];
    data.temperature = temp_raw / 10.0f;

    // 解析湿度（寄存器 0x0001）
    uint16_t hum_raw = (response[5] << 8) | response[6];
    data.humidity = hum_raw / 10.0f;

    // 解析露点温度（寄存器 0x0002）
    int16_t dew_raw = (response[7] << 8) | response[8];
    data.dew_point = dew_raw / 10.0f;

    return 0;
}

float OSA3LSensor::ReadTemperature() {
    float temp, hum;
    if (ReadTempHum(temp, hum) < 0) {
        return -999.0f;
    }
    return temp;
}

float OSA3LSensor::ReadHumidity() {
    float temp, hum;
    if (ReadTempHum(temp, hum) < 0) {
        return -999.0f;
    }
    return hum;
}

float OSA3LSensor::ReadDewPoint() {
    OSASensorData data;
    if (ReadAll(data) < 0) {
        return -999.0f;
    }
    return data.dew_point;
}