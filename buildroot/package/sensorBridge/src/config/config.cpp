



#include "config/config.h"
#include "basic/auto_file.h"
#include "basic/auto_singleton.h"

Config* Config::m_instance = nullptr;

static void saveJson(JsonObject& json_object){
    FileBase::Remove(DEFAULT_CONFIG_PATH);
    FileBase json_file(DEFAULT_CONFIG_PATH, true);
    json_file.Seek(0, FileBase::SEEK_TYPE_BEG);
    json_file.Write(json_object.ToFormattedString().c_str(), json_object.ToFormattedString().length());
}

Config::Config() {
    m_config = {};
    if (FileBase::Exists(DEFAULT_CONFIG_PATH) == false) {
        configDefaultPara();
    }
    loadConfig();
}

Config* Config::GetInstance() {
    if (m_instance == nullptr) {
        m_instance = Singleton<Config>::Instance();
    }
    return m_instance;
}

int Config::configDefaultPara() {
    JsonObject jsonRoot = JsonObject::CreateJsonObjectByJsonFile(DEFAULT_CONFIG_PATH, true);

    //心跳
    JsonObject jsonHeartBeat;
    jsonHeartBeat.Add("heart", 60);
    jsonRoot.Add("heartbeat",jsonHeartBeat);

    //mqtt
    JsonObject jsonMqtt;
    jsonMqtt.Add("ip", "1.94.49.218");
    jsonMqtt.Add("port", 1883);
    jsonMqtt.Add("username", "");
    jsonMqtt.Add("password", "");
    jsonRoot.Add("mqtt",jsonMqtt);

    //stepper duty
    JsonObject jsonDuty;
    jsonDuty.Add("duty(1-100)", 40);
    jsonRoot.Add("stepper",jsonDuty);

    //debug
    JsonObject jsonEth;
    jsonEth.Add("enable", false);
    jsonEth.Add("port", 3);
    jsonRoot.Add("debug_eth",jsonEth);

    //外部电池
    JsonObject jsonBattery;
    jsonBattery.Add("device", "/dev/ttyS1");
    jsonBattery.Add("baudrate", 9600);
    jsonBattery.Add("parity", "N");
    jsonBattery.Add("addr", 0x03);
    jsonRoot.Add("battery",jsonBattery);

    //光照传感器
    JsonObject jsonLight;
    jsonLight.Add("device", "/dev/ttyS2");
    jsonLight.Add("baudrate", 9600);
    jsonLight.Add("parity", "N");
    jsonLight.Add("power", 2);//表示 GPIO2
    jsonLight.Add("addr", 0x04);
    jsonRoot.Add("light",jsonLight);

    //温湿度传感器
    JsonObject jsonTemper;
    jsonTemper.Add("device", "/dev/ttyS3");
    jsonTemper.Add("baudrate", 9600);
    jsonTemper.Add("parity", "N");
    jsonTemper.Add("power", 6);
    jsonTemper.Add("addr", 0x07);
    jsonRoot.Add("temperature ", jsonTemper);

    //风扇
    JsonObject jsonFengsan;
    jsonFengsan.Add("power", 4);
    jsonRoot.Add("fengsan", jsonFengsan);

    //激光
    JsonObject jsonLaser;
    jsonLaser.Add("power", 3);
    jsonRoot.Add("laser", jsonLaser);
    //相机
    JsonObject jsonCamera;
    jsonCamera.Add("power", 1);
    jsonRoot.Add("camera", jsonCamera);

    //加热传感器
    JsonObject jsonHeating;
    jsonHeating.Add("power", 5);
    jsonRoot.Add("heating", jsonHeating);

    saveJson(jsonRoot);
    return 0;
}

