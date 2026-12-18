
#include <fcntl.h>      // 提供 O_RDWR, O_RDONLY, O_WRONLY 等
#include <unistd.h>     // 提供 close(), read(), write() 等
#include <sys/ioctl.h>  // 提供 ioctl()
#include <iostream>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>

#include "business/module_manage.h"
#include "business/heartbeat.h"
#include "basic/auto_print.h"
#include "interface/json_interface.h"
#include "basic/common_utils.h"
#include "business/sensor/osa3l_sensor.h"
#include "business/sensor/gps.h"
#include "business/sensor/light_sensor.h"
#include "business/sensor/remote_controller.h"
#include "business/ntrip_manage.h"


#undef TAG
#define TAG "wt:"


s32 PowerCtrl(const char *path, int sta, unsigned char gpio) {
    int fd, ret = 0;
    
    fd = open(path, O_RDWR);
    if (fd < 0) {
        LogN_Y(TAG, "open failed dev[%s] gpio[%d]\n", path, gpio);
        return -1;
    } 
    ret = ioctl(fd, sta == 1 ? IOCTL_IO_ENABLE : IOCTL_IO_DISABLE, &gpio);
    if (ret < 0) {
        LogN_Y(TAG, "ioctl failed dev[%s] gpio[%d]\n", path, gpio);
        close(fd);
        return ret;
    }
    close(fd);
    return ret;
}

int EthPowerOn(int port, int timeout_sec) {
    char cmd[256];
    char ifname[8];
    int ret;
    int i;
    snprintf(ifname, sizeof(ifname), "FE%d", port);
    // 1. 轮询等待网口设备出现
    LogN(TAG, "[ETH] Waiting for [%s] to appear\n", ifname);
    for (i = 0; i < timeout_sec; i++) {
        snprintf(cmd, sizeof(cmd), "ip link show %s >/dev/null 2>&1", ifname);
        if (system(cmd) == 0) {
            LogN(TAG, "[ETH] %s appeared after %d seconds\n", ifname, i + 1);
            break;
        }
        sleep(1);
    }

    if (i >= timeout_sec) {
        LogN(TAG, "[ETH] %s did not appear within %d seconds\n", ifname, timeout_sec);
        return -1;
    }

    // 3. 让内核启用网口（触发链路协商）
    snprintf(cmd, sizeof(cmd), "ip link set %s up", ifname);
    ret = system(cmd);
    if (ret != 0) {
        LogN(TAG, "[ETH] Failed to bring up[%s] cmd[%s]\n", ifname, cmd);
        return -1;
    }

    // 4. 等待链路协商完成
    sleep(2);

    // 5. 调用 ifup，让 interfaces 里的配置生效
    snprintf(cmd, sizeof(cmd), "ifup %s", ifname);
    LogN(TAG, "[ETH] Calling ifup[%s] cmd[%s]\n", ifname, cmd);
    ret = system(cmd);
    if (ret != 0) {
        LogN(TAG, "[ETH] ifup[%s] failed. cmd[%s]\n", ifname, cmd);
        return -1;
    }

    LogN(TAG, "[ETH][%s】 configured successfully\n", ifname);
    return 0;
}

int EthPowerOn2(int port, int timeout_sec) {
    char cmd[256];
    char ifname[8];
    int ret;
    int i;
    snprintf(ifname, sizeof(ifname), "FE%d", port);
    
    // 1. 轮询等待网口设备出现
    LogN(TAG, "[ETH] Waiting for [%s] to appear\n", ifname);
    for (i = 0; i < timeout_sec; i++) {
        snprintf(cmd, sizeof(cmd), "ip link show %s >/dev/null 2>&1", ifname);
        if (system(cmd) == 0) {
            LogN(TAG, "[ETH] %s appeared after %d seconds\n", ifname, i + 1);
            break;
        }
        sleep(1);
    }

    if (i >= timeout_sec) {
        LogN(TAG, "[ETH] %s did not appear within %d seconds\n", ifname, timeout_sec);
        return -1;
    }

    // 2. 启用网口（触发链路协商）
    snprintf(cmd, sizeof(cmd), "ip link set %s up", ifname);
    ret = system(cmd);
    if (ret != 0) {
        LogN(TAG, "[ETH] Failed to bring up[%s] cmd[%s]\n", ifname, cmd);
        return -1;
    }

    // 3. 等待链路协商完成
    sleep(2);

    // 4. 清除已有 IP（避免重复添加报错）
    snprintf(cmd, sizeof(cmd), "ip addr flush dev %s", ifname);
    system(cmd);

    // 5. 根据端口配置 IP（直接手动配置，不依赖 ifup）
    // 注意：这里假设 eth0=192.168.1.x, eth1=192.168.2.x, eth2=192.168.3.x, eth3=192.168.4.x
    // 板子自身 IP 和 网关 IP 都要加
    switch (port) {
        case 0:
            system("ip addr add 192.168.1.160/24 dev FE0");
            system("ip addr add 192.168.1.1/24 dev FE0");
            break;
        case 1:
            system("ip addr add 192.168.2.160/24 dev FE1");
            system("ip addr add 192.168.2.1/24 dev FE1");
            break;
        case 2:
            system("ip addr add 192.168.3.160/24 dev FE2");
            system("ip addr add 192.168.3.1/24 dev FE2");
            break;
        case 3:
            system("ip addr add 192.168.4.160/24 dev FE3");
            system("ip addr add 192.168.4.1/24 dev FE3");
            break;
        default:
            LogN(TAG, "[ETH] Unsupported port[%d]\n", port);
            return -1;
    }

    // 6. 验证 IP 是否配置成功
    snprintf(cmd, sizeof(cmd), "ip addr show %s | grep inet", ifname);
    ret = system(cmd);
    if (ret != 0) {
        LogN(TAG, "[ETH] Failed to configure IP on [%s]\n", ifname);
        return -1;
    }

    LogN(TAG, "[ETH][%s] configured successfully\n", ifname);
    return 0;
}

