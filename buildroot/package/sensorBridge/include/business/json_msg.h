


#ifndef _JSON_MSG_H_
#define _JSON_MSG_H_


#include "app_msg/app_msg_transpond.h"


s32 AppMsgProc(void* mqtt_obj, MqttFrame& recv_frame);
s32 JsonMsgProc(void* mqtt_obj, MqttFrame& recv_frame);








#endif