
#include <iostream>
#include <stdio.h>
#include <string.h>
#include "basic/auto_thread.h"
#include "app_msg/app_msg_transpond.h"
#include "business/heartbeat.h"
#include "business/logger_manager.h"
#include "business/module_manage.h"
#include "business/step_manage.h"
#include "business/ntrip_manage.h"
#include "business/json_msg.h"
#include "business/debug_cmd.h"
#include "config/config.h"
#include "basic/common_utils.h"

#undef TAG
#define TAG "main:"


void HardwareInit() {
    // OUT9 默认关闭，由 fan 命令控制。
    if (PowerCtrl(NTRIP_POWER_DEV, 0, 9) < 0) {
        LogN_R(TAG, "OUT9 power off failed\n");
    }

    BY48Ctrl* by48_step_ctrl = BY48Ctrl::GetInstance();
    by48_step_ctrl->PowerOnInit();

    DeviceConfig g_params;
    Config* config = Config::GetInstance();
    config->getConfig(g_params);
    if(g_params.debug.enable) {
        s32 ret = PowerCtrl(ETH_POWER_DEV_PATH, 1, MODULE_ETH_0 + g_params.debug.port);
        if (ret >= 0) {
            EthPowerOn2(g_params.debug.port, 5);
            LogN_Y(TAG, "debug eth[%d] sta[%d] success\n", MODULE_ETH_0 + g_params.debug.port - 1, 1);
        } else {
            LogN_Y(TAG, "debug eth[%d] sta[%d] failed\n", MODULE_ETH_0 + g_params.debug.port - 1, 1);
        }
    } else {
        EthPowerOff(g_params.debug.port);//挂IP
        s32 ret = PowerCtrl(ETH_POWER_DEV_PATH, 0, MODULE_ETH_0 + g_params.debug.port);
        if (ret >= 0) {
            LogN_Y(TAG, "debug on eth[%d] sta[%d] success\n", MODULE_ETH_0 + g_params.debug.port - 1, 0);
        } else {
            LogN_Y(TAG, "debug on eth[%d] sta[%d] failed\n", MODULE_ETH_0 + g_params.debug.port - 1, 0);
        }
    }

    //上电4个网口默认下电
    for(int i = 0; i < 4; i++) {
        if(g_params.debug.enable) {
            if(i == g_params.debug.port) {
                continue;
            }
        }
        EthPowerOff(i);
        unsigned char gpio = MODULE_ETH_0 + i;
        s32 ret = PowerCtrl(ETH_POWER_DEV_PATH, 0, gpio);
        if (ret >= 0) {
            LogN_Y(TAG, "power on eth[%d] sta[%d] success\n", MODULE_ETH_0 + i - 1, 0);
        } else {
            LogN_Y(TAG, "power on eth[%d] sta[%d] failed\n", MODULE_ETH_0 + i - 1, 0);
        }
    }
    LogN_Y(TAG, "hardware init finished\n");
}


/**
 * @brief 检测 wirelessDCM 进程是否在运行
 * @return true 进程已在运行，false 进程未运行
 */
bool CheckWirelessDCMRunning(int max_retry = 3, int retry_interval = 5000) {
    for (int i = 0; i < max_retry; i++) {
        // 执行 ps 命令并过滤 wirelessDCM
        FILE* pipe = popen("ps -e | grep wirelessDCM | grep -v grep", "r");
        if (!pipe) {
            LogN_Y(TAG, "Failed to execute ps command\n");
            return false;
        }
        char buffer[256];
        bool found = false;
        if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            // 找到了 wirelessDCM 进程
            found = true;
        }
        pclose(pipe);
        
        if (found) {
            LogN_Y(TAG, "wirelessDCM process is running\n");
            return true;
        }
        
        // 进程未运行
        if (i < max_retry - 1) {
            LogN_Y(TAG, "wirelessDCM not running, retry %d/%d after %d milliseconds\n", 
                   i + 1, max_retry, retry_interval);
            SleepMSec(retry_interval);
        } else {
            LogN_Y(TAG, "wirelessDCM not running after %d retries\n", max_retry);
        }
    }
    
    return false;
}

