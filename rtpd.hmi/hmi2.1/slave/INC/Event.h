
#ifndef _Event_H
#define _Event_H

#include "SRAMManager.h"
#include "EventExtern.h"
#include "WaveExtern.h"

#define RPT_DEL_ALL 0xFFFF      // 由于slave置删除逻辑或者EVENT接口版本变化造成的删除逻辑
#define RPT_MASK_TRP 0x1         // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_SEL 0x2         // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_CHG 0x4         // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_PUL 0x8         // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_RUN 0x10        // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_YK  0x20        // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_YT  0x40        // 由于结构体长度变化引起的删除逻辑，不再恢复
#define RPT_MASK_EWD 0x80        // 由于结构体长度变化引起的删除逻辑，不再恢复

#define RPT_DESC_INDEX_RUN  0    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_TRIP 1    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_SELF 2    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_BICH 3    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_PULS 4    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_YK   5    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_YT   6    // desc_info文件中的存储位置
#define RPT_DESC_INDEX_MAX  7    // desc_info文件中的存储位置

#define EVENT_DESC_LOG                  "/home/eventdesc.log"
#define EVENT_DESC_TMP                  "/home/ramfs_sram_backup/eventdesc.tmp"

#define RPT_YKYT_NUM 256        // master固定采用256条报告
#define AUTO_YK_REF_OFFSET		10000
#define YK_TYPE 0
#define YT_TYPE 1

/*******************************************************************/
typedef struct
{
    Uint16 attr_bit0:1;         // YK为yk_type，其他报告类型暂且预留
    Uint16 nop[15];             // 预留位置，新增
    char name[DESC_MAX_NUM];    // 短地址
    char desc[3][DESC_MAX_NUM]; // 文字描述
} EVENT_ITEM_DESC_RSV;   

typedef struct
{
    COMP_FILE_HEADER header;
    EVENT_ITEM_DESC_RSV content[1];
} EVENT_FILE_DESC_RSV;  

/*******************************************************************/
// 用于系统判断出来后暂存，应用程序再排序后写入SRAM
typedef struct
{
    SIGNAL_VALUE signal_value;
    Uint16 item_index;
    Uint8 process_flag;
} SYS_CHECK_INFO;

// 报文信息
typedef struct
{
    Component *parent;                      // event元件指针
    REFPARAMETER *refer_table;              // 引用表,为定值
    SIGNAL_VALUE **signal_in;               // 当前值
    Uint16 item_num;                        // item个数
    DESCRIPTION **p_desc;                   // 变量信息
    Uint8 *p_ctrl_value;                    // 配置文件控制是否报文形成
    Uint16 *p_value_old;                     // old值 (使用Uint8*而不是SIGNAL_VALUE*以减少空间分配)
    Uint32 rpt_num;                         // 报文个数,为定值(得到值后赋给EVENT_HEADER的对应值)
    Uint32 crc_temp;                        // 计算过程变量
//  Uint8 update;                           // 新报文形成
    EVENT_FILE *sram_file;                  // 指向SRAM的文件指针
    EVENT_FILE_RSV *sdram_file;             // 指向SDRAM的文件指针
    EVENT_WITH_DATA_FILE *sram_ewd_file;    // 指向SRAM的带值报告文件指针
    Uint16 *comm_test_index;                // 通讯传动对象的索引
    Uint8 *comm_test_value;                 // 通讯传动对象的赋值
    Uint8 *comm_test_update;                // 通讯传动触发计数值
    Uint8 comm_test_update_old;    
    char filename[SRAM_FILE_NAME_LEN+1];      // NVRAM文件名
    char filename_sdram[SRAM_FILE_NAME_LEN+1];// SDRAM文件名
    char filename_nand[SRAM_FILE_NAME_LEN+1]; // NAND文件名
    Uint16 other_item_num;
    SIGNAL_VALUE **signal_in_other;
    Uint16 *other_index;
    Uint8* other_ctrl_value;
//  Uint8 new_item_rpt_flag;                // 本次有平台程序回调形成报文
    Uint16 sys_check_info_num;
    SYS_CHECK_INFO *sys_check_info;
//  Uint16 *p_item_page;                    // 海外印度应用
    Uint8* p_lock_attr;                     // 动作报文的锁存属性
    char p_str[8];                          // 报告描述
} RPT_CTRL;

