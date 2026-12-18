


#include "business/sensor/remote_controller.h"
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

#undef TAG
#define TAG "com:"

RemoteController::RemoteController(const std::string& device, int baudrate, uint8_t addr, std::string parity)
    : m_device(device)
    , m_baudrate(baudrate)
    , m_addr(addr)
    , m_parity(parity)
    , m_fd(-1)
    , m_is_open(false) {
}

RemoteController::~RemoteController() {
    Close();
}

int RemoteController::Open() {
    m_fd = open(m_device.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (m_fd < 0) {
        fprintf(stderr, "Failed to open serial port %s: %s\n", 
                m_device.c_str(), strerror(errno));
        return -1;
    }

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

void RemoteController::Close() {
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
    m_is_open = false;
}

int RemoteController::ConfigureSerialPort(int fd, int baudrate) {
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fd, &tty) != 0) {
        fprintf(stderr, "Failed to get serial attributes: %s\n", strerror(errno));
        return -1;
    }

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


    tty.c_cflag |= CREAD | CLOCAL;

    // 原始模式
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_iflag &= ~(INLCR | ICRNL | IGNCR);
    tty.c_oflag &= ~OPOST;

    // 非阻塞读取
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 10;  // 1秒超时

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        fprintf(stderr, "Failed to set serial attributes: %s\n", strerror(errno));
        return -1;
    }

    tcflush(fd, TCIOFLUSH);
    return 0;
}

uint16_t RemoteController::CalculateCRC16(const uint8_t* data, uint16_t length) {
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

int RemoteController::SendCommandNonBlock(const std::vector<uint8_t>& cmd, 
                                           std::vector<uint8_t>& response, 
                                           int timeout_ms) {
    if (!m_is_open || m_fd < 0) {
        fprintf(stderr, "Serial port not opened\n");
        return -1;
    }

    // 清空缓冲区
    tcflush(m_fd, TCIOFLUSH);

    // 发送命令
    ssize_t written = write(m_fd, cmd.data(), cmd.size());
    LogN(TAG, "battery tx[%d][%s] send_size[%d]\n", cmd.size(), Convert::HexStr2AscStr(cmd.data(), cmd.size()).c_str(), written);
    if (written != (ssize_t)cmd.size()) {
        fprintf(stderr, "Failed to send command: %s\n", strerror(errno));
        return -1;
    }

    // 使用select实现非阻塞等待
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
        fprintf(stderr, "Response timeout (%d ms)\n", timeout_ms);
        return -1;  // 超时返回-1，不会阻塞
    }

    // 有数据可读
    uint8_t buffer[256];
    ssize_t nread = read(m_fd, buffer, sizeof(buffer));
    LogN(TAG, "battery rx[%d][%s]\n", nread, Convert::HexStr2AscStr(buffer, nread).c_str());
    if (nread <= 0) {
        fprintf(stderr, "Failed to read response: %s\n", strerror(errno));
        return -1;
    }

    response.assign(buffer, buffer + nread);
    return 0;
}

int RemoteController::ParseReadOnlyRegisters(const std::vector<uint8_t>& response, 
                                              int start_reg, int count,
                                              std::vector<uint16_t>& values) {
    // 检查响应最小长度
    if (response.size() < 5) {
        fprintf(stderr, "Response too short: %zu bytes\n", response.size());
        return -1;
    }

    // 检查地址和功能码
    if (response[0] != m_addr) {
        fprintf(stderr, "Invalid address: 0x%02X\n", response[0]);
        return -1;
    }

    // 检查是否是错误响应
    if ((response[1] & 0x80) != 0) {
        uint8_t error_code = response[2];
        fprintf(stderr, "Error response, code: 0x%02X\n", error_code);
        return -1;
    }

    if (response[1] != 0x03) {
        fprintf(stderr, "Invalid function code: 0x%02X\n", response[1]);
        return -1;
    }

    uint8_t data_len = response[2];
    if (data_len != count * 2) {
        fprintf(stderr, "Data length mismatch: expected %d, got %d\n", count * 2, data_len);
        return -1;
    }

    // 解析寄存器值
    values.clear();
    for (int i = 0; i < count; i++) {
        uint16_t value = (response[3 + i * 2] << 8) | response[4 + i * 2];
        values.push_back(value);
    }

    return 0;
}

