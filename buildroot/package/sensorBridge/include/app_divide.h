/****************************************************************
Copyright(c) 2021-2020 
文件名称:app_divide.h
创建作者:
创建日期:2020/9/7
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _APP_DIVIDE_H_
#define _APP_DIVIDE_H_
#include "system_define.h"
#include "term_define.h"
#include "file_path_define.h"


#define TEMP_PATH               "/tmp/"
#define TEMP_DEV_PATH           TEMP_PATH "dev/"
#define APP_ROOT_PATH           "/usr/local/extapps/"
#define DATA_ROOT_PATH          "/data/app/"
#define UPGRADE_PATH            DATA_ROOT_PATH "download/"
#define UPGRADE_FILE_PATH       UPGRADE_PATH "trans/"
#define UPGRADE_FLAG_PATH       UPGRADE_PATH "flag/"
#define RMOT_UPDATE_PATH        DATA_ROOT_PATH "upgrade/"
#define RMOT_UPDATE_FLAG        UPGRADE_FLAG_PATH "rmot_update"
#define RMOT_UPDATE_FILE        UPGRADE_FILE_PATH "kdupgrade_app.bin"

#define ALL_APP                 "Broadcast"

#if defined(HW_JZQ_I_22_EN) || defined(HW_IFT_EN)
#define MQTT_ASN1_TOPIC_TAIL    ""
#define MQTT_ASN1_APPNAME_PRE   "M-"
#else
#define MQTT_ASN1_TOPIC_TAIL    "/A-XDR"
#define MQTT_ASN1_APPNAME_PRE   ""
#endif

//安全管理
#define SAFETY_APP              "secReinf"
#define SAFETY_NAME             MQTT_ASN1_APPNAME_PRE SAFETY_APP
#define SAFETY_APP_DATA         "/data/app/" SAFETY_APP "/data/"
#define SAFETY_APP_LOG          "/data/app/" SAFETY_APP "/log/"
#define SAFETY_APP_CONFIG       "/data/app/" SAFETY_APP "/config/"
#define SAFETY_FIX_CONFIG       APP_ROOT_PATH SAFETY_APP "/config/"
//安全在线监测
#define SAFETY_MONITOR_APP      "scsMonitor"
#define SAFETY_MONITOR_NAME     MQTT_ASN1_APPNAME_PRE SAFETY_MONITOR_APP
#define SAFETY_MONITOR_APP_DATA "/data/app/" SAFETY_MONITOR_APP "/data/"
#define SAFETY_MONITOR_APP_LOG  "/data/app/" SAFETY_MONITOR_APP "/log/"
//系统管理器
#define OSSYSTEM_APP            "smiOS"
#define OSSYSTEM_NAME           "M-" OSSYSTEM_APP
#define OSSYSTEM_APP_DATA       "/data/app/" OSSYSTEM_APP "/data/"
#define OSSYSTEM_APP_LOG        "/data/app/" OSSYSTEM_APP "/log/"
#define OSSYSTEM_APP_CONFIG     "/data/app/" OSSYSTEM_APP "/config/"
#define OSSYSTEM_FIX_CONFIG     APP_ROOT_PATH OSSYSTEM_APP "/config/"
//模组管理器
#define MODULE_APP              "mapManager"
#define MODULE_NAME             MQTT_ASN1_APPNAME_PRE MODULE_APP
#define MODULE_APP_DATA         "/data/app/" MODULE_APP "/data/"
#define MODULE_APP_LOG          "/data/app/" MODULE_APP "/log/"
//无线远程拨号管理
#define WIRELESS_APP            "wirelessDCM"
#define WIRELESS_NAME           MQTT_ASN1_APPNAME_PRE WIRELESS_APP
#define WIRELESS_APP_DATA       "/data/app/" WIRELESS_APP "/data/"
#define WIRELESS_APP_LOG        "/data/app/" WIRELESS_APP "/log/"
#define WIRELESS_APP_CONFIG     "/data/app/" WIRELESS_APP "/config/"
#define WIRELESS_FIX_CONFIG     APP_ROOT_PATH WIRELESS_APP "/config/"
//交采
#define AC_APP                  "acMeter"
#define AC_NAME                 MQTT_ASN1_APPNAME_PRE AC_APP
#define AC_APP_DATA             "/data/app/" AC_APP "/data/"
#ifdef HW_IFT_EN
#define AC_APP_LOG              "/log/app/" AC_APP "/"
#else
#define AC_APP_LOG              "/data/app/" AC_APP "/log/"
#endif
//遥信脉冲采样
#define YM_APP                  "rspSample"
#define YM_NAME                 MQTT_ASN1_APPNAME_PRE YM_APP
#define YM_APP_DATA             "/data/app/" YM_APP "/data/"
#define YM_APP_LOG              "/data/app/" YM_APP "/log/"
#define YM_APP_CONFIG           "/data/app/" YM_APP "/config/"
//数据中心
#if defined(HW_JZQ_I_22_EN) || defined(HW_IFT_EN)
#define DBA_APP                 "dbCenter"
#else
#define DBA_APP                 "dataCenter"
#endif

#define DBA_NAME                 MQTT_ASN1_APPNAME_PRE DBA_APP
#define DBA_APP_DATA            "/data/app/" DBA_APP "/data/"
#define DBA_APP_LOG             "/data/app/" DBA_APP "/log/"
#define DBA_APP_CONFIG          "/data/app/" DBA_APP "/config/"
#define DBA_FIX_CONFIG          APP_ROOT_PATH DBA_APP "/config/"
#define DBA_TMP_DATA            TEMP_PATH    DBA_APP "/"
//本地抄表模块管理
#define LOCAL_APP               "ccoRouter"
#define LOCAL_NAME              MQTT_ASN1_APPNAME_PRE LOCAL_APP
#define LOCAL_APP_DATA          "/data/app/" LOCAL_APP "/data/"
#define LOCAL_APP_LOG           "/data/app/" LOCAL_APP "/log/"
#define LOCAL_APP_CONFIG        "/data/app/" LOCAL_APP "/config/"
//串口管理
#define UART_APP                "uartManager"
#define UART_NAME               MQTT_ASN1_APPNAME_PRE UART_APP
#define UART_APP_DATA           "/data/app/" UART_APP "/data/"
#define UART_APP_CONFIG         "/data/app/" UART_APP "/config/"
#define UART_APP_LOG            "/data/app/" UART_APP "/log/"
#define UART_FIX_CONFIG         APP_ROOT_PATH UART_APP "/config/"
#define UART_TMP_DATA           TEMP_PATH UART_APP "/"
//蓝牙管理
#define BLUETOOTH_APP           "btManager"
#define BLUETOOTH_NAME          MQTT_ASN1_APPNAME_PRE BLUETOOTH_APP
#define BLUETOOTH_APP_DATA      "/data/app/" BLUETOOTH_APP "/data/"
#define BLUETOOTH_APP_LOG       "/data/app/" BLUETOOTH_APP "/log/"
//物联管理
#define IOT_MANAGER_APP         "iotManager"
#define IOT_MANAGER_NAME        MQTT_ASN1_APPNAME_PRE IOT_MANAGER_APP
#define IOT_MANAGER_APP_DATA    "/data/app/" IOT_MANAGER_APP "/data/"
#define IOT_MANAGER_APP_LOG     "/data/app/" IOT_MANAGER_APP "/log/"
//低压集抄
#define DYJC_APP                "puAmr"
#define DYJC_NAME               MQTT_ASN1_APPNAME_PRE DYJC_APP
#define DYJC_APP_DATA           "/data/app/" DYJC_APP "/data/"
#ifdef HW_IFT_EN
#define DYJC_APP_LOG            "/log/app/" DYJC_APP "/"
#else
#define DYJC_APP_LOG            "/data/app/" DYJC_APP "/log/"
#endif
#define DYJC_APP_CONFIG         "/data/app/" DYJC_APP "/config/"
#define DYJC_FIX_CONFIG         APP_ROOT_PATH DYJC_APP "/config/"
#define DYJC_TMP_DATA           TEMP_PATH   DYJC_APP "/"
//专变
#define ZB_APP                  "stAmr"
#define ZB_NAME                 MQTT_ASN1_APPNAME_PRE ZB_APP
#define ZB_APP_DATA             "/data/app/" ZB_APP "/data/"
#define ZB_APP_LOG              "/data/app/" ZB_APP "/log/"
#define ZB_APP_CONFIG           "/data/app/" ZB_APP "/config/"
#define ZB_FIX_CONFIG           APP_ROOT_PATH ZB_APP "/config/"
#define ZB_TMP_DATA             TEMP_PATH   ZB_APP "/"
//采集任务调度管理
#define COLL_SCHED_APP          "taskManager"
#define COLL_SCHED_NAME         MQTT_ASN1_APPNAME_PRE COLL_SCHED_APP
#define COLL_SCHED_APP_DATA     "/data/app/" COLL_SCHED_APP "/data/"
#ifdef HW_IFT_EN
#define COLL_SCHED_APP_LOG      "/log/app/" COLL_SCHED_APP "/"
#else
#define COLL_SCHED_APP_LOG      "/data/app/" COLL_SCHED_APP "/log/"
#endif
#define COLL_SCHED_APP_CONFIG   "/data/app/" COLL_SCHED_APP "/config/"
#define COLL_SCHED_FIX_CONFIG   APP_ROOT_PATH COLL_SCHED_APP "/config/"
#define COLL_SCHED_TMP_DATA     TEMP_PATH   COLL_SCHED_APP "/"
//回路监测
#define LOOP_APP                "lcMonitor"
#define LOOP_NAME               MQTT_ASN1_APPNAME_PRE LOOP_APP
#define LOOP_APP_DATA           "/data/app/" LOOP_APP "/data/"
#define LOOP_APP_LOG            "/data/app/" LOOP_APP "/log/"
//台区状态管理
#define COURTS_STAT_APP         "pdsManager"
#define COURTS_NAME             MQTT_ASN1_APPNAME_PRE COURTS_STAT_APP
#define COURTS_STAT_APP_DATA    "/data/app/" COURTS_STAT_APP "/data/"
#define COURTS_STAT_APP_LOG     "/data/app/" COURTS_STAT_APP "/log/"
//电能质量分析
#define QUALITY_ANALY_APP       "pqAnalyzer"
#define QUALITY_ANALY_NAME      MQTT_ASN1_APPNAME_PRE QUALITY_ANALY_APP
#define QUALITY_ANALY_APP_DATA  "/data/app/" QUALITY_ANALY_APP "/data/"
#define QUALITY_ANALY_APP_LOG   "/data/app/" QUALITY_ANALY_APP "/log/"
//电动汽车有序充电
#define YXCD_APP                "ocAmr"
#define YXCD_NAME               MQTT_ASN1_APPNAME_PRE YXCD_APP
#define YXCD_APP_DATA           "/data/app/" YXCD_APP "/data/"
#define YXCD_APP_LOG            "/data/app/" YXCD_APP "/log/"
//分布式能源管理
#define NYGL_APP                "demAmr"
#define NYGL_NAME               MQTT_ASN1_APPNAME_PRE NYGL_APP
#define NYGL_APP_DATA           "/data/app/" NYGL_APP "/data/"
#define NYGL_APP_LOG            "/data/app/" NYGL_APP "/log/"
//企业能效管理
#define NXGL_APP                "eeemAmr"
#define NXGL_NAME               MQTT_ASN1_APPNAME_PRE NXGL_APP
#define NXGL_APP_DATA           "/data/app/" NXGL_APP "/data/"
#define NXGL_APP_LOG            "/data/app/" NXGL_APP "/log/"
//台区智能监测
#define COURTS_MONITOR_APP      "pdAmr"
#define COURTS_MONITOR_NAME     MQTT_ASN1_APPNAME_PRE COURTS_MONITOR_APP
#define COURTS_MONITOR_APP_DATA "/data/app/" COURTS_MONITOR_APP "/data/"
#define COURTS_MONITOR_APP_LOG  "/data/app/" COURTS_MONITOR_APP "/log/"
//显示
#define DISPLAY_APP             "desktopGui"
#ifdef HW_SCU_EN
#define DISPLAY_NAME            "M-" DISPLAY_APP
#else
#define DISPLAY_NAME            MQTT_ASN1_APPNAME_PRE DISPLAY_APP
#endif
#define DISPLAY_APP_DATA        "/data/app/" DISPLAY_APP "/data/"
#define DISPLAY_APP_LOG         "/data/app/" DISPLAY_APP "/log/"
#define DISPLAY_APP_CONFIG      "/data/app/" DISPLAY_APP "/config/"
#define DISPLAY_APP_FIX_CONFIG  APP_ROOT_PATH DISPLAY_APP "/config/"
#define DISPLAY_APP_LOG         "/data/app/" DISPLAY_APP "/log/"
#define DISPLAY_TMP_DATA        TEMP_PATH   DISPLAY_APP "/"

//示例APP
#define EXAMPLE_APP             "example"
#define TEXAMPLE_APP_DATA       "/data/app/" EXAMPLE_APP "/data/"
#define EXAMPLE_APP_LOG         "/data/app/" EXAMPLE_APP "/log/"

//测试APP
#define TEST_APP                "test"
#define TEST_APP_DATA           "/data/app/" TEST_APP "/data/"
#define TEST_APP_LOG            "/data/app/" TEST_APP "/log/"

#define MONITOR_APP             "termMonitor"
#define MONITOR_NAME            MQTT_ASN1_APPNAME_PRE MONITOR_APP
#define MONITOR_APP_DATA        "/data/app/" MONITOR_APP "/data/"
#define MONITOR_APP_LOG         "/data/app/" MONITOR_APP "/log/"

#ifdef HW_IFT_EN
//调度管理APP
#define COMSCHEDULER            "M-comScheduler"
#define CCO_ROUTER_IID          "/0003"
#define UART_MANAGER_IID        "/0009"
#define BT_MANAGER_IID          "/000A"
#define DEV_MODEL_JSON          "IFT"
#define DEV_PORT_JSON          "0"
#define DEV_ADDR_JSON          "0"
#endif

/***********************青岛****************************/
#define MQTTTRDATA_APP          "mqttTrData"
#define MQTTTRDATA_APP_DATA     "/data/app/" MQTTTRDATA_APP "/data/"
#define MQTTTRDATA_APP_LOG      "/data/app/" MQTTTRDATA_APP "/log/"

