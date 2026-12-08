/****************************************************************
Copyright(c) 2021-2020 
文件名称:file_path_define.h
创建作者:
创建日期:2022/06/17
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _FILE_PATH_DEFINE_H_
#define _FILE_PATH_DEFINE_H_
#include "app_divide.h"

//系统 不归属任何APP
//生产序列号文件
#define PRODUCTION_SN_FILE          DATA_ROOT_PATH "factory/factory_sn.txt"
#define VERSION_FILE                "version.json"              //版本文件
#define LOG_INDICATE                DATA_ROOT_PATH "csg_debug"  //打印标记文件
#define RUNNING_CONFIG_FILE         "csg_running_config.json"   //终端运行配置文件
#define TERM_DEFAULT_FILE           "csg_term_default.json"     //终端默认参数
//物联管理
#define SYS_LOG_PATH                "/data/log/"

//系统管理器
#define UPGRADE_ROLLBACK            DATA_ROOT_PATH "upgrade/rollback/request"
#define REDIRECT_PATH               "/tmp/redirect_log.txt"
#define SMI_VERSION_PATH            OSSYSTEM_FIX_CONFIG VERSION_FILE

//安全管理
#define SMI_SECURITY_PATH           TEMP_DEV_PATH "smiSecurity"
#define SMI_SSAL_PATH               TEMP_DEV_PATH "smiSsal"
#define GUARD_LIST_FILE             "guard_list.json"
#define GUARD_LIST_FILE_DATA_PATH   SAFETY_APP_CONFIG GUARD_LIST_FILE
#define GUARD_LIST_FILE_PROG_PATH   SAFETY_FIX_CONFIG GUARD_LIST_FILE

//蓝牙管理
#define BT_CONFIG_FILE              TEMP_PATH BLUETOOTH_APP "/bt_config.txt"

//数据中心
#define DB_DEFAULT_FILE             "db_default.json"
#define DB_CONFIG_FILE_DATA_PATH    DBA_APP_CONFIG DB_DEFAULT_FILE
#define DB_CONFIG_FILE_PROG_PATH    DBA_FIX_CONFIG DB_DEFAULT_FILE

//交采
#define AC_DEFAULT_FILE             "ac_default.json"
#define AC_UDP_LOCAL_PATH           TEMP_DEV_PATH "acmeter"

//串口管理器
#define UART_CONFIG_FILE            "uart_default.json"
#define UART_CONFIG_FILE_DATA_PATH   UART_APP_CONFIG UART_CONFIG_FILE
#define UART_CONFIG_FILE_PROG_PATH   UART_FIX_CONFIG UART_CONFIG_FILE

//无线拨号
#define WIRELESS_CONFIG_FILE        "wireless_default.json"
#define WIRELESS_CONFIG_FILE_DATA_PATH   WIRELESS_APP_CONFIG WIRELESS_CONFIG_FILE
#define WIRELESS_CONFIG_FILE_PROG_PATH   WIRELESS_FIX_CONFIG WIRELESS_CONFIG_FILE

//显示
#define APP_GRAY_FILE               DISPLAY_APP_DATA "gray.txt"         //对比度文件

//采集调度
#define HPLC_INFO_TIMESTAMP_FILE    COLL_SCHED_APP_DATA "hplc_info.txt"   //时间戳记忆文件
#define TASK_SECURITY_UDP_PATH      TEMP_DEV_PATH "tasec"
#define TASK_AC_UDP_PATH            TEMP_DEV_PATH "taac"
#define MIN_COLL_DB_PATH            COLL_SCHED_TMP_DATA  "min_coll.db"

//集抄 专变
#define IP_MAC_FILE                     "ip_mac.txt"
#define AMR_CONFIG_FILE                 "amr_config.json"

#define ENET_REPORT_DATA_FILE           "data_report_4510.db"
#define ENET_REPORT_EVENT_FILE          "event_report_4510.db"

#define REMOTE_REPORT_DATA_FILE         "data_report_4500.db"
#define REMOTE_REPORT_EVENT_FILE        "event_report_4500.db"

#define AMR_AC_UDP_PATH                 TEMP_DEV_PATH "amrac"
#define AMR_SECURITY_UDP_PATH           TEMP_DEV_PATH "amrsec"

#define CONTROL_PRIVATE_FILE_PATH       ZB_APP_DATA "control_private.txt"
#define CONTROL_PRIVATE_FILE_BAK_PATH   ZB_APP_DATA "control_private.txt.bak"

#ifdef HW_JZQ_I_22_EN
#define IP_MAC_ADDR_PATH                DYJC_APP_CONFIG IP_MAC_FILE
#define VERSION_PATH                    DYJC_FIX_CONFIG VERSION_FILE

#define AMR_CONFIG_PATH                 DYJC_APP_CONFIG AMR_CONFIG_FILE

#define TERM_DEFAULT_FILE_DATA_PATH     DYJC_APP_CONFIG "term_default.json"
#define TERM_DEFAULT_FILE_PROG_PATH     DYJC_FIX_CONFIG "term_default.json"

#define APN_SWITCH_PATH                 DYJC_APP_DATA APN_SWITCH_FILE
#define ENET_REPORT_DATA_FILE_PATH      DYJC_APP_DATA ENET_REPORT_DATA_FILE
#define ENET_REPORT_EVENT_FILE_PATH     DYJC_APP_DATA ENET_REPORT_EVENT_FILE
#define REMOTE_REPORT_DATA_FILE_PATH    DYJC_APP_DATA REMOTE_REPORT_DATA_FILE
#define REMOTE_REPORT_EVENT_FILE_PATH   DYJC_APP_DATA REMOTE_REPORT_EVENT_FILE

#elif HW_ZB_III_22_EN
#define IP_MAC_ADDR_PATH                ZB_APP_CONFIG IP_MAC_FILE
#define VERSION_PATH                    ZB_FIX_CONFIG VERSION_FILE

#define AMR_CONFIG_PATH                 ZB_APP_CONFIG AMR_CONFIG_FILE

#define APN_SWITCH_PATH                 ZB_APP_DATA APN_SWITCH_FILE
#define ENET_REPORT_DATA_FILE_PATH      ZB_APP_DATA ENET_REPORT_DATA_FILE
#define ENET_REPORT_EVENT_FILE_PATH     ZB_APP_DATA ENET_REPORT_EVENT_FILE
#define REMOTE_REPORT_DATA_FILE_PATH    ZB_APP_DATA REMOTE_REPORT_DATA_FILE
#define REMOTE_REPORT_EVENT_FILE_PATH   ZB_APP_DATA REMOTE_REPORT_EVENT_FILE
#elif HW_SCU_EN
#define IP_MAC_ADDR_PATH                DYJC_APP_CONFIG IP_MAC_FILE
#define VERSION_PATH                    DYJC_FIX_CONFIG VERSION_FILE

#define AMR_CONFIG_PATH                 DYJC_APP_CONFIG AMR_CONFIG_FILE
#define REPORT_CONFIG_PATH              DYJC_APP_CONFIG REPORT_CONFIG_FILE

#define APN_SWITCH_PATH                 DYJC_APP_CONFIG APN_SWITCH_FILE
#define ENET_REPORT_DATA_FILE_PATH      DYJC_APP_CONFIG ENET_REPORT_DATA_FILE
#define ENET_REPORT_EVENT_FILE_PATH     DYJC_APP_CONFIG ENET_REPORT_EVENT_FILE
#define REMOTE_REPORT_DATA_FILE_PATH    DYJC_APP_CONFIG REMOTE_REPORT_DATA_FILE
#define REMOTE_REPORT_EVENT_FILE_PATH   DYJC_APP_CONFIG REMOTE_REPORT_EVENT_FILE
#elif HW_IFT_EN
#define IP_MAC_ADDR_PATH                DYJC_APP_CONFIG IP_MAC_FILE
#define VERSION_PATH                    DYJC_FIX_CONFIG VERSION_FILE

#define AMR_CONFIG_PATH                 DYJC_APP_CONFIG AMR_CONFIG_FILE

#define TERM_DEFAULT_FILE_DATA_PATH     DYJC_APP_CONFIG "term_default.json"
#define TERM_DEFAULT_FILE_PROG_PATH     DYJC_FIX_CONFIG "term_default.json"

#define APN_SWITCH_PATH                 DYJC_APP_DATA APN_SWITCH_FILE
#define ENET_REPORT_DATA_FILE_PATH      DYJC_APP_DATA ENET_REPORT_DATA_FILE
#define ENET_REPORT_EVENT_FILE_PATH     DYJC_APP_DATA ENET_REPORT_EVENT_FILE
#define REMOTE_REPORT_DATA_FILE_PATH    DYJC_APP_DATA REMOTE_REPORT_DATA_FILE
#define REMOTE_REPORT_EVENT_FILE_PATH   DYJC_APP_DATA REMOTE_REPORT_EVENT_FILE
#else   //ecu 专变
#define IP_MAC_ADDR_PATH                ZB_APP_CONFIG IP_MAC_FILE
#define VERSION_PATH                    ZB_FIX_CONFIG VERSION_FILE

#define AMR_CONFIG_PATH                 ZB_APP_DATA AMR_CONFIG_FILE
#define APN_SWITCH_PATH                 ZB_APP_DATA APN_SWITCH_FILE
#define ENET_REPORT_DATA_FILE_PATH      ZB_APP_DATA ENET_REPORT_DATA_FILE
#define ENET_REPORT_EVENT_FILE_PATH     ZB_APP_DATA ENET_REPORT_EVENT_FILE
#define REMOTE_REPORT_DATA_FILE_PATH    ZB_APP_DATA REMOTE_REPORT_DATA_FILE
#define REMOTE_REPORT_EVENT_FILE_PATH   ZB_APP_DATA REMOTE_REPORT_EVENT_FILE
#endif

#endif //_FILE_PATH_DEFINE.H_