int Config::loadConfig() {
    JsonObject jsonRoot = JsonObject::CreateJsonObjectByJsonFile(DEFAULT_CONFIG_PATH, true);
    JsonObject jsonMqtt;
    JsonObject jsonDuty;
    JsonObject jsonEth;
    JsonObject jsonBattery;
    JsonObject jsonLight;
    std::string stringBuffer;
    s32 value;

    //心跳
    JsonObject jsonHeartBeat;
    if(jsonRoot.Get("heartbeat",jsonMqtt)){
        if(jsonMqtt.Get("heart",value)) {
            m_config.heartbeat.interval = value;
        }
    }

    //MQTT
    stringBuffer.clear();
    if(jsonRoot.Get("mqtt",jsonMqtt)){
        if(jsonMqtt.Get("ip",stringBuffer)){
            m_config.mqtt.ip = stringBuffer;
        }
        if(jsonMqtt.Get("port",value)) {
            m_config.mqtt.port = value;
        }
        stringBuffer.clear();
        if(jsonMqtt.Get("username",stringBuffer)){
            m_config.mqtt.username = stringBuffer;
        }
        stringBuffer.clear();
        if(jsonMqtt.Get("password",stringBuffer)){
            m_config.mqtt.password = stringBuffer;
        }
    }

    //StepperDuty
    m_config.duty.value = 40;
    if(jsonRoot.Get("stepper",jsonDuty)){
        if(jsonDuty.Get("duty(1-100)",value)) {
            if(value <= 0) {
                value = 1;
            }
            if(value >= 100) {
                value = 100;
            }
            m_config.duty.value = value;
        }
    }

    //debug_eth
    if(jsonRoot.Get("debug_eth",jsonEth)){
        if(jsonEth.Get("enable",value)){
            m_config.debug.enable = value > 0 ? true : false;
        }
        if(jsonEth.Get("port",value)) {
            m_config.debug.port = value;
        }
    }

    //Battery
    stringBuffer.clear();
    if(jsonRoot.Get("battery",jsonBattery)){
        if(jsonBattery.Get("device",stringBuffer)){
            m_config.battery.device = stringBuffer;
        }
        if(jsonBattery.Get("baudrate",value)) {
            m_config.battery.baudrate = value;
        }
        stringBuffer.clear();
        if(jsonBattery.Get("parity",stringBuffer)){
            m_config.battery.parity = stringBuffer;
        }
        if(jsonBattery.Get("addr",value)) {
            m_config.battery.addr = value;
        }
    }

    //光照传感器
    stringBuffer.clear();
    if(jsonRoot.Get("light",jsonLight)){
        if(jsonLight.Get("device",stringBuffer)){
            m_config.light.device = stringBuffer;
        }
        if(jsonLight.Get("baudrate",value)) {
            m_config.light.baudrate = value;
        }
        stringBuffer.clear();
        if(jsonLight.Get("parity",stringBuffer)){
            m_config.light.parity = stringBuffer;
        }
        if(jsonLight.Get("power",value)) {
            m_config.light.power = value;
        }
        if(jsonLight.Get("addr",value)) {
            m_config.light.addr = value;
        }
    }

    //温湿度传感器
    JsonObject jsonTemper;
    stringBuffer.clear();
    if(jsonRoot.Get("temperature ",jsonTemper)){
        if(jsonTemper.Get("device",stringBuffer)){
            m_config.temperature.device = stringBuffer;
        }
        if(jsonTemper.Get("baudrate",value)) {
            m_config.temperature.baudrate = value;
        }
        stringBuffer.clear();
        if(jsonTemper.Get("parity",stringBuffer)){
            m_config.temperature.parity = stringBuffer;
        }
        if(jsonTemper.Get("power",value)) {
            m_config.temperature.power = value;
        }
        if(jsonTemper.Get("addr",value)) {
            m_config.temperature.addr = value;
        }
    }

    //风扇
    JsonObject jsonFengsan;
    if(jsonRoot.Get("fengsan",jsonFengsan)){
        if(jsonFengsan.Get("power",value)) {
            m_config.fan.power = value;
        }
    }

    //激光
    JsonObject jsonLaser;
    if(jsonRoot.Get("laser",jsonLaser)){
        if(jsonLaser.Get("power",value)) {
            m_config.laser.power = value;
        }
    }

    //相机
    JsonObject jsonCamera;
    if(jsonRoot.Get("camera",jsonCamera)){
        if(jsonCamera.Get("power",value)) {
            m_config.camera.power = value;
        }
    }

    //加热传感器
    JsonObject jsonHeating;
    if(jsonRoot.Get("heating",jsonHeating)){
        if(jsonHeating.Get("power",value)) {
            m_config.heating.power = value;
        }
    }

    return 0;
}

int Config::getConfig(DeviceConfig &config) {
    config = m_config;
    return 0;
}














