

#ifndef _ENUMS_H
#define _ENUMS_H

#ifdef __cplusplus
extern "C" {
#endif

#define ERROR_PID      -1
#define ZERO_PID        0
#define MASTER_PID 		1
#define TASK_SLAVE_PID 	2
#define SETTING_REBOOT_PID 	64

/*define common data type */
#ifndef DATA_TYPES
#define DATA_TYPES
typedef signed char     int8;
typedef unsigned char   Uint8;
typedef signed short	int16;
typedef unsigned short  Uint16;
#ifdef  OMAP_DSP
typedef int			    int32;
typedef unsigned int	Uint32;
#else
typedef long			int32;
typedef unsigned long	Uint32;
#endif
typedef float			float32;
typedef long long       int64;
typedef unsigned long long Uint64;
#endif

/*Var and Parameter Type*/
enum data_types{
    SOE_TYPE,
    BITS_TYPE,
    INT8_TYPE,
    INT16_TYPE,
    INT32_TYPE,
    FLOAT_TYPE,
    STRING_TYPE,
    INT32_LIST_TYPE,
    FLOAT_LIST_TYPE,
    STRING_LIST_TYPE,
    COMPONENT_TYPE,
    NET_ADDR_TYPE,
    BIT_STRING_TYPE,
    BIT_LIST_TYPE,
    STRUCT_TYPE
};

enum error_code{
	OK,
	INVALID_PACKET,
	INSERT_FAILED,
	NAME_NOT_INTEGRITY,
	NAME_NO_DELIMITER,
	VAR_NOT_EXIST,
	VAR_NAME_NULL,
	NO_MATCH_ITEM,
    ALLOCATE_FAILED,					//堆内存申请失败8
    REALLOCATE_FAILED,
    TYPE_NOT_MATCHED,
    UPDATE_PATAMETER_VALUE_FAILED,
	VALUE_OUTOF_RANGE,
	ITEM_HAS_EXISTED,
	MULTI_MATCH_ITEM,
	DBG_ITME_FULL,
    DUPLICATED,
    SIZE_OUTOF_RANGE,
    NUM_OUTOF_RANGE,
    INCHIP_CALLOC_FAILED,               //片内内存申请失败 19
    NVRAM_CALLOC_FAILED,                //掉电保持RAM申请失败 20
    COMP_STRUCT_NAME_ERR,               //元件结构名错误 21
    INSTANTIATED_TOO_MUCH,              //元件示例化个数超过限定值 22
    COMP_INIT_ERR                       //元件初始化出错 23
};

enum COMM_WAY 				{HTM0,HTM1,CAN0,CAN1,LOCAL,FIFO,HTM_NRT};
enum LANGUAGE_TYPE 			{CHINESE,ENGLISH,RUSSIAN,FRENCH,SPANISH};
enum HTM_WORK_MODE			{SLAVE,MASTER};
enum HTM_INTERRUPT_MOEE		{HTM_INTERRUPT_ON_PERIOND,
							 HTM_INTERRUPT_ON_ALL_SENT,
							 HTM_INTERRUPT_AFTER_LOCAL_SENT
							};
enum SIGNAL_DB 				{NULL_DB,SIGNAL_IN_DB,SIGNAL_OUT_DB,PARAMETER_DB};
enum TCP_CMD 				{TCP_CNNTION,GET_BOARD_INFO,DEBUG_VAR_TCP,DOWNLOAD_TCP,UPLOAD_TCP,DBGCMD_TCP};
enum BOARD_STATUS_CONFIG	{NO_CONFIG,OPT_NO_CONFIG,ERROR_CONFIG,RIGHT_CONFIG,OPT_RIGHT_CONFIG};

#ifdef __cplusplus
}
#endif
#endif