void EthPowerOff(int port) {
    char cmd[256];
    char ifname[8];

    snprintf(ifname, sizeof(ifname), "FE%d", port);
    // 1. ifdown，让 interfaces 执行清理
    snprintf(cmd, sizeof(cmd), "ifdown %s 2>/dev/null", ifname);
    system(cmd);

    // // 2. 清 IP
    // snprintf(cmd, sizeof(cmd), "ip addr flush dev %s 2>/dev/null", ifname);
    // system(cmd);

    // // 3. 关网口
    // snprintf(cmd, sizeof(cmd), "ip link set %s down 2>/dev/null", ifname);
    // system(cmd);

    LogN(TAG, "[ETH][%s】 powered off successfully\n", ifname);
}

void EthPowerOff2(int port) {
    char cmd[256];
    char ifname[8];

    snprintf(ifname, sizeof(ifname), "eth%d", port);
    // 1. ifdown，让 interfaces 执行清理
    snprintf(cmd, sizeof(cmd), "ifdown %s 2>/dev/null", ifname);
    system(cmd);

    // // 2. 清 IP
    snprintf(cmd, sizeof(cmd), "ip addr flush dev %s 2>/dev/null", ifname);
    system(cmd);

    // // 3. 关网口
    snprintf(cmd, sizeof(cmd), "ip link set %s down 2>/dev/null", ifname);
    system(cmd);

    LogN(TAG, "[ETH][%s】 powered off successfully\n", ifname);
}

static s32 PowerGet(const char *path, unsigned char &gpio) {
    int fd, ret = 0;
    u8 databuf = 0;
    //LogN_Y(TAG, "PowerGet dev[%s] gpio[%d]\n", POWER_DEV_PATH, gpio);
    fd = open(path, O_RDWR);
    if (fd < 0) {
        LogN_Y(TAG, "open failed dev[%s] gpio[%d]\n", path, gpio);
        return -1;
    } 
    ret = ioctl(fd, IOCTL_IO_GETVALUE, &gpio);
    if (ret < 0) {
        LogN_Y(TAG, "ioctl failed dev[%s] gpio[%d]\n", path, gpio);
        close(fd);
        return ret;
    }
    close(fd);
    return ret;
}





ThreadModuleManage::ThreadModuleManage(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag)
      : ThreadObjectAbstract(argc, max_abnormal_cycle, thread_name, monitor_flag) {
    };

s32 ThreadModuleManage::Run(void* argc) {
    MqttManager* mqtt_manager = MqttManager::GetInstance();
    void* mqtt_obj_hb = mqtt_manager->RegisterMqttObject();

    ED330Ctrl* ed330_ctrl = ED330Ctrl::GetInstance();
    ed330_ctrl->SetMqttObject(mqtt_obj_hb);

    //只控制相机1和eth0/eth3
    CameraCtrl* camera_ctrl = CameraCtrl::GetInstance();
    camera_ctrl->SetMqttObject(mqtt_obj_hb);
    camera_ctrl->PowerOnInit();

    //只控制相机2和eth1
    Camera2Ctrl* camera2_ctrl = Camera2Ctrl::GetInstance();
    camera2_ctrl->SetMqttObject(mqtt_obj_hb);
    camera2_ctrl->PowerOnInit();

    //20260915需求变更，不读这个传感器
    //OSA3LCtrl* osa3l_ctrl = OSA3LCtrl::GetInstance();
    //osa3l_ctrl->PowerOnInit();

    LightCtrl* light_ctrl = LightCtrl::GetInstance();
    light_ctrl->SetMqttObject(mqtt_obj_hb);
    light_ctrl->PowerOnInit();

    FengsanCtrl* fengsan_ctrl = FengsanCtrl::GetInstance();
    fengsan_ctrl->SetMqttObject(mqtt_obj_hb);
    fengsan_ctrl->PowerOnInit();

    SensorInfo* sensor_read = SensorInfo::GetInstance();
    sensor_read->PowerOnInit();
    sensor_read->SetMqttObject(mqtt_obj_hb);

    LogN_Y(TAG, "Module interface starting main loop\n");
    while (1) {
        Clear();
        ed330_ctrl->Run();
        camera_ctrl->Run();
        camera2_ctrl->Run();
        //osa3l_ctrl->Run();
        light_ctrl->Run();
        fengsan_ctrl->Run();
        sensor_read->Run();
        SleepMSec(100);
    }
    return 0;
}


