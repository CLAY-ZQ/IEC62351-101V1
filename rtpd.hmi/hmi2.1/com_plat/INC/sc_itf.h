 /***************************************************************************
 * Version:          BCU V1.00                                              *
 *                                                                          *
 * Author:           Cheng Li                                               *
 *                                                                          *
 * Create Date:      2014/04/14                                             *
 *                                                                          *
 * FileName:         sc_itf.h                                               *
 *                                                                          *
 * Description:                                                             *
 *                                                                          *
 * Modify Log:                                                              *
 ****************************************************************************/

#ifndef _SC_INTERFACE_H_
#define _SC_INTERFACE_H_

#include "enums.h"

#define UAPC_CMD_FIFO_NAME    "/dev/uapc_cmd_fifo"
#define SC_CMD_FIFO_NAME      "/dev/sc_cmd_fifo"

#define UAPC_QUERY_FIFO_NAME  "/dev/uapc_query_fifo"
#define SC_QUERY_FIFO_NAME    "/dev/sc_query_fifo"

#define SYS_REF_NAME_LEN   128
#define SYS_SADDR_NAME_LEN  64
#define SYS_FAIL_COT_LEN    64

enum SC_COMM_MSG
{
	SC_NONE_MSG         = 0,
	SC_CTRL_CMD_MSG,
	SC_CTRL_RESP_MSG,
	SC_QUERY_REF_SADDR_MSG,
	SC_QUERY_RESP_SADDR_MSG,
	SC_RESP_RPT_MSG
};

enum SBO_CONTROL_STAGE
{
	STAGE_NONE          = 0,
	STAGE_SELECT,
	STAGE_SELECT_OK,
	STAGE_SELECT_ERROR,
	STAGE_EXECUTE,
	STAGE_EXECUTE_OK,
	STAGE_EXECUTE_ERROR,
	STAGE_CANCEL,
	STAGE_CANCEL_OK,
	STAGE_CANCEL_ERROR
};

#define GLB_SC_COMM_ID        1
#define GLB_IEC61850_COMM_ID 17

/*
	说明：
	一、syn_head:
		同步符，为0xeb90
	二、msg_type:
		见SC_COMM_MSG
	三、comm_id:
		1、0未用
		2、01---16: SC使用
		3、17---32: IEC61850使用
		4、33---48: IEC103使用
	四、control_src:
		0 = OWS(本地监控)
		1 = GWS(远方监控)
		2 = AUTO
		3 = LOCAL(就地)
	五、data_type:
		INT32_TYPE、FLOAT_TYPE
	六、ctrl_ret_id:
		返回校验
*/

struct UAPC_TO_SC_CTRL_MSG_ST
{
	Uint16 syn_head;
	Uint16 length;
	Uint8  msg_type;
	Uint8  comm_id;
	Uint8  sbo_stage;
	Uint8  control_src;
	Uint8  data_type;
	union
	{
		int32  i_value;
		float  f_value;
	}data_value;	
	Uint8  ctrl_ret_id;
}__attribute__((packed));

typedef struct UAPC_TO_SC_CTRL_MSG_ST UAPC_TO_SC_CTRL_MSG_DEF;


struct SC_TO_UAPC_CTRL_MSG_ST
{
	UAPC_TO_SC_CTRL_MSG_DEF msg;
	
	Uint8 ctrl_fail_cot_code;
	char  ctrl_fail_cot_str[SYS_FAIL_COT_LEN];
}__attribute__((packed));

typedef struct SC_TO_UAPC_CTRL_MSG_ST SC_TO_UAPC_CTRL_MSG_DEF;

struct UAPC_TO_SC_QUERY_MSG_ST
{
	Uint16 syn_head;
	Uint16 length;
	Uint8  msg_type;
	Uint8  comm_id;
	char   saddr[SYS_SADDR_NAME_LEN];
}__attribute__((packed));

typedef struct UAPC_TO_SC_QUERY_MSG_ST UAPC_TO_SC_QUERY_MSG_DEF;

struct SC_TO_UAPC_QUERY_MSG_ST
{
	Uint16 syn_head;
	Uint16 length;
	Uint8  msg_type;
	Uint8  comm_id;
	char   data_ref[SYS_REF_NAME_LEN];	
}__attribute__((packed));

typedef struct SC_TO_UAPC_QUERY_MSG_ST SC_TO_UAPC_QUERY_MSG_DEF;

struct SC_TO_UAPC_RPT_MSG_ST
{
	Uint16 syn_head;
	Uint16 length;
	Uint8  msg_type;
	Uint8  comm_id;

	Uint8 ctrl_rslt_code;
	char  ctrl_rslt_str[SYS_FAIL_COT_LEN];
}__attribute__((packed));

typedef struct SC_TO_UAPC_RPT_MSG_ST SC_TO_UAPC_RPT_MSG_DEF;

#define ERR_CODE(error_code) ADDCAUSE_##error_code##_C
#define ERR_STR(error_code)  ADDCAUSE_##error_code##_S

