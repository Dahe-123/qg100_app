





#ifndef _MODULE_MANAGE_H
#define _MODULE_MANAGE_H

#include <linux/types.h>  // 包含 __u8 的定义
#include "basic/basic_include_all.h"
#include "app_msg/app_msg_transpond.h"
#include "business/cmd.h"
#include "config/config.h"

#define IOCTL_MAGIC				'I'
#define IOCTL_IO_ENABLE			_IOW(IOCTL_MAGIC, 0, __u8)
#define IOCTL_IO_DISABLE		_IOW(IOCTL_MAGIC, 1, __u8)
#define IOCTL_IO_GETVALUE		_IOWR(IOCTL_MAGIC, 2, __u8)


#define BATTERY_DEVICE         "/dev/ttyS1"
#define LIGHT_SENSOR_DEVICE    "/dev/ttyS2"
#define TEMP_HUMIDITY_SENSOR_DEVICE "/dev/ttyS3"

#define COMMON_TIME     300

typedef enum///<校验
{
    USB_NO =0,
    MODULE_1,
    MODULE_2,
    MODULE_3,
    MODULE_4,
    MODULE_5,
    MODULE_6,
    MODULE_7,
    MODULE_8,
    MODULE_9,
    MODULE_BT,
    MODULE_USB_HUB,
    MODULE_16 = 16,
} MODULE_ID_E;

typedef enum///<校验
{
    MODULE_NONE =0,
    MODULE_ETH_0,
    MODULE_ETH_1,
    MODULE_ETH_2,
    MODULE_ETH_3,
    MODULE_CAT1,
    MODULE_MAX
} ETH_ID_E;

#define POWER_DEV_PATH "/dev/qg100_12v"
#define ETH_POWER_DEV_PATH "/dev/qg100_expower"

s32 PowerCtrl(const char *path, int sta, unsigned char gpio);
int EthPowerOn(int port, int timeout_sec);
int EthPowerOn2(int port, int timeout_sec);
void EthPowerOff(int port);
void EthPowerOff2(int port);

class ThreadModuleManage : public ThreadObjectAbstract {
public:
    ThreadModuleManage(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag = true);
    s32 Run(void* argc);

private:

};


class ED330Ctrl {
public:
    ~ED330Ctrl();
    friend class Singleton<ED330Ctrl>;
    static ED330Ctrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(int sensor_sta);

private:
    s32 Init();
    ED330Ctrl();

    std::atomic_bool m_trigger_flag;
    int m_sensor_sta;
    std::string m_prefix;
    unsigned char m_gpio;

    static ED330Ctrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;
};

class CameraCtrl {
public:
    ~CameraCtrl();
    friend class Singleton<CameraCtrl>;
    static CameraCtrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(int sensor_sta);
    s32 PowerOnInit();

private:
    CameraCtrl();

    std::atomic_bool m_trigger_flag;
    int m_sensor_sta;
    std::string m_prefix;
    unsigned char m_gpio_camera;
    unsigned char m_gpio_laser;
    unsigned char m_network_eth0;
    unsigned char m_network_eth3;

    static CameraCtrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;
};

class Camera2Ctrl {
public:
    ~Camera2Ctrl();
    friend class Singleton<Camera2Ctrl>;
    static Camera2Ctrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(int sensor_sta, int eth_index);
    s32 PowerOnInit();

private:
    Camera2Ctrl();

    std::atomic_bool m_trigger_flag;
    int m_sensor_sta;
    int m_eth_index;
    std::string m_prefix;
    unsigned char m_gpio_camera2;
    unsigned char m_gpio_camera3;
    unsigned char m_network_eth1;
    unsigned char m_network_eth2;

    static Camera2Ctrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;
};

class OSA3LCtrl {
public:
    ~OSA3LCtrl();
    friend class Singleton<OSA3LCtrl>;
    static OSA3LCtrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(int sensor_sta);
    s32 PowerOnInit();
private:
    OSA3LCtrl();

    std::atomic_bool m_trigger_flag;
    int m_sensor_sta;
    std::string m_prefix;
    std::string m_device_type;
    Timer m_timer;
    unsigned char m_gpio;

    static OSA3LCtrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;

};

class LightCtrl {
public:
    ~LightCtrl();
    friend class Singleton<LightCtrl>;
    static LightCtrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(int sensor_sta);
    s32 PowerOnInit();

private:
    LightCtrl();

    std::atomic_bool m_trigger_flag;
    int m_sensor_sta;
    std::string m_prefix;
    std::string m_device_type;
    unsigned char m_gpio;

    static LightCtrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;

};


class FengsanCtrl {
public:
    ~FengsanCtrl();
    friend class Singleton<FengsanCtrl>;
    static FengsanCtrl* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    void Trigger(int sensor_sta);
    s32 PowerOnInit();

private:
    FengsanCtrl();

    std::atomic_bool m_trigger_flag;
    int m_sensor_sta;
    std::string m_prefix;
    std::string m_device_type;
    unsigned char m_gpio;

    static FengsanCtrl* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;

};


class SensorInfo {
public:
    typedef enum _tagRunState {
        IDLE = 0,
        READ_TEMPER,
        READ_GPS,
        READ_LIGHT,
        READ_BATTERY,
        REPORT,
    } RunState;

    ~SensorInfo();
    friend class Singleton<SensorInfo>;
    static SensorInfo* GetInstance();
    
    void Run();
    void SetMqttObject(void* msg_handle);
    s32 PowerOnInit();
    void Trigger();
    void Getvalue(std::string &imei, std::string &dev_name, std::string &iccid);

private:
    SensorInfo();
    std::string FindFirstDir(const std::string& base_path);
    s32 RunIdle();
    s32 RunReadIIC();
    s32 RunReadTemper();
    s32 RunReadGPS();
    s32 RunReadLight();
    s32 RunReadBattery();
    s32 RunReport();


    std::atomic_bool m_trigger_flag;
    std::string m_res_prefix;
    std::string m_req_prefix;
    std::string m_iic_path;
    std::string m_sensor_name;
    std::string m_temperature_path;  // 温度路径，读出来的值如 26900（需除以 1000 得到 ℃）
    std::string m_humidity_path;     // 湿度路径，读出来的值如 50627（需除以 1000 得到 %RH）
    std::string m_dev_name; //设备名称，表示设备的型号或项目名称

    static SensorInfo* m_instance;
    void* m_msg_handle;

    MutexLock m_lock;
    DeviceConfig m_params;
    u8 m_state;
    GpsCellInfo m_cell_info;
    SensorData m_collect_data;
    bool m_is_first_start;  // 程序第一次启动标志

};






#endif