//--------------------------
ED330Ctrl* ED330Ctrl::m_instance = nullptr;

ED330Ctrl::ED330Ctrl(): m_trigger_flag(false) {
    m_prefix = "v1/devices/me/rpc/response/";
    m_gpio = MODULE_5;
}

ED330Ctrl::~ED330Ctrl() {

}


ED330Ctrl* ED330Ctrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<ED330Ctrl>::Instance();
    }
    return m_instance;
}

void ED330Ctrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void ED330Ctrl::Trigger(int sensor_sta) {
    m_trigger_flag = true;
    m_sensor_sta = sensor_sta;
}

s32 ED330Ctrl::Init() {
    s32 ret = 0;

    return ret;
}

void ED330Ctrl::Run() {
    int ret = -1;
    if (m_trigger_flag) {
        m_trigger_flag = false;

        int retry_count = 2;
        for (int i = 0; i < retry_count; i++) {
            ret = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio);
            if (ret >= 0) {
                break;  // 成功则退出循环
            }
            LogN_Y(TAG, "ED330Ctrl gpio[%d] failed, retry[%d]\n", m_gpio, i + 1);
            sleep(1);
        }

        std::string imei, dev_name, ccid;
        SensorInfo* sensor_read = SensorInfo::GetInstance();
        sensor_read->Getvalue(imei, dev_name, ccid);

        Ed330RespParams params;
        params.imei = imei;
        params.msgCode = (ret >= 0) ? 1 : -1;
        params.sensorSta = m_sensor_sta;

        MqttMessage msg = MqttBuilder::buildEd330Response(params);

        JsonObject send_json;
        JsonObject recv_json;
        JsonED330Interface ed330_interface(m_msg_handle, "ED330");
        ed330_interface.encodeCmdReq(send_json, msg);

        MqttManager* mqtt_manager = MqttManager::GetInstance();
        std::string topic = m_prefix + dev_name;
        s32 ret = mqtt_manager->Send(m_msg_handle, topic, send_json);

    }

}

//--------------------------
CameraCtrl* CameraCtrl::m_instance = nullptr;

CameraCtrl::CameraCtrl(): m_trigger_flag(false) {
    m_prefix = "v1/devices/me/rpc/response/";
    m_gpio_camera = MODULE_1;
    m_gpio_laser = MODULE_3;
    m_network_eth0 = MODULE_ETH_0;
    m_network_eth3 = MODULE_ETH_3;
}

CameraCtrl::~CameraCtrl() {

}


CameraCtrl* CameraCtrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<CameraCtrl>::Instance();
    }
    return m_instance;
}

void CameraCtrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void CameraCtrl::Trigger(int sensor_sta) {
    m_trigger_flag = true;
    m_sensor_sta = sensor_sta;
}

s32 CameraCtrl::PowerOnInit() {
    return 0;
}

void CameraCtrl::Run() {
    int ret1 = -1, ret2 = -1;
    if (m_trigger_flag) {
        m_trigger_flag = false;

        int retry_count = 2;
        //相机1
        for (int i = 0; i < retry_count; i++) {
            ret1 = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio_camera);
            if (ret1 >= 0) {
                break;  // 成功则退出循环
            }
            LogN_Y(TAG, "CameraCtrl gpio[%d] failed, retry[%d]\n", m_gpio_camera, i + 1);
            sleep(1);
        }

        //激光
        for (int i = 0; i < retry_count; i++) {
            ret2 = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio_laser);
            if (ret2 >= 0) {
                break;  // 成功则退出循环
            }
            LogN_Y(TAG, "CameraCtrl gpio[%d] failed, retry[%d]\n", m_gpio_laser, i + 1);
            sleep(1);
        }

        //网卡eth0和eth3
        for (int cnt = 0; cnt < retry_count; cnt++) {
            if(m_sensor_sta != 1) {//挂ip
                EthPowerOff(0);
                EthPowerOff(3);
                sleep(1);
            }
            ret1 = PowerCtrl(ETH_POWER_DEV_PATH, m_sensor_sta, m_network_eth0);
            PowerCtrl(ETH_POWER_DEV_PATH, m_sensor_sta, m_network_eth3);
            if (ret1 >= 0) {
                if(m_sensor_sta == 1) {//上IP
                    EthPowerOn2(0, 5);
                    EthPowerOn2(3, 5);
                }
                break;  // 成功则退出循环
            }
            LogN_Y(TAG, "CameraCtrl eth[%d] failed, retry[%d] sta[%d]\n", 0, cnt + 1, m_sensor_sta);
            sleep(1);
        }

        std::string imei, dev_name, ccid;
        SensorInfo* sensor_read = SensorInfo::GetInstance();
        sensor_read->Getvalue(imei, dev_name, ccid);

        CamPowerRespParams params;
        params.imei = imei;
        params.msgCode = (ret1 >= 0 && ret2 >= 0) ? 1 : -1;

        unsigned char gpio = m_gpio_camera;
        s32 ret = PowerGet(POWER_DEV_PATH, gpio);
        if(ret == 0) {
            params.camSta = (gpio == 1)? 1: 0;
            params.ntpStatus = "success";
        } else {
            params.camSta = 0;
            params.ntpStatus = "failed";
        }
        params.ntpTime = GetCurrentTimeString();

        JsonObject send_json;
        JsonObject recv_json;
        JsonCameraInterface camera_interface(m_msg_handle, "cam_power");
        camera_interface.encodeCmdReq(send_json, params);

        MqttManager* mqtt_manager = MqttManager::GetInstance();
        std::string topic = m_prefix + dev_name;
        ret = mqtt_manager->Send(m_msg_handle, topic, send_json);
    }

}