//AddCause  定义 IEC61850标准
#define ADDCAUSE_UNKNOWN_C                            0
#define ADDCAUSE_UNKNOWN_S                            "UNKNOWN"

#define ADDCAUSE_NOT_SUPPORTED_C                      1
#define ADDCAUSE_NOT_SUPPORTED_S                      "NOT_SUPPORTED"

#define ADDCAUSE_BLOCKED_BY_SWITCHING_C               2
#define ADDCAUSE_BLOCKED_BY_SWITCHING_S               "BLOCKED_BY_SWITCHING"

#define ADDCAUSE_SELECT_FAILED_C                      3
#define ADDCAUSE_SELECT_FAILED_S                      "SELECT_FAILED"

#define ADDCAUSE_INVALID_POSITION_C                   4
#define ADDCAUSE_INVALID_POSITION_S                   "INVALID_POSITION"

#define ADDCAUSE_POSITION_REACHED_C                   5
#define ADDCAUSE_POSITION_REACHED_S                   "POSITION_REACHED"

#define ADDCAUSE_PARAMETER_CHANGE_IN_EXECUTION_C      6
#define ADDCAUSE_PARAMETER_CHANGE_IN_EXECUTION_S      "PARAMETER_CHANGE_IN_EXECUTION"

#define ADDCAUSE_STEP_LIMIT_C                         7
#define ADDCAUSE_STEP_LIMIT_S                         "STEP_LIMIT"

#define ADDCAUSE_BLOCKED_BY_MODE_C                    8
#define ADDCAUSE_BLOCKED_BY_MODE_S                    "BLOCKED_BY_MODE"

#define ADDCAUSE_BLOCKED_BY_PROCESS_C                 9
#define ADDCAUSE_BLOCKED_BY_PROCESS_S                 "BLOCKED_BY_PROCESS"

#define ADDCAUSE_BLOCKED_BY_INTERLOCKING_C           10
#define ADDCAUSE_BLOCKED_BY_INTERLOCKING_S           "BLOCKED_BY_INTERLOCKING"

#define ADDCAUSE_BLOCKED_BY_SYNCHROCHECK_C           11
#define ADDCAUSE_BLOCKED_BY_SYNCHROCHECK_S           "BLOCKED_BY_SYNCHROCHECK"

#define ADDCAUSE_COMMAND_ALREADY_IN_EXECUTION_C      12
#define ADDCAUSE_COMMAND_ALREADY_IN_EXECUTION_S      "COMMAND_ALREADY_IN_EXECUTION"

#define ADDCAUSE_BLOCKED_BY_HEALTH_C                 13
#define ADDCAUSE_BLOCKED_BY_HEALTH_S                 "BLOCKED_BY_HEALTH"

#define ADDCAUSE_1_OF_N_CONTROL_C                    14
#define ADDCAUSE_1_OF_N_CONTROL_S                    "1_OF_N_CONTROL"

#define ADDCAUSE_ABORTION_BY_CANCEL_C                15
#define ADDCAUSE_ABORTION_BY_CANCEL_S                "ABORTION_BY_CANCEL"

#define ADDCAUSE_TIME_LIMIT_OVER_C                   16
#define ADDCAUSE_TIME_LIMIT_OVER_S                   "TIME_LIMIT_OVER"

#define ADDCAUSE_ABORTION_BY_TRIP_C                  17
#define ADDCAUSE_ABORTION_BY_TRIP_S                  "ABORTION_BY_TRIP"

#define ADDCAUSE_OBJECT_NOT_SELECTED_C               18
#define ADDCAUSE_OBJECT_NOT_SELECTED_S               "OBJECT_NOT_SELECTED"

// 扩展EXT_BASE=128开始
#define ADDCAUSE_SCC_EXECUTE_OK_C                    128
#define ADDCAUSE_SCC_EXECUTE_OK_S                    "SCC_EXECUTE_OK"

#define ADDCAUSE_SCC_FILE_PARSE_ERR_C                129
#define ADDCAUSE_SCC_FILE_PARSE_ERR_S                "SCC_FILE_PARSE_ERR"

#define ADDCAUSE_PRE_COND_FAILED_C                   130
#define ADDCAUSE_PRE_COND_FAILED_S                   "PRE_COND_FAILED"

#define ADDCAUSE_SEND_OPERATE_FAILED_C               131
#define ADDCAUSE_SEND_OPERATE_FAILED_S               "SEND_OPERATE_FAILED"

#define ADDCAUSE_POST_COND_FAILED_C                  132
#define ADDCAUSE_POST_COND_FAILED_S                  "POST_COND_FAILED"

#define ADDCAUSE_HAS_FINISHED_FAILED_C               133
#define ADDCAUSE_HAS_FINISHED_FAILED_S               "HAS_FINISHED_FAILED"

#define ADDCAUSE_LAST_STEP_FAILED_C                  134
#define ADDCAUSE_LAST_STEP_FAILED_S                  "LAST_STEP_FAILED"

#define ADDCAUSE_HAS_CANCELED_FAILED_C               135
#define ADDCAUSE_HAS_CANCELED_FAILED_S               "HAS_CANCELED_FAILED"

#endif