/****************************************************************************
APP版本号定义
每个APP有内部版本号及发布注册版本号
内部版本号       程序变动就要更新
发布注册版本号   注册给系统的版本号和对外展示的版本号，只有对外正式发布才更新
****************************************************************************/
#define RELEASE_VERSION_CODE    "RELEASE_VERSION_CODE : "
#define RELEASE_VERSION_DATE    "RELEASE_VERSION_DATE : "

#define INSIDE_VERSION_CODE    "INSIDE_VERSION_CODE : "
#define INSIDE_VERSION_DATE    "INSIDE_VERSION_DATE : "

//lib库的版本号
//基础库
#define BASIC_INSIDE_VERSION        "001"
#define BASIC_INSIDE_DATE           "2025-07-01 00:00:00"
#define BASIC_RELEASE_VERSION       "001"
#define BASIC_RELEASE_DATE          "2025-07-01 00:00:00"
//oop库
#define OOP_INSIDE_VERSION          "001"
#define OOP_INSIDE_DATE             "2025-07-01 00:00:00"
#define OOP_RELEASE_VERSION         "001"
#define OOP_RELEASE_DATE            "2025-07-01 00:00:00"
//模组消息库
#define MODULEMSG_INSIDE_VERSION    "001"
#define MODULEMSG_INSIDE_DATE       "2025-07-01 00:00:00"
#define MODULEMSG_RELEASE_VERSION   "001"
#define MODULEMSG_RELEASE_DATE      "2025-07-01 00:00:00"
//app消息库
#define APPMSG_INSIDE_VERSION       "001"
#define APPMSG_INSIDE_DATE          "2025-07-01 00:00:00"
#define APPMSG_RELEASE_VERSION      "001"
#define APPMSG_RELEASE_DATE         "2025-07-01 00:00:00"
//接口库
#define INTERFACE_INSIDE_VERSION    "001"
#define INTERFACE_INSIDE_DATE       "2025-07-01 00:00:00"
#define INTERFACE_RELEASE_VERSION   "001"
#define INTERFACE_RELEASE_DATE      "2025-07-01 00:00:00"
//698规约库
#define PROT698_INSIDE_VERSION      "001"
#define PROT698_INSIDE_DATE         "2025-07-01 00:00:00"
#define PROT698_RELEASE_VERSION     "001"
#define PROT698_RELEASE_DATE        "2025-07-01 00:00:00"
//抄表规约库
#define PROTCB_INSIDE_VERSION       "001"
#define PROTCB_INSIDE_DATE          "2025-07-01 00:00:00"
#define PROTCB_RELEASE_VERSION      "001"
#define PROTCB_RELEASE_DATE         "2025-07-01 00:00:00"
//业务库
#define BUSINESS_INSIDE_VERSION     "001"
#define BUSINESS_INSIDE_DATE        "2025-07-01 00:00:00"
#define BUSINESS_RELEASE_VERSION    "001"
#define BUSINESS_RELEASE_DATE       "2025-07-01 00:00:00"
//显示库
#define DISPLAY_INSIDE_VERSION      "001"
#define DISPLAY_INSIDE_DATE         "2025-07-01 00:00:00"
#define DISPLAY_RELEASE_VERSION     "001"
#define DISPLAY_RELEASE_DATE        "2025-07-01 00:00:00"