class ThreadObjectMqtt : public ThreadObjectMqttTranspond {
public:
    ThreadObjectMqtt(ThreadArgc argc, u32 max_abnormal_cycle, const s8* thread_name, bool monitor_flag, int type)
        : ThreadObjectMqttTranspond(argc, max_abnormal_cycle, thread_name, monitor_flag) {
        mType = type;  // 在构造函数体内赋值
    };
    s32 Run(void* argc) {
        MqttManager* mqtt_manager = MqttManager::GetInstance();
        //MqttRemoteLinkManager* mqtt_remote = MqttRemoteLinkManager::GetInstance();
        //不同App主题订阅需要修改
        std::vector<std::string> subscribe_topics = {
            "v1/devices/me/rpc/response/#",
            "v1/devices/me/rpc/request/#"
        };
        mqtt_manager->AddSubscribeTopic(subscribe_topics);

        std::vector<std::string> activeFrame_topics = {
                "v1/devices/me/rpc/request/#",//主动帧
        };
        mqtt_manager->RegisterExtActiveFrameTopic(activeFrame_topics);

        char mac[13] = {0};
        char mqtt_id[32] = {0};
        if (GetMacAddress("usb0", mac) == 0) {
            // 输出格式: E04E7A1B202D
            snprintf(mqtt_id, sizeof(mqtt_id), "%s_%s", APP_NAME, mac);
            LogN(TAG, "mqtt_id[%s]\n", mqtt_id);
        } else {
            // 如果获取 MAC 失败，用 APP_NAME + 时间戳或随机数作为后备
            snprintf(mqtt_id, sizeof(mqtt_id), "%s_%ld", APP_NAME, time(NULL));
            LogN(TAG, "failed to get usb0 MAC, mqtt_id[%s]\n", mqtt_id);
        }

        if(mType == 1) {
            mqtt_manager->Connect(mqtt_id, MqttManager::MyMessageCallback, BROKER_IP, nullptr);
        } else {
            DeviceConfig g_params;
            Config* config = Config::GetInstance();
            config->getConfig(g_params);
            LogN(TAG, "mqtt ip[%s] port[%d]\n", g_params.mqtt.ip.c_str(), g_params.mqtt.port);
            //LogN(TAG, "mqtt name[%s] pd[%s]\n", g_params.mqtt.username.c_str(), g_params.mqtt.password.c_str());
            mqtt_manager->SetClientIdUserNamePassword(g_params.mqtt.username.c_str(), g_params.mqtt.password.c_str());
            mqtt_manager->Connect(mqtt_id, MqttManager::MyMessageCallback, g_params.mqtt.ip.c_str(), nullptr);
        }

        while (true) {
            Clear();
            mqtt_manager->MqttRecvAndTranspond();
        }
        return 0;
    };

private:
    int mType;  // 1：表示本机MQTT，2：表示云端MQTT
};

void printHelp() {
    std::cout <<
        "选项:\n"
        "  -h, --help       显示本帮助信息并退出\n"
        "  -v, --version    显示当前版本号并退出\n"
        "\n"
        "示例:\n"
        "  sensorBridge    # 默认启动\n"
        "  sensorBridge -v\n";
}

