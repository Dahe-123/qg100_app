/****************************************************************
Copyright(c) 2021-2025 
文件名称:term_define.h
创建作者:
创建日期:2021/11/6
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _TERM_DEFINE_H_
#define _TERM_DEFINE_H_

/************************************************************************/
/* 终端硬件宏定义                                                        */
/************************************************************************/
#define MAX_SLOT_NUM    2
#define MAX_485_PORT    2

/************************************************************************/
/* 终端软件宏定义                                                        */
/************************************************************************/

/************************************************************************/
/* 终端设备描述符定义                                                     */
/************************************************************************/
#ifdef HW_JZQ_I_22_EN
    #define DEVICE_DES              "JZQ"
#elif HW_IFT_EN
    #define DEVICE_DES              "IFT"
#elif HW_ZB_III_22_EN
    #define DEVICE_DES              "ZB"
#else
    #define DEVICE_DES              "ECU"
#endif

#define NET_CARD_NAME               "FE0"
#define NET_CARD_NAME_1             "FE1"

#define BROKER_IP               "172.17.0.1"
#define LOCAL_IP                "127.0.0.1"
#define CONTAINER_LOCAL_IP      nullptr

/************************************************************************/
/* 终端USB定义                                                        */
/************************************************************************/
#define USB_IF_ACM          1
#define USB_IF_ECM          2
#define USB_IF_HID          3

#define USB_FUNC_MANAGER    0   //管理通道
#define USB_FUNC_REMOTE     1   //远程通信
#define USB_FUNC_PLC        2   //PLC/RF
#define USB_FUNC_485        3   //485
#define USB_FUNC_YX         4   //遥信
#define USB_FUNC_CAN        5   //can
#define USB_FUNC_MBUS       6   //mbus
#define USB_FUNC_CTRL       7   //ctrl
#define USB_FUNC_ANALOG     8   //模拟量
#define USB_FUNC_232        9   //232

/************************************************************************/
/* 终端业务宏定义 698业务                                                 */
/************************************************************************/
#define MAX_SOCKET_BUFFER_SIZE          1024 * 260  //注：台体测试超大文件升级，单帧256K

//台体测试时，同步时间越小越好
#define MAX_METER_NUM                   1024    //最大支持表数量

#define MAX_485_RETRY_TURN              5       //485表最大补抄轮次
#define MAX_PLC_REAL_RETRY_TURN         2       //载波表实时最大补抄轮次
#define MAX_PLC_DAY_RETRY_TURN          3       //载波表日最大补抄轮次


#define MAX_PULSE_OBJECT_NUM            8       //最大支持的脉冲计量对象个数
#define MAX_GROUP_OBJECT_NUM            8       //最大支持的总加组对象个数
#define MAX_RELAY_NUM                   32      //最大支持的继电器个数
#define MAX_TURN_NUM                    24      //最大支持的轮次个数

#define MAX_CB_PLC_RECV_SIZE            220     //下行plc抄表接收数据最大长度
#define MAX_CB_485_RECV_SIZE            500     //下行485抄表接收数据最大长度

#define CAN_TIMEOUT                     9000    //CAN帧超时
#define RS485_TIMEOUT                   6000    //485帧超时
#define RS485_BYTE_TIMEOUT              1000    //字符超时
#define RS485_TASK_TIMEOUT              7000    //485任务超时
#define CAN_TASK_TIMEOUT                10000   //CAN任务超时

#define PLC_TRANS_TIMEOUT               15000   //载波穿透最小时间
#define CCO_CB_TIMEOUT                  65      //
//#ifdef AREA_SPEC_GW_T 
#if defined(AREA_SPEC_GW_T) && !defined(HW_ECU_EN)  //ECU的ccoroute只支持10个
#define CCO_CONCURRENCY_CACHE_NUM       15
#else
#define CCO_CONCURRENCY_CACHE_NUM       10
#endif
#define TASK_CB_TIMEOUT                 (CCO_CB_TIMEOUT + 5)
#define TASK_CONCURRENCY_NUM            (CCO_CONCURRENCY_CACHE_NUM - 1)
/************************************************************************/
/* 终端业务宏定义 配电业务                                                 */
/************************************************************************/

#endif