
#ifndef _DATALOG_H
#define _DATALOG_H

#include <semaphore.h>

#include "HMISub.h"
#include "DataLogExtern.h"

/*******************************************************************/
// 用于系统判断出来后暂存，应用程序再排序后写入SRAM
typedef struct
{
    SIGNAL_VALUE signal_value;
    Uint16 item_index;
    Uint8 process_flag;
} LOG_SYS_CHECK_INFO;

/*******************************************************************/
typedef struct 
{
    #include "BaseComponent.h"
    
    // 输入
    Uint8 const *p_clear_rpt_cmd;                                   // 清报文标识输入
    
    // 输出
    Uint8 file_cleared;                                             // 清除波形输出通知给EVENT做运行报告
    Uint8 write_out_count;		                                    // 外部写入计数
    Uint16 run_count;		                                        // 任务运行计数
    Uint16 trigger_count;		                                    // 触发运行计数
    Uint16 write_count;		                                        // 写盘运行计数
    Uint16 exec_count;		                                        // 写盘执行计数
    
    // 参数 
    char file_name_prefix[64];                                      // 冻结文件名称里的第一个字符串，目前固定为“PCS900”
    char logic_device_name[64];                                     // 逻辑设备名，目前固定为“RCD”，录波器后台识别该名字
    Uint8 language_type;                                            // 语言类型
    
    // 内部
    volatile int8 file_clearing_flag;                               // 录波正在清除标识
    Uint8 clear_cmd_old;
    Uint8 need_clear_file_flag;                                     // bit0:需清除所有文件
    Uint8 init_type_flag;
    Uint8 init_item_flag;
    Uint8 init_sram_flag;
    Uint8 write_out_count_old;		                                // 外部写入计数旧值

    char component_args[NAME_STRING_LEN];   
	STRING_ONE_STR *log_ctrl_filename;
    STRING_ONE_STR *log_file_ctrl_filename;
    Uint32 enable_log;                                              // 按位标识冻结功能， bit0:日冻结; bit1:月冻结; bit2:约定冻结; bit3:事件冻结; bit4:整点冻结;
    Uint32 log_type_num;

    // SRAM文件
    Uint16 *p_struct_value;                                         // 指向SRAM中wavStruct.val 指针,记录wave结构变化次数，当结构体改变，则宏参数FREEZE_STRUCT_CHG_COUNT人为增1   
    DATA_LOG_CTRL **sram_log_ctrl;
	DATA_LOG_FILE_CTRL **sram_log_file_ctrl;
    
    // 类型引用表
    REFPARAMETER* type_refer_table;
    Uint8 *p_log_type;
    Uint16 *p_log_max;
    Uint16 *p_log_item_num_org;
    Uint16 *p_log_item_num;
    Uint16 *p_log_trig_num;
    Uint16 **pp_log_item_index;                                     // 存储的是有效个数的序号
    STRING_ONE_STR *p_id_str_type;

    // 触发引用表
    REFPARAMETER* trig_refer_table;
    DESCRIPTION **trig_description;
    SIGNAL_VALUE **p_trig_value_org;
    SIGNAL_VALUE **p_trig_value;
    Uint32 *p_trig_matrix_org;
    Uint32 *p_trig_matrix;
    Uint16 *p_trig_type_org;
    Uint16 *p_trig_type;
    Uint16 *p_trig_index;
    int trig_valid_num;
    STRING_ONE_STR *p_id_str_trig;
    
    // 记录内容引用表
    REFPARAMETER* item_refer_table;
    DESCRIPTION **item_description;
    SIGNAL_VALUE **p_item_value_org;
    SIGNAL_VALUE **p_item_value;
    Uint32 *p_item_matrix_org;
    Uint32 *p_item_matrix;
    Uint16 *p_item_ex_attr1_org;
    Uint16 *p_item_ex_attr1;
    Uint16 *p_item_index;
    int  rec_valid_item_num;

    Uint16 other_item_num;
    SIGNAL_VALUE **pp_signal_in_other;
    Uint16 *p_other_index;

    IN_VALUE *p_trigger_value_old;
    Uint16 sys_check_info_num;
    LOG_SYS_CHECK_INFO *sys_check_info;
    
    float redundant_space_lowlimit;                                 // 磁盘最小剩余空间
    int8 byte_endian_flag;                                          // 0:小端; 1:大端
    sem_t write_nandflash_sem;                                      // 信号量
    MEM_SYS_TO_APP_STR sys_to_app;

} DATALOG;

//================================================================================
// DataRec外部接口变量
//================================================================================
extern Uint8 sram_clear_flag;

//================================================================================
// DataRec外部接口函数
//================================================================================
extern DATALOG *newDataLog(Component *Parent,const char *Name);
extern int initDataLog(DATALOG *dp);
extern int clearDataLogFileCmd(DATALOG *dp);
extern void runDataLogThread(DATALOG *dp);

#endif /* _DATALOG_H */

