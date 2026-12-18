

#ifndef OSA3L_SENSOR_H
#define OSA3L_SENSOR_H

#include <string>
#include <vector>
#include <cstdint>

// 传感器数据结构
struct OSASensorData {
    float temperature;    // 温度，单位：℃
    float humidity;       // 湿度，单位：%RH
    float dew_point;      // 露点温度，单位：℃
};

class OSA3LSensor {
public:
    /**
     * @brief 构造函数
     * @param device 串口设备路径，如 "/dev/ttyS1" 或 "/dev/ttyUSB0"
     * @param baudrate 波特率，默认 9600
     * @param addr 传感器地址，默认 0x01
     */
    OSA3LSensor(const std::string& device, int baudrate = 9600, uint8_t addr = 0x01, std::string parity = "N");
    ~OSA3LSensor();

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
     * @brief 读取温度和湿度（寄存器 0x0000~0x0001）
     * @param temp 输出温度值
     * @param hum 输出湿度值
     * @return 0 成功，-1 失败
     */
    int ReadTempHum(float& temp, float& hum);

    /**
     * @brief 读取温度、湿度和露点温度（寄存器 0x0000~0x0002）
     * @param data 输出传感器数据
     * @return 0 成功，-1 失败
     */
    int ReadAll(OSASensorData& data);

    /**
     * @brief 读取温度
     * @return 温度值，失败返回 -999.0
     */
    float ReadTemperature();

    /**
     * @brief 读取湿度
     * @return 湿度值，失败返回 -999.0
     */
    float ReadHumidity();

    /**
     * @brief 读取露点温度
     * @return 露点温度值，失败返回 -999.0
     */
    float ReadDewPoint();

private:
    // CRC16 计算
    uint16_t CalculateCRC16(const uint8_t* data, uint16_t length);

    // 发送 Modbus 指令并接收响应
    int SendCommand(const std::vector<uint8_t>& cmd, std::vector<uint8_t>& response, int timeout_ms = 5000);//1秒超时

    // 串口配置
    int ConfigureSerialPort(int fd, int baudrate);

    std::string m_device;    // 串口设备路径
    int m_baudrate;          // 波特率
    uint8_t m_addr;          // 传感器地址
    std::string m_parity;    // 校验位
    int m_fd;                // 串口文件描述符
    bool m_is_open;          // 是否已打开
};

#endif // OSA3L_SENSOR_H