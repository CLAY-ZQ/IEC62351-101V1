
#ifndef _ChanStatistic_H
#define _ChanStatistic_H

#include "SRAMManager.h"
#include "EventExtern.h"


typedef struct 
{
    #include "BaseComponent.h"
    
    //Parameter
    char component_args[NAME_STRING_LEN];
    
    //Input
    Uint8 *p_clear_rpt_cmd;// 清报告命令
    
    REFPARAMETER *refer_table;// 引用表,为定值
    SIGNAL_VALUE **signal_in;// 当前值
    Uint16 item_num;// item个数
    DESCRIPTION **p_desc;// 变量信息
//    IN_VALUE *p_value_old;// old值 (使用IN_VALUE*而不是SIGNAL_VALUE*以减少空间分配)
    Uint32 rpt_num;// 报文个数,为定值(得到值后赋给EVENT_HEADER的对应值)
    Uint8 update;// 新报文形成
    CHAN_STATISTIC_FILE *sram_file;// 指向SRAM的文件指针
    char filename[SRAM_FILE_NAME_LEN+1];// 文件名
    Uint8 clear_cmd_old;
    int last_day; // 保存天数的旧值，用来保证一天只做一条通道自检报告

} CHANSTATISTIC;

//================================================================================
// CHANSTATISTIC外部接口函数
//================================================================================
extern CHANSTATISTIC *newChanStatistic(Component *Parent, const char *Name);
extern int initChanStatistic(CHANSTATISTIC *dp);

#endif /* _ChanStatistic_H */