//--------------------------
Camera2Ctrl* Camera2Ctrl::m_instance = nullptr;

Camera2Ctrl::Camera2Ctrl(): m_trigger_flag(false) {
    m_prefix = "v1/devices/me/rpc/response/";
    m_gpio_camera2 = MODULE_8;
    m_network_eth1 = MODULE_ETH_1;

    m_gpio_camera3 = MODULE_7;
    m_network_eth2 = MODULE_ETH_2;
}

Camera2Ctrl::~Camera2Ctrl() {

}


Camera2Ctrl* Camera2Ctrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<Camera2Ctrl>::Instance();
    }
    return m_instance;
}

void Camera2Ctrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void Camera2Ctrl::Trigger(int sensor_sta, int eth_index) {
    m_trigger_flag = true;
    m_sensor_sta = sensor_sta;
    m_eth_index = eth_index;
}

s32 Camera2Ctrl::PowerOnInit() {
    return 0;
}

void Camera2Ctrl::Run() {
    int ret1 = -1, ret2 = -1;
    if (m_trigger_flag) {
        m_trigger_flag = false;

        int retry_count = 2;
        if(m_eth_index == 1) {
            //相机2
            for (int i = 0; i < retry_count; i++) {
                ret1 = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio_camera2);
                if (ret1 >= 0) {
                    break;  // 成功则退出循环
                }
                LogN_Y(TAG, "CameraCtrl gpio[%d] failed, retry[%d]\n", m_gpio_camera2, i + 1);
                sleep(1);
            }

            //网卡eth1
            for (int cnt = 0; cnt < retry_count; cnt++) {
                if(m_sensor_sta != 1) {//挂ip
                    EthPowerOff(1);
                    sleep(1);
                }
                ret1 = PowerCtrl(ETH_POWER_DEV_PATH, m_sensor_sta, m_network_eth1);
                if (ret1 >= 0) {
                    if(m_sensor_sta == 1) {//上IP
                        EthPowerOn2(1, 10);
                    }
                    break;  // 成功则退出循环
                }
                LogN_Y(TAG, "Camera2Ctrl eth[%d] failed, retry[%d] sta[%d]\n", 1, cnt + 1, m_sensor_sta);
                sleep(1);
            }
        } else if(m_eth_index == 2) {
            //相机3
            for (int i = 0; i < retry_count; i++) {
                ret1 = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio_camera3);
                if (ret1 >= 0) {
                    break;  // 成功则退出循环
                }
                LogN_Y(TAG, "CameraCtrl gpio[%d] failed, retry[%d]\n", m_gpio_camera3, i + 1);
                sleep(1);
            }

            //网卡eth2
            for (int cnt = 0; cnt < retry_count; cnt++) {
                if(m_sensor_sta != 1) {//挂ip
                    EthPowerOff(2);
                    sleep(1);
                }
                ret1 = PowerCtrl(ETH_POWER_DEV_PATH, m_sensor_sta, m_network_eth2);
                if (ret1 >= 0) {
                    if(m_sensor_sta == 1) {//上IP
                        EthPowerOn2(2, 10);
                    }
                    break;  // 成功则退出循环
                }
                LogN_Y(TAG, "Camera2Ctrl eth[%d] failed, retry[%d] sta[%d]\n", 1, cnt + 1, m_sensor_sta);
                sleep(1);
            }

        }

        std::string imei, dev_name, ccid;
        SensorInfo* sensor_read = SensorInfo::GetInstance();
        sensor_read->Getvalue(imei, dev_name, ccid);

        CamPowerRespParams params;
        params.imei = imei;

        unsigned char gpio;
        if(m_eth_index == 1) {
            gpio = m_network_eth1;
        } else {
            gpio = m_network_eth2;
        }
        s32 ret = PowerGet(ETH_POWER_DEV_PATH, gpio);
        if(ret == 0) {
            params.camSta = (gpio == 1)? 1: 0;
            params.ntpStatus = "success";
        } else {
            params.camSta = 0;
            params.ntpStatus = "failed";
            
        }
        params.msgCode = params.camSta;
        params.ntpTime = GetCurrentTimeString();

        JsonObject send_json;
        JsonObject recv_json;
        std::string method;
        if(m_eth_index == 1) {
            method = "surveillance";
        } else {
            method = "surveillance-2";
        }
        JsonCamera2Interface camera_interface(m_msg_handle, method.c_str());
        camera_interface.encodeCmdReq(send_json, params);

        MqttManager* mqtt_manager = MqttManager::GetInstance();
        std::string topic = m_prefix + dev_name;
        ret = mqtt_manager->Send(m_msg_handle, topic, send_json);
    }

}

//--------------------------
OSA3LCtrl* OSA3LCtrl::m_instance = nullptr;