int RemoteController::ReadBatteryPercent(int& percent) {
    // 读只读寄存器20（剩余电量百分比）
    // 注意：文档说寄存器地址从0开始，所以地址20的寻址地址是19（0x13）
    // 命令: 02 03 00 13 00 01 74 37
    uint8_t reg_addr = 19;  // 寄存器20 -> 寻址地址19
    
    std::vector<uint8_t> cmd = {
        m_addr,          // 地址
        0x03,            // 功能码：读只读寄存器
        0x00, (uint8_t)reg_addr,  // 开始寄存器地址
        0x00, 0x01,      // 寄存器数量：1
        0x00, 0x00       // CRC16占位
    };

    // 计算CRC16
    uint16_t crc = CalculateCRC16(cmd.data(), cmd.size() - 2);
    cmd[cmd.size() - 2] = crc & 0xFF;
    cmd[cmd.size() - 1] = (crc >> 8) & 0xFF;

    // 发送命令（非阻塞）
    std::vector<uint8_t> response;
    if (SendCommandNonBlock(cmd, response) < 0) {
        return -1;
    }

    // 解析响应
    std::vector<uint16_t> values;
    if (ParseReadOnlyRegisters(response, reg_addr, 1, values) < 0) {
        return -1;
    }

    percent = values[0];
    return 0;
}

int RemoteController::ReadAllData(RemoteControllerData& data) {
    // 读只读寄存器1~30（共30个寄存器）
    // 命令: 02 03 00 00 00 1E 44 21 (示例中是读32个，我们读30个)
    std::vector<uint8_t> cmd = {
        m_addr,
        0x03,
        0x00, 0x00,      // 开始寄存器地址：0（寄存器1）
        0x00, 0x1E,      // 寄存器数量：30（寄存器1~30）
        0x00, 0x00
    };

    // 计算CRC16
    uint16_t crc = CalculateCRC16(cmd.data(), cmd.size() - 2);
    cmd[cmd.size() - 2] = crc & 0xFF;
    cmd[cmd.size() - 1] = (crc >> 8) & 0xFF;

    // 发送命令（非阻塞，超时2秒）
    std::vector<uint8_t> response;
    if (SendCommandNonBlock(cmd, response, 2000) < 0) {
        return -1;
    }

    // 解析响应
    std::vector<uint16_t> values;
    if (ParseReadOnlyRegisters(response, 0, 30, values) < 0) {
        return -1;
    }

    // 填充数据结构（注意：values[0]对应寄存器1，values[19]对应寄存器20）
    data.battery_voltage = values[0] / 100.0f;       // 寄存器1：1200表示12V
    data.battery_status = values[1];                   // 寄存器2
    data.load_current = values[2] / 1000.0f;           // 寄存器3：10000表示10A
    data.load_voltage = values[3] / 100.0f;            // 寄存器4：1200表示12V
    data.load_status = values[4];                      // 寄存器5
    data.solar_current = values[5] / 1000.0f;          // 寄存器6：1000表示10A
    data.solar_voltage = values[6] / 100.0f;           // 寄存器7：1200表示12V
    data.solar_status = values[7];                     // 寄存器8
    data.internal_temp = values[8] - 40.0f;            // 寄存器9：65表示25℃
    data.external_temp = values[9] - 40.0f;            // 寄存器10：65表示25℃
    data.work_days = values[10];                       // 寄存器11
    data.over_discharge_count_16d = values[11];        // 寄存器12
    data.discharge_today = values[12] * 0.1f;          // 寄存器13：1为0.1Wh
    data.discharge_yesterday = values[13] * 0.1f;      // 寄存器14
    data.discharge_total = values[14] * 0.1f;          // 寄存器15
    data.charge_today = values[15] * 0.1f;             // 寄存器16
    data.charge_yesterday = values[16] * 0.1f;         // 寄存器17
    data.charge_total = values[17] * 0.1f;             // 寄存器18
    data.battery_percent = values[19];                 // 寄存器20：1表示1%
    data.total_over_discharge = values[20];            // 寄存器21
    data.total_under_voltage = values[21];             // 寄存器22
    data.under_voltage_count_16d = values[22];         // 寄存器23

    return 0;
}