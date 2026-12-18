



#ifndef _REMOTE_CONTROLLER_H
#define _REMOTE_CONTROLLER_H


#ifndef REMOTE_CONTROLLER_H
#define REMOTE_CONTROLLER_H

#include <string>
#include <vector>
#include <cstdint>

struct RemoteControllerData {
    float battery_voltage;       // 蓄电池电压（寄存器1），单位V
    int battery_status;          // 蓄电池状态（寄存器2）
    float load_current;          // 负载电流（寄存器3），单位A
    float load_voltage;          // 负载电压（寄存器4），单位V
    int load_status;             // 负载状态（寄存器5）
    float solar_current;         // 光电池电流（寄存器6），单位A
    float solar_voltage;         // 光电池电压（寄存器7），单位V
    int solar_status;            // 光电池状态（寄存器8）
    float internal_temp;         // 内部温度（寄存器9），单位℃
    float external_temp;         // 外部温度（寄存器10），单位℃
    int work_days;               // 累计工作天数（寄存器11）
    int over_discharge_count_16d; // 16天过放次数（寄存器12）
    float discharge_today;       // 当日累计放电量（寄存器13），单位Wh
    float discharge_yesterday;   // 昨日累计放电量（寄存器14），单位Wh
    float discharge_total;       // 累计放电量（寄存器15），单位Wh
    float charge_today;          // 当日累计充电量（寄存器16），单位Wh
    float charge_yesterday;      // 昨日累计充电量（寄存器17），单位Wh
    float charge_total;          // 累计充电量（寄存器18），单位Wh
    int battery_percent;         // 剩余电量百分比（寄存器20），单位%
    int total_over_discharge;    // 总过放次数（寄存器21）
    int total_under_voltage;     // 总欠压次数（寄存器22）
    int under_voltage_count_16d; // 16天内欠压次数（寄存器23）
};

class RemoteController {
public:
    /**
     * @brief 构造函数
     * @param device 串口设备路径，如 "/dev/ttyS3"
     * @param baudrate 波特率，默认9600
     * @param addr 控制器地址，默认0x02
     */
    RemoteController(const std::string& device, int baudrate = 9600, uint8_t addr = 0x02, std::string parity = "N");
    ~RemoteController();

    /**
     * @brief 打开串口
     * @return 0成功，-1失败
     */
    int Open();

    /**
     * @brief 关闭串口
     */
    void Close();

    /**
     * @brief 读取剩余电量百分比（只读寄存器20）
     * @param percent 输出剩余电量百分比（0~100）
     * @return 0成功，-1失败
     */
    int ReadBatteryPercent(int& percent);

    /**
     * @brief 读取所有只读寄存器数据
     * @param data 输出所有数据
     * @return 0成功，-1失败
     */
    int ReadAllData(RemoteControllerData& data);

private:
    // CRC16计算
    uint16_t CalculateCRC16(const uint8_t* data, uint16_t length);

    // 非阻塞发送Modbus指令并接收响应
    int SendCommandNonBlock(const std::vector<uint8_t>& cmd, 
                            std::vector<uint8_t>& response, 
                            int timeout_ms = 1000);

    // 串口配置
    int ConfigureSerialPort(int fd, int baudrate);

    // 解析单个只读寄存器值
    int ParseReadOnlyRegisters(const std::vector<uint8_t>& response, 
                                int start_reg, int count, 
                                std::vector<uint16_t>& values);

    std::string m_device;
    int m_baudrate;
    uint8_t m_addr;
    std::string m_parity;
    int m_fd;
    bool m_is_open;
};

#endif // REMOTE_CONTROLLER_H







#endif