OSA3LCtrl::OSA3LCtrl(): m_trigger_flag(false), m_timer(Timer::TIMER_SEC, COMMON_TIME) {
    m_prefix = "v1/devices/me/rpc/response/";
    m_device_type = "Temp_Humidity Sensor";
    m_gpio = MODULE_6;
    m_timer.Start();
}

OSA3LCtrl::~OSA3LCtrl() {

}


OSA3LCtrl* OSA3LCtrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<OSA3LCtrl>::Instance();
    }
    return m_instance;
}

void OSA3LCtrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void OSA3LCtrl::Trigger(int sensor_sta) {
    m_trigger_flag = true;
    m_sensor_sta = sensor_sta;
}

s32 OSA3LCtrl::PowerOnInit() {
    int ret = PowerCtrl(POWER_DEV_PATH, 1, m_gpio);//上电
    SleepMSec(5000);//等待5秒，让硬件完成开机
    return 0;
}

void OSA3LCtrl::Run() {
    bool is_power = false;
    if(!m_timer.IsEnd()) {
        return;
    }

    m_trigger_flag = false;
    unsigned char gpio = m_gpio;
    s32 ret = PowerGet(POWER_DEV_PATH, gpio);
    if(ret == 0) {
        LogN(TAG, "[%s] is [%s]\n", m_device_type.c_str(), (gpio == 1)? "power on": "power off");
        is_power = (gpio == 1) ? true: false;
    } else {
        LogN(TAG, "[%s] PowerGet error\n", m_device_type);
    }

    if(!is_power) {
        int ret = PowerCtrl(POWER_DEV_PATH, 1, m_gpio);//上电
    }

    m_timer.Reset(Timer::TIMER_SEC, COMMON_TIME);
}

//--------------------------
LightCtrl* LightCtrl::m_instance = nullptr;

LightCtrl::LightCtrl(): m_trigger_flag(false){
    m_prefix = "v1/devices/me/rpc/response/";
    m_device_type = "Light Sensor";
    m_gpio = MODULE_2;
}

LightCtrl::~LightCtrl() {

}


LightCtrl* LightCtrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<LightCtrl>::Instance();
    }
    return m_instance;
}

void LightCtrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void LightCtrl::Trigger(int sensor_sta) {
    m_trigger_flag = true;
    m_sensor_sta = sensor_sta;
}

s32 LightCtrl::PowerOnInit() {
    //int ret = PowerCtrl(POWER_DEV_PATH, 1, m_gpio);//上电
    return 0;
}

void LightCtrl::Run() {
    int ret1 = -1;
    if (m_trigger_flag) {
        m_trigger_flag = false;

        int retry_count = 2;
        for (int i = 0; i < retry_count; i++) {
            ret1 = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio);
            if (ret1 >= 0) {
                break;  // 成功则退出循环
            }
            LogN_Y(TAG, "LightCtrl gpio[%d] failed, retry[%d]\n", m_gpio, i + 1);
            sleep(1);
        }

        //恢回复和风扇公用一个回复，因为接口一样
    }


}

//--------------------------
FengsanCtrl* FengsanCtrl::m_instance = nullptr;

FengsanCtrl::FengsanCtrl(): m_trigger_flag(false) {
    m_prefix = "v1/devices/me/rpc/response/";
    m_device_type = "Feng_san";
    m_gpio = MODULE_4;
}

FengsanCtrl::~FengsanCtrl() {

}


FengsanCtrl* FengsanCtrl::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<FengsanCtrl>::Instance();
    }
    return m_instance;
}

void FengsanCtrl::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

void FengsanCtrl::Trigger(int sensor_sta) {
    m_trigger_flag = true;
    m_sensor_sta = sensor_sta;
}

s32 FengsanCtrl::PowerOnInit() {
    //int ret = PowerCtrl(POWER_DEV_PATH, 1, m_gpio);//上电
    return 0;
}

void FengsanCtrl::Run() {
    int ret1 = -1;
    if (m_trigger_flag) {
        m_trigger_flag = false;

        //相机
        int retry_count = 2;
        for (int i = 0; i < retry_count; i++) {
            ret1 = PowerCtrl(POWER_DEV_PATH, m_sensor_sta, m_gpio);
            if (ret1 >= 0) {
                break;  // 成功则退出循环
            }
            LogN_Y(TAG, "FengsanCtrl gpio[%d] failed, retry[%d]\n", m_gpio, i + 1);
            sleep(1);
        }

        std::string imei, dev_name, ccid;
        SensorInfo* sensor_read = SensorInfo::GetInstance();
        sensor_read->Getvalue(imei, dev_name, ccid);

        FengPowerRespParams params;
        params.imei = imei;
        params.msgCode = (ret1 >= 0) ? 1 : -1;

        unsigned char gpio = m_gpio;
        s32 ret = PowerGet(POWER_DEV_PATH, gpio);
        if(ret == 0) {
            params.camSta = (gpio == 1)? 1: 0;
        } else {
            params.camSta = 0;
        }
        JsonObject send_json;
        JsonFengInterface camera_interface(m_msg_handle, "fan");
        camera_interface.encodeCmdReq(send_json, params);

        MqttManager* mqtt_manager = MqttManager::GetInstance();
        std::string topic = m_prefix + dev_name;
        ret = mqtt_manager->Send(m_msg_handle, topic, send_json);
    }
}