//APP的版本号
//示例APP
#define TEST_INSIDE_VERSION         "001"
#define TEST_INSIDE_DATE            "2025-07-01 00:00:00"
#define TEST_RELEASE_VERSION        "001"
#define TEST_RELEASE_DATE           "2025-07-01 00:00:00"
//安全管理
#define SAFETY_INSIDE_VERSION       "001"
#define SAFETY_INSIDE_DATE          "2025-07-01 00:00:00"
#define SAFETY_RELEASE_VERSION      "001"
#define SAFETY_RELEASE_DATE         "2025-07-01 00:00:00"
//安全在线监测
#define SAFE_MONITOR_INSIDE_VERSION     "001"
#define SAFE_MONITOR_INSIDE_DATE        "2025-07-01 00:00:00"
#define SAFE_MONITOR_RELEASE_VERSION    "001"
#define SAFE_MONITOR_RELEASE_DATE       "2025-07-01 00:00:00"
//系统管理
#define OSSYSTEM_INSIDE_VERSION     "001"
#define OSSYSTEM_INSIDE_DATE        "2025-07-01 00:00:00"
#define OSSYSTEM_RELEASE_VERSION    "001"
#define OSSYSTEM_RELEASE_DATE       "2025-07-01 00:00:00"
//数据中心
#define DBCENTER_INSIDE_VERSION     "001"
#define DBCENTER_INSIDE_DATE        "2025-07-01 00:00:00"
#define DBCENTER_RELEASE_VERSION    "001"
#define DBCENTER_RELEASE_DATE       "2025-07-01 00:00:00"
//本地链路管理
#define CCOROUTER_INSIDE_VERSION    "001"
#define CCOROUTER_INSIDE_DATE       "2025-07-01 00:00:00"
#define CCOROUTER_RELEASE_VERSION   "001"
#define CCOROUTER_RELEASE_DATE      "2025-07-01 00:00:00"
//串口管理
#define UART_INSIDE_VERSION         "001"
#define UART_INSIDE_DATE            "2025-07-01 00:00:00"
#define UART_RELEASE_VERSION        "001"
#define UART_RELEASE_DATE           "2025-07-01 00:00:00"
//模组管理
#define MAP_INSIDE_VERSION          "001"
#define MAP_INSIDE_DATE             "2025-07-01 00:00:00"
#define MAP_RELEASE_VERSION         "001"
#define MAP_RELEASE_DATE            "2025-07-01 00:00:00"
//拨号管理
#define WIRELESS_INSIDE_VERSION     "001"
#define WIRELESS_INSIDE_DATE        "2025-07-01 00:00:00"
#define WIRELESS_RELEASE_VERSION    "001"
#define WIRELESS_RELEASE_DATE       "2025-07-01 00:00:00"
//遥信脉冲管理
#define YM_INSIDE_VERSION           "001"
#define YM_INSIDE_DATE              "2025-07-01 00:00:00"
#define YM_RELEASE_VERSION          "001"
#define YM_RELEASE_DATE             "2025-07-01 00:00:00"
//蓝牙管理
#define BT_INSIDE_VERSION           "001"
#define BT_INSIDE_DATE              "2025-07-01 00:00:00"
#define BT_RELEASE_VERSION          "001"
#define BT_RELEASE_DATE             "2025-07-01 00:00:00"
//显示
#define DISPLAY_INSIDE_VERSION      "001"
#define DISPLAY_INSIDE_DATE         "2025-07-01 00:00:00"
#define DISPLAY_RELEASE_VERSION     "001"
#define DISPLAY_RELEASE_DATE        "2025-07-01 00:00:00"
//交采
#define ACMETER_INSIDE_VERSION      "001"
#define ACMETER_INSIDE_DATE         "2025-07-01 00:00:00"
#define ACMETER_RELEASE_VERSION     "001"
#define ACMETER_RELEASE_DATE        "2025-07-01 00:00:00"
//集抄
#define PUAMR_INSIDE_VERSION        "001"
#define PUAMR_INSIDE_DATE           "2025-07-01 00:00:00"
#define PUAMR_RELEASE_VERSION       "001"
#define PUAMR_RELEASE_DATE          "2025-07-01 00:00:00"
//专变
#define STAMR_INSIDE_VERSION        "001"
#define STAMR_INSIDE_DATE           "2025-07-01 00:00:00"
#define STAMR_RELEASE_VERSION       "001"
#define STAMR_RELEASE_DATE          "2025-07-01 00:00:00"
//采集调度
#define TASKMANAGER_INSIDE_VERSION  "001"
#define TASKMANAGER_INSIDE_DATE     "2025-07-01 00:00:00"
#define TASKMANAGER_RELEASE_VERSION "001"
#define TASKMANAGER_RELEASE_DATE    "2025-07-01 00:00:00"
//回路巡检
#define LCMONITOR_INSIDE_VERSION    "001"
#define LCMONITOR_INSIDE_DATE       "2025-07-01 00:00:00"
#define LCMONITOR_RELEASE_VERSION   "001"
#define LCMONITOR_RELEASE_DATE      "2025-07-01 00:00:00"
//终端监控
#define TERMMONITOR_INSIDE_VERSION  "001"
#define TERMMONITOR_INSIDE_DATE     "2025-07-01 00:00:00"
#define TERMMONITOR_RELEASE_VERSION "001"
#define TERMMONITOR_RELEASE_DATE    "2025-07-01 00:00:00"
//物联管理
#define IOT_MANAGER_INSIDE_VERSION  "001"
#define IOT_MANAGER_INSIDE_DATE     "2025-07-01 00:00:00"
#define IOT_MANAGER_RELEASE_VERSION "001"
#define IOT_MANAGER_RELEASE_DATE    "2025-07-01 00:00:00"

/************青岛地铁******************/
#define MQTTTRDATA_INSIDE_VERSION      "001"
#define MQTTTRDATA_INSIDE_DATE         "2022-03-17 00:00:00"
#define MQTTTRDATA_RELEASE_VERSION     "001"
#define MQTTTRDATA_RELEASE_DATE        "2022-03-17 00:00:00"


#endif //_APP_DIVIDE_H_