int main(int argc, char *argv[]) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-v" || arg == "--version") {
            std::cout << APP_NAME << " version " << VERSION << "\n";
            return 0;                       // 打印完版本直接退出
        } else if (arg == "-h" || arg == "--help") {
            printHelp();
            return 0;                       // 打印完帮助直接退出
        } else if (!arg.empty() && arg[0] == '-' && arg != "-") {
            // 未知选项：报错并提示看帮助，不要静默吞掉
            std::cerr << "未知选项: " << arg << "\n"
                      << "使用 '" << APP_NAME << " -h' 查看用法。\n";
            return 2;                       // 非零退出码，方便脚本判断失败
        } else {
        }
    }

    ThreadManager tm;
    ThreadObjectLogger* thread = new ThreadObjectLogger((void*)"/data/app/sensorBridge/log/", 1000, "Log", true);
    tm.CreateThreadObject(thread);

    //硬件初始化
    HardwareInit();

       //CORS / RTK 差分（配置里 enable=false 时线程只空转，不影响其它功能）
    ThreadNtrip* thread_ntrip = new ThreadNtrip(nullptr, 120, "ntrip", true);
    tm.CreateThreadObject(thread_ntrip);

    //1: 表示本地MQTT，2: 表示云端MQTT
    ThreadObjectMqtt* thread0 = new ThreadObjectMqtt(nullptr, 10, "Mqtt", true, 2);
    tm.CreateThreadObject(thread0);

    //整个app阻塞在此，等待mqtt连接成功
    MqttManager* mqtt_manager = MqttManager::GetInstance();
    mqtt_manager->ConnectedWait();

    void* mqtt_obj = mqtt_manager->RegisterMqttObject(true);
    LogN(TAG, "[%s] is startup\n", VERSION);

    CheckWirelessDCMRunning();

    ThreadModuleManage* thread_mo = new ThreadModuleManage(nullptr, 120, "module", true);
    tm.CreateThreadObject(thread_mo);

    // 移到cat1模组
    // SleepMSec(2000);//稍等2秒，让模块获得ICCI
    // ThreadHeartBeat* thread_hb = new ThreadHeartBeat(nullptr, 120, "heart_beart", true);
    // tm.CreateThreadObject(thread_hb);

    ThreadStepManage* thread_step = new ThreadStepManage(nullptr, 120, "step_device", true);
    tm.CreateThreadObject(thread_step);

    // 移到cat1模组
    // ThreadDebugObject* thread_debug = new ThreadDebugObject(nullptr, 120, "debug", true);
    // tm.CreateThreadObject(thread_debug);
    
    MqttFrame recv_frame;
    while (true) {
        if (tm.ThreadMonitor() < 0) {
            LogN_R(TAG, "线程监控异常，重启\n");
            LOG_SYNC(TAG);
            exit(-1);
        }

        RtkResult rtk_result;
        ThreadNtrip* ntrip = ThreadNtrip::GetInstance();
        while (ntrip && ntrip->PopRtkResult(rtk_result)) {
            std::string imei, device_name, iccid;
            SensorInfo::GetInstance()->Getvalue(imei, device_name, iccid);

            JsonObject result_json;
            JsonObject result_params;
            result_json.Add("method", "rtk_result");
            result_params.Add("imei", imei);
            result_params.Add("ok", rtk_result.ok ? 1 : 0);
            if (rtk_result.ok) {
                result_params.Add("utc", rtk_result.last_gga.utc);
                result_params.Add("lat", (f64)rtk_result.last_gga.lat);
                result_params.Add("lon", (f64)rtk_result.last_gga.lon);
                result_params.Add("quality", rtk_result.last_gga.quality);
                result_params.Add("sats", rtk_result.last_gga.sats);
                result_params.Add("hdop", (f64)rtk_result.last_gga.hdop);
                result_params.Add("gga_altitude", (f64)rtk_result.gga_altitude);
                result_params.Add("geoid_sep", (f64)rtk_result.geoid_sep);
                result_params.Add("ellipsoid_height", (f64)rtk_result.ellipsoid_height);
                result_params.Add("diff_age", (f64)rtk_result.last_gga.diff_age);
                result_params.Add("station_id", rtk_result.last_gga.station_id);
                result_params.Add("datum_offset", (f64)rtk_result.datum_offset);
                result_params.Add("antenna_to_water", (f64)rtk_result.antenna_to_water);
                result_params.Add("altitude", (f64)rtk_result.altitude);
                result_params.Add("raw", rtk_result.last_gga.sentence);
            } else {
                result_params.AddNull("altitude");
            }
            result_json.Add("params", result_params);

            std::string topic = "v1/devices/me/rpc/response/" + device_name;
            mqtt_manager->Send(mqtt_obj, topic, result_json);
        }

        s32 ret = mqtt_manager->Recv(mqtt_obj, recv_frame, 1000);
        if (ret <= 0) {
            continue;
        }

        AppMsgProc(mqtt_obj, recv_frame);
    }
    
	return 0;
}