//---------------------------------
SensorInfo* SensorInfo::m_instance = nullptr;

SensorInfo::SensorInfo(): m_trigger_flag(false) {
    m_res_prefix = "v1/devices/me/rpc/response/";
    m_req_prefix = "v1/devices/me/rpc/response/";//两个需要保持一致
    m_state = IDLE;
    m_sensor_name = "SDTianHe-V1.0";

    m_iic_path = "/sys/devices/platform/ff040000.i2c/i2c-0/0-0045/hwmon/";
    m_temperature_path = "";
    m_humidity_path = "";

    m_dev_name.clear();
    m_dev_name = "AquaSeen-FX-220"; //先初始化成这个，如果获取到imie，会被改变
    m_cell_info = {};
    m_is_first_start = false; //2026-09-16 取消主动上报功能
}

SensorInfo::~SensorInfo() {

}


SensorInfo* SensorInfo::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<SensorInfo>::Instance();
    }
    return m_instance;
}

void SensorInfo::SetMqttObject(void* msg_handle) {
    m_msg_handle = msg_handle;
}

std::string SensorInfo::FindFirstDir(const std::string& base_path) {
    std::vector<std::string> subdirs;
    
    DIR* dir = opendir(base_path.c_str());
    if (!dir) {
        LogN(TAG, "Cannot open directory[%s]\n", base_path.c_str());
        return "";
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // 跳过 "." 和 ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        // 检查是否为目录
        std::string full_path = base_path + "/" + entry->d_name;
        struct stat statbuf;
        if (stat(full_path.c_str(), &statbuf) == 0 && S_ISDIR(statbuf.st_mode)) {
            subdirs.push_back(entry->d_name);
        }
    }
    
    closedir(dir);
    
    // 打印所有子目录
    std::cout << "Found " << subdirs.size() << " subdirectories under " << base_path << ":" << std::endl;
    for (size_t i = 0; i < subdirs.size(); i++) {
        std::cout << "  [" << i << "] " << subdirs[i] << std::endl;
        LogN(TAG, "subdirectories[%s]\n", subdirs[i].c_str());
    }
    
    // 返回第一个子目录
    if (!subdirs.empty()) {
        return subdirs[0];
    }
    
    return "";
}

s32 SensorInfo::PowerOnInit() {
    std::string str= FindFirstDir(m_iic_path);
    if(str != "") {// /sys/devices/platform/ff060000.i2c/i2c-2/2-0045/hwmon/hwmon2/temp1_input
        m_temperature_path = m_iic_path + str + "/temp1_input";
        m_humidity_path = m_iic_path + str + "/humidity1_input";
        LogN(TAG, "target path[%s]\n", m_temperature_path.c_str());
        LogN(TAG, "target path[%s]\n", m_humidity_path.c_str());
    } else {
        LogN(TAG, "[%s] no sub path\n", str.c_str());
    }

    char response[512];
    int n = do_query("{\"req\":\"cell_info\"}", response, sizeof(response), 30000);
    if (n > 0) {
        LogN(TAG, "recv cell_info[%s]\n", response);
        JsonObject recv_json(response);
        JsonGpsCellInterface register_interface(m_msg_handle, "cell_info");
        register_interface.decodeAndGet(recv_json, m_cell_info);
        m_dev_name = "AquaSeen-FX-" + m_cell_info.imei;  //m_dev_name = "AquaSeen-FX-220";
        LogN(TAG, "imei[%s] ccid[%s] dev_name[%s]\n", m_cell_info.imei.c_str(), m_cell_info.ccid.c_str(), m_dev_name.c_str()); 
    } else {
        LogN(TAG, "request imei failed\n");
    }

    Config* config = Config::GetInstance();
    config->getConfig(m_params);
    return 0;
}

void SensorInfo::Trigger() {
    m_trigger_flag = true;
}

void SensorInfo::Getvalue(std::string &imei, std::string &dev_name, std::string &iccid) {
    //imei = m_cell_info.imei;
    imei = m_dev_name;//注意，这不是bug,而是协议要求
    dev_name = m_dev_name;
    iccid = m_cell_info.ccid;
}

void SensorInfo::Run() {
    s32 ret = -1;
    switch (m_state)
    {
    case IDLE:
        ret = RunIdle();
        if(ret > 0) {
            m_state = READ_TEMPER;
        } else {
            m_state = IDLE;
        }
        break;
    case READ_TEMPER:
        ret = RunReadIIC();
        //ret = RunReadTemper();
        if(ret >= 0) {
            m_state = READ_GPS;
        } else {
            m_state = READ_TEMPER;
        }
        break;
    case READ_GPS:
        ret = RunReadGPS();
        if(ret >= 0) {
            m_state = READ_LIGHT;
        } else {
            m_state = READ_GPS;
        }
        break;
    case READ_LIGHT:
        ret = RunReadLight();
        if(ret >= 0) {
            m_state = READ_BATTERY;
        } else {
            m_state = READ_LIGHT;
        }
        break;

    case READ_BATTERY:
        ret = RunReadBattery();
        if(ret >= 0) {
            m_state = REPORT;
        } else {
            m_state = READ_BATTERY;
        }
        break;
    case REPORT:
        ret = RunReport();
        m_state = IDLE;
        break;
    default:
        break;
    }

}