// 操作报文信息
typedef struct
{
    Component *parent;                      // event元件指针
    DESCRIPTION **p_desc;                   // 变量信息
    Uint8 *p_ykyt_type;                     // ykyt_tupe
    Uint16 rpt_num;                         // 报文个数,为定值(得到值后赋给EVENT_HEADER的对应值)
    Uint16 ykyt_num;                        // 全部遥控的个数
    Uint16 auto_ykyt_num;                   // 自动遥控的个数
    Uint16 norm_ykyt_num;                   // 非自动遥控的个数
    Uint32 crc_temp;                        // 计算过程变量
    YKYT_FILE *sram_file;                   // 指向SRAM的文件指针
    YKYT_FILE_RSV *sdram_file;              // 指向SDRAM的文件指针
    char filename[SRAM_FILE_NAME_LEN+1];      // NVRAM文件名
    char filename_sdram[SRAM_FILE_NAME_LEN+1];// SDRAM文件名
    char filename_nand[SRAM_FILE_NAME_LEN+1]; // NAND文件名
    char p_str[8];                          // 报告描述
} RPT_YKYT_CTRL;

/*******************************************************************/

typedef struct 
{
    #include "BaseComponent.h"
    
    //Parameter
    char component_args[NAME_STRING_LEN];
    
    //Input
    Uint8 *p_clear_rpt_cmd;           // 清报告命令
    Uint8 *p_comm_test_enable;        // 传动测试使能
    Uint8 *p_signal_rst;              // 信号复归开入命令
    Uint8 *p_setting_modified;
    Uint16 *p_pmu_data_stat;
    
    //Output
    Uint8 setting_out_of_range;
    Uint8 setting_modified;
    Uint8 event_rpt_cleared;
    Uint8 event_restarted;
    Uint8 debug_info_enable;
    
    //Private
    Uint16 *p_nof_value;              // 指向SRAM中waveNOF.val 指针
    Uint16 *p_fan_value;              // 指向SRAM中waveFAN.val 指针
    Uint16 *p_struct_value;           // 指向SRAM中eventStruct.val 指针,记录event结构变化次数，当结构体改变，则宏参数EVENT_STRUCT_CHG_COUNT人为增1
    struct timeval timeval_last;
    
    Uint16 need_clear_event_flag;     // bit0:需清除所有报告和波形 ; bit1:当下载配置或者程序时，置历史波形标志，仅删除报告，保留历史波形
    Uint16 history_flag;              // 历史报告标记
    Uint16 invalid_flag;              // sram文件属于掉电保持阶段，内容暂时失效
    Uint16 trip_rpt_fake_addr;        // 动作报告中使用
    Uint16 trip_rpt_fake_gate;
    Uint16 trip_rpt_fake_gate_all;
    Uint16 trip_rpt_fake_item_no;
    Uint16 comm_test_alarm_index;     // 传动试验
    Uint8 clear_cmd_old;              // 清报文命令old值
    Uint8 signal_rst_cmd_old;         // 信号复归命令old值
    Uint8 comm_test_enable_old;
    Uint8 setting_modified_old;
    Uint8 setting_modified_old2;
    
    RPT_CTRL run_rpt;                       // 运行条目报文
    RPT_CTRL self_rpt;                      // 自检条目报文  
    RPT_CTRL bin_rpt;                       // 变位条目报文
    RPT_CTRL pulse_rpt;                     // 打印脉冲条目报文
    RPT_CTRL trip_rpt;                      // 动作条目报文
    RPT_CTRL ewd_rpt;                       // 带值报告条目报文 event with data

    RPT_YKYT_CTRL yk_rpt;
    RPT_YKYT_CTRL yt_rpt;

    EVENT_FILE_DESC_RSV *p_desc_file;

    REFPARAMETER *ewd_data_refer_table;         // 带值报告的关联数据引用表
    DESCRIPTION **p_ewd_data_desc;          // 带值报告的关联数据描述
    SIGNAL_VALUE **p_ewd_data_value;        // 带值报告的关联数据信号量
    Uint8 *p_ewd_data_ctrl_value;           // 配置文件控制是否报文形成
    Uint8 *p_ewd_data_num;                  // 带值报告事件的关联数据个数
    Uint16 **pp_ewd_data_index;             // 带值报告事件的关联数据索引

    int test_cnt;

} EVENT;

extern EVENT *newEvent(Component *Parent,const char *Name);
extern int initEvent(EVENT * dp);

#endif /* _Event_H */

