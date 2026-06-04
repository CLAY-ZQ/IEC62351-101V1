
#ifndef _STATISTIC_H
#define _STATISTIC_H

#include "uapcslave.h"

#define STATISTIC_TASK_LEVEL   2

#define STATISTIC_DEL_ALL 0x1         // 由于slave置删除逻辑或者STATISTIC接口版本变化造成的删除逻辑

typedef struct
{
    #include "BaseComponent.h"

    STRING_ONE_STR *var_table;

    //Input
    SIGNAL_VALUE **signal_in;
    Uint8 *p_lcd_clear_stat;
    Uint8 *p_iec103_clear_stat;

    //Output
    time_t start_time;              // 统计起始时间
    Uint32 *p_output;               // 信号变化次数

    //Private
    IN_VALUE *old_value;
    Uint8 *chg_way;                 // 0表示统计0->1或1->0变化次数；1表示仅统计0->1变化次数；2表示仅统计1->0变化次数；
    Uint32 *sram_addr;              // evtStat.val数据文件首地址
    int row_num;                    // 统计输出个数
    int *p_column_num;              // 对应于每一个统计输出的输入变量数
    Uint16 *p_matched_outidx;       // 每个输入信号对应的输出变量索引值
    Uint16 other_item_num;          // 统计信息中本地输入信号的个数
    Uint16 *p_other_index;          // 本地输入信号的索引值    
    Uint8 *p_valid_flag;            // 每个统计输出对应的有效标志，实时任务返回前清0
    Uint8 statistic_flag;           // 本次中断存在有效统计时置位
    Uint8 first_flag;
    Uint8 lcd_clear_stat_old;
    int total_item_num;
    Uint8 need_clear_statistic_flag;
    Uint32 crc_statistic;
    struct PPC_LOCAL **pp_shmem_var;       // 统计输出变量的内存地址数组   
}STATISTIC;

extern Uint8 sram_clear_flag;

extern STATISTIC *newStatistic(Component *Parent,const char *Name);
extern int initStatistic(STATISTIC *dp);
extern void runStatistic(STATISTIC *dp);
extern void runStatisticUpdateSram(STATISTIC *dp);
extern void runStatisticCmd(STATISTIC *dp);

#endif