s32 SensorInfo::RunIdle() {
    if(m_is_first_start) { //m_is_first_start和m_trigger_flag不能并列
        m_collect_data = {};
        return 1;
    } else if(m_trigger_flag) {
        m_trigger_flag = false;
        m_collect_data = {};
        return 1;
    } else {
        return 0;
    }

    
}

s32 SensorInfo::RunReadIIC() {
    if(m_temperature_path == "") {
        PowerOnInit();
    }
    if(m_temperature_path != "") {
        std::string result;
        std::string cmd;
        cmd.append("cat ").append(m_temperature_path);
        printf("cmd[%s]\n", cmd.c_str());

        if(run_cmd_and_get_res(cmd.c_str(), result) != 0) {
            LogN(TAG, "read[%s] failed\n", m_temperature_path.c_str());
        } else {
            LogN(TAG, "read[%s] temperature[%s]\n", m_temperature_path.c_str(), result.c_str());
        }
        try {
            m_collect_data.temperature = std::stof(result) / 1000.0f;
        } catch (...) {
            m_collect_data.temperature = 0.0f;
        }

        cmd.clear();
        result.clear();
        cmd.append("cat ").append(m_humidity_path);
        if(run_cmd_and_get_res(cmd.c_str(), result) != 0) {
            LogN(TAG, "read[%s] failed\n", m_humidity_path.c_str());
        } else {
            LogN(TAG, "read[%s] humidity[%s]\n", m_humidity_path.c_str(), result.c_str());
        }
        try {
            m_collect_data.humidity = std::stof(result) / 1000.0f;
        } catch (...) {
            m_collect_data.humidity = 0.0f;
        }

        m_collect_data.sensorName = m_sensor_name;
        m_collect_data.dewPoint = 0.0f;
        LogN(TAG, "IIC temperature[%.1f]°C Humidity[%.1f]%%RH Dew_Point[%.1f]°C\n",
            m_collect_data.temperature, m_collect_data.humidity, m_collect_data.dewPoint);
    }

    return 0;

}

s32 SensorInfo::RunReadTemper() {
    unsigned char gpio = MODULE_6;
    bool is_power_on = false;
    s32 ret = PowerGet(POWER_DEV_PATH, gpio);
    if(ret == 0) {
        LogN(TAG, "temp_humidity_sensor is [%s]\n", gpio == 1? "power on": "power off");
        is_power_on = (gpio == 1)? true: false;
    } else {
        LogN(TAG, "RunReadTemper PowerGet error\n");
    }

    if(is_power_on) {
        OSA3LSensor sensor(m_params.temperature.device.c_str(), m_params.temperature.baudrate,
            m_params.temperature.addr, m_params.temperature.parity);
        // 打开串口
        if (sensor.Open() < 0) {
            LogN(TAG, "failed to open sensor[%s]\n", TEMP_HUMIDITY_SENSOR_DEVICE);
            return -1;
        }
        // 读取温度、湿度、露点温度
        OSASensorData data;
        for (int i = 0; i < 3; i++) {
            if (sensor.ReadAll(data) == 0) {
                LogN(TAG, "Com temperature[%.1f]°C Humidity[%.1f]%%RH Dew_Point[%.1f]°C\n", data.temperature, data.humidity, data.dew_point);
                printf("Temperature: %.1f°C\n", data.temperature);
                printf("Humidity: %.1f%%RH\n", data.humidity);
                printf("Dew Point: %.1f°C\n", data.dew_point);
                m_collect_data.sensorName = m_sensor_name;
                m_collect_data.temperature = data.temperature;
                m_collect_data.humidity = data.humidity;
                m_collect_data.dewPoint = data.dew_point;
                break;
            } else {
                LogN(TAG, "failed to read temperature sensor data\n");
                sleep(2);  // 每隔 2 秒读取一次
            }
        }
        // 关闭传感器
        sensor.Close();
        return 1;
    }
    return 0;
}

s32 SensorInfo::RunReadGPS() {
    char response[256] = {0};
    if(m_cell_info.imei == "") {
        int n = do_query("{\"req\":\"cell_info\"}", response, sizeof(response), 30000);
        if (n > 0) {
            LogN(TAG, "recv cell_info[%s]\n", response);
            JsonObject recv_json(response);
            JsonGpsCellInterface register_interface(m_msg_handle, "cell_info");
            register_interface.decodeAndGet(recv_json, m_cell_info);
            LogN(TAG, "imei[%s] ccid[%s]\n", m_cell_info.imei.c_str(), m_cell_info.ccid.c_str());
        } else {
            LogN(TAG, "request imei failed\n");
        }
    }
    //m_collect_data.imei = m_cell_info.imei;
    m_collect_data.imei = m_dev_name;//注意这不是bug，imei必须是设备名

    memset(response, 0x00, sizeof(response));
    for (int i = 0; i < 3; i++) {
        int n = do_query("{\"req\":\"gps_info\"}", response, sizeof(response), 30000);
        if (n > 0) {
            GpsData gps_data = {};
            LogN(TAG, "gps_info[%s]\n", response);
            JsonObject recv_json(response);
            JsonGpsInfoInterface register_interface(m_msg_handle, "gps_info");
            register_interface.decodeAndGet(recv_json, gps_data);
            LogN(TAG, "gps_fixed[%d] lat_dir[%s] lat_int[%d] lat_float[%f]\n",
                gps_data.gps_fixed, gps_data.lat_dir.c_str(), gps_data.lat_int, gps_data.lat_float);
            m_collect_data.lat_dir = gps_data.lat_dir == "N"? 1: 0;
            m_collect_data.latitude = gps_data.lat_int;
            m_collect_data.latitude_f = gps_data.lat_float;
            m_collect_data.long_dir = gps_data.lon_dir == "E"? 1: 0;
            m_collect_data.longitude = gps_data.lon_int;
            m_collect_data.longitude_f = gps_data.lon_float;
            break;
        } else {
            LogN(TAG, "request gps_info failed\n");
            sleep(2);  // 每隔 2 秒读取一次
        }
    }
    return 0;
}

