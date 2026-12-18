

#ifndef _LIGHT_SENSOR_H
#define _LIGHT_SENSOR_H


#include <string>
#include <vector>
#include <cstdint>

class LightSensor {
public:
    /**
     * @brief 构造函数
     * @param device 串口设备路径，如 "/dev/ttyS3"
     * @param baudrate 波特率，默认 4800
     * @param addr 传感器地址，默认 0x01
     * @param range_max 量程最大值，65535 或 200000，默认 65535
     */
    LightSensor(const std::string& device, int baudrate = 4800, 
                 uint8_t addr = 0x01, std::string parity = "N" ,int range_max = 65535);
    ~LightSensor();

    /**
     * @brief 打开串口
     * @return 0 成功，-1 失败
     */
    int Open();

    /**
     * @brief 关闭串口
     */
    void Close();

    /**
     * @brief 读取光照度值
     * @param lux 输出光照度值（单位：Lux）
     * @return 0 成功，-1 失败
     */
    int ReadIlluminance(int& lux);

private:
    // CRC16 计算
    uint16_t CalculateCRC16(const uint8_t* data, uint16_t length);

    // 发送 Modbus 指令并接收响应
    int SendCommand(const std::vector<uint8_t>& cmd, std::vector<uint8_t>& response, int timeout_ms = 1000);

    // 串口配置
    int ConfigureSerialPort(int fd, int baudrate);

    std::string m_device;    // 串口设备路径
    int m_baudrate;          // 波特率
    uint8_t m_addr;          // 传感器地址
    std::string m_parity;    // 校验位
    int m_range_max;         // 量程最大值
    int m_fd;                // 串口文件描述符
    bool m_is_open;          // 是否已打开
};




#endif