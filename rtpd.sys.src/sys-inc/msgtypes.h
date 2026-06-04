#ifndef _MSGTYPES_H
#define _MSGTYPES_H

#ifdef __cplusplus
extern "C" {
#endif

/*define can packet type for the application*/
#define     BIT_VAR_GRP0_TYPE            0
#define     BIT_VAR_GRP1_TYPE            1
#define     BIT_VAR_GRP2_TYPE            2
#define     BIT_VAR_GRP3_TYPE            3
#define     BIT_VAR_GRP4_TYPE            4
#define     SOE_VAR_GRP0_TYPE            5
#define     SOE_VAR_GRP1_TYPE            6
#define     SOE_VAR_GRP2_TYPE            7
#define     ONEBYTE_VAR_GRP0_TYPE        8
#define     ONEBYTE_VAR_GRP1_TYPE        9
#define     TWOBYTE_VAR_GRP0_TYPE        10
#define     TWOBYTE_VAR_GRP1_TYPE        11
#define     FOURBYTE_VAR_GRP_TYPE        12

#define     SYNC_TIME_TYPE               13

#define     ORDER_STATUS_TYPE            14
/*define  order_status_type sub-type*/
#define     RESET_ORDER             0
#define     INIT_ORDER              1
#define     RUN_ORDER               2
#define     REQUEST_CAN_STATUS      3

#define     SLAVE_BOARD_INFO             15
#define     SEND_CYCLE_TIME_TYPE         15

#define     SET_PARAMETER_TYPE           16
/*define  set parameter sub type */
#define     SET_COMPONENT_PARA          0
#define     SET_COMPONENT_PARA_TRANSFER 1
#define     SET_REF_COMPONENT_PARA      2
#define     SET_CALLBACK_PARA           3
#define     CMD_PARA_TRANSFER_REQUEST   0
#define     CMD_PARA_TRANSFER_ACK       1

#define     REG_COMPONENT_TYPE           17
#define     REG_COMPONENT_SELF       0
#define     REG_COMPONENT_IN         1
#define     REG_COMPONENT_OUT        2
#define     REG_COMPONENT_PARA       3
#define     REG_COMPONENT_REF0       4            //out var addr + quality addr
#define     REG_COMPONENT_REF1       5            //out var addr + in var name
#define     REG_COMPONENT_REF2       6            //out var name + in var addr
#define     REG_COMPONENT_REF3       7            //out var name + in var name
#define     REG_COMPONENT_END        8
#define     REG_YK_IN                9
#define     REG_YT_IN                10
#define     REG_COMPONENT_REF4       11           //out var name + quality name
#define     REG_CONSTANT_OUT         13
#define     REG_GOOSE_TEST           14

#define     SEND_CONTROL_TYPE            18
#define     YK_REQUEST               0
#define     YT_REQUEST               1
#define     YK_ACK                   2
#define     YT_ACK                   3

#define     SEND_HTM_INFO_TYPE           19

#define     SEND_IVT_TYPE                20
//sub type
#define     SEND_IVT_HTM_TYPE        0
#define     SEND_IVT_CAN_TYPE        1
#define     SEND_IVT_FIFO_TYPE       2

#define     SEND_OVT_TYPE                21
//sub type
#define     SEND_OVT_HTM_TYPE        0
#define     SEND_OVT_CAN_TYPE        1
#define     SEND_OVT_LOCAL_TYPE      2
#define     SEND_OVT_FIFO_TYPE       3
#define     SEND_OVT_INSPECT_TYPE    4

#define     DEBUG_VAR                    22
#define     OPEN_VAR           0
#define     CLOSE_VAR          1
#define     SET_VALUE          2
#define     SEND_VALUE         3
#define     QUERY_VAR          4
#define     VIEW_MEMORY        5

#define     DOWNLOAD                     23
//sub cmd of DOWNLOAD
#define     DOWNLOAD_REQUEST   0
#define     DOWNLOAD_START     1
#define     SECTION_ADDRESS    2
#define     END_SECTION        3
#define     DOWNLOAD_FINISH    4
#define     DOWNLOAD_CANCEL    5
#define     DOWNLOAD_DATA      6
#define     UPLOAD_REQUEST     10
#define     UPLOAD_DATA_START  11
#define     UPLOAD_DATA_RUN    12
#define     UPLOAD_DATA_FINISH 13

#define     DOWNLOAD_DATA_TYPE           24

#define     COMP_CONFIG_TYPE             25
//sub type of component config type
#define     COMP_CONFIG_INFO    0
#define     COMP_CONFIG_FIN     1
#define     COMP_CONFIG_NUM     2

#define     STRUCT_VAR_GRP_TYPE          26     // CAN数据块传输
#define     UPDATE_QUALITY_VALUE         27     // 更新信号的品质

#define     SETTING_TYPE                 28
//sub type
#define     GET_SETTING_GRP     0
#define     GET_SETTING_DESC    1
#define     GET_SETTING_VALUE   2
#define     SET_SETTING_VALUE   3
#define     SET_SETTING_CONFIRM 4
#define     SET_SETTING_SECTNO  5
#define     GET_SETTING_GRP_INF 6
#define     SET_SETTING_IEDNAME 7
#define     SET_IED_CRC         8
#define     REQ_SETTING_REBOOT  9               //系统内存出错后DSP请求复位

#define     SIGNAL_TYPE                  29
#define     SEND_SIGNAL_DESC    0
#define     SEND_LANGUAGE_DESC  1
#define     GET_SIMPLE_DESC     2               // DSP取信号描述
#define     SET_SIGNAL_DESC     3               // DSP设信号描述
#define     GET_VAR_INDEX       4               // DSP取变量交换的索引值
#define     SET_VAR_INDEX       5               // 由61850程序写入遥测打时标变量的索引值
#define     SET_VAR_NUM         6
#define 	UPDATE_DEVICE_DEV            30		// LCD与master之间新增的多DEV切换

// FIFO MSG
#define     TRANSFER_HMI_DATA            32
#define     CALC_SETTING_VALUE           33

// FIFO WEB HMI
#define     WEB_HMI_DATA                 34
#define     GET_DEVICE          0
#define     GET_BOARD           1
#define     GET_STATUS_MENU     2
#define     GET_STATUS_VALUE    3
#define     GET_SETTINGS_MENU   4
#define     GET_SETTINGS_VALUE  5
#define     GET_TRIP_REPORT     6
#define     GET_EVENT_HEADER    7
#define     GET_EVENT_CONTENT   8
#define     GET_LANGUAGE_DESC   9
#define     GET_WEB_MENU        10
#define     GET_LANGUAGE_NODE   11

#define     DEVICE_TYPE                  35
//sub type
#define     BOARD_CONFIG        0
#define     BOARD_STATUS        1
#define     DEVICE_DESC         3
#define     MDISK_CHECK         4
#define     MDISK_BACKUP        5
#define     MDISK_RECOVER_CARDS 6
#define     MDISK_RECOVER_ALL   7
#define     MDISK_UPGRADE       8
#define     UNIQUE_ID_BACKUP    9
#define     UNIQUE_ID_RESTORE   10

#define     NONE_TYPE                    41

#ifdef __cplusplus
}
#endif

#endif