s32 SensorInfo::RunReadLight() {
    unsigned char gpio = MODULE_2;
    bool is_power_on = false;
    s32 ret = PowerGet(POWER_DEV_PATH, gpio);
    if(ret == 0) {
        LogN(TAG, "[%s] is [%s]\n", LIGHT_SENSOR_DEVICE, gpio == 1? "power on": "power off");
        is_power_on = (gpio == 1)? true: false;
    } else {
        LogN(TAG, "RunReadLight, PowerGet error\n");
    }

    if(is_power_on) {
        m_collect_data.luxSta = 1;
        LightSensor sensor(m_params.light.device, m_params.light.baudrate, m_params.light.addr, m_params.light.parity,200000);
        if (sensor.Open() < 0) {
            LogN(TAG, "failed to open [%s] controller\n", LIGHT_SENSOR_DEVICE);
            return -1;
        }
        for (int i = 0; i < 3; i++) {
            int lux = 0;
            if (sensor.ReadIlluminance(lux) == 0) {
                LogN(TAG, "light[%d]Lux\n", lux);
                m_collect_data.lux = lux;
                break;
            } else {
                LogN(TAG, "failed to read light\n");
            }
            sleep(2);
        }
        sensor.Close();
    }

    return 0;
}

s32 SensorInfo::RunReadBattery() {
    RemoteController controller(m_params.battery.device, m_params.battery.baudrate,
        m_params.battery.addr, m_params.battery.parity);
    if (controller.Open() < 0) {
        LogN(TAG, "failed to open [%s] controller\n", BATTERY_DEVICE);
        return -1;
    }

    // 方式一：只读取剩余电量百分比
    int percent = 0;

    for (int i = 0; i < 3; i++) {
        if (controller.ReadBatteryPercent(percent) == 0) {
            LogN(TAG, "battery[%d]%%\n", percent);
            m_collect_data.soc = percent;
            break;
        } else {
            LogN(TAG, "failed to read battery percent\n");
            sleep(2);
        }
    }

    controller.Close();

    //相机状态
    unsigned char gpio = MODULE_1;
    s32 ret = PowerGet(POWER_DEV_PATH, gpio);
    if(ret == 0) {
        m_collect_data.camSta = (gpio == 1)? 1: 0;
    } else {
        m_collect_data.camSta = 0;
    }

    return 0;
}

s32 SensorInfo::RunReport() {
    m_collect_data.altitude_valid = false;
    ThreadNtrip* ntrip = ThreadNtrip::GetInstance();
    NtripStatus status;
    if(ntrip && ntrip->GetFixedStatus(status)) {
        m_collect_data.altitude_m = status.alt;
        m_collect_data.altitude_valid = true;
    }

    char json_buffer[1024] = {0};
    JsonObject recv_json;
    if(m_is_first_start) {
        m_is_first_start = false;
        MqttManager* mqtt_manager = MqttManager::GetInstance();
        void* mqtt_obj = mqtt_manager->RegisterMqttObject();
        JsonSensorDataInterface sensor_interface(mqtt_obj, "sensor_data_update");
        sensor_interface.encodeCmdReqManual(json_buffer, sizeof(json_buffer), m_collect_data);
        JsonObject send_json(json_buffer);
        std::string topic = m_req_prefix + m_dev_name;
        s32 ret = mqtt_manager->SendJsonRaw(mqtt_obj, topic, send_json, json_buffer, strlen(json_buffer));
        ret = mqtt_manager->Recv(mqtt_obj, recv_json, 1000);
        if(ret <= 0) {
            LogN(TAG, "sensor_data_update not reply\n");
        }
        mqtt_manager->UnRegisterMqttObject(mqtt_obj);
    } else {
        JsonSensorDataInterface sensor_interface(m_msg_handle, "get_sensor_data");
        sensor_interface.encodeCmdReqManual(json_buffer, sizeof(json_buffer), m_collect_data);
        JsonObject send_json(json_buffer);
        MqttManager* mqtt_manager = MqttManager::GetInstance();
        std::string topic = m_res_prefix + m_dev_name;
        s32 ret = mqtt_manager->SendJsonRaw(topic, send_json, json_buffer, strlen(json_buffer));

    }

    return 0;
}









