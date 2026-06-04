
#ifndef _DATALOGExtern_H
#define _DATALOGExtern_H

#include "uapcslave.h"
// ------------以下内容全部放于SRAM中---------

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************/
#define DATA_LOG_MAX       32          // 一个装置支持支持最大记录类型

#define DATA_LOG_TYPE_COMM       0          // 通用
#define DATA_LOG_TYPE_FREZ_DAY   1          // 日冻结
#define DATA_LOG_TYPE_FREZ_MON   2          // 月冻结
#define DATA_LOG_TYPE_FREZ_PLA   3          // 约束冻结
#define DATA_LOG_TYPE_FREZ_EVT   4          // 事件冻结
#define DATA_LOG_TYPE_FREZ_HUR   5          // 预留
#define DATA_LOG_TYPE_LOAD       6          // 负荷记录
#define DATA_LOG_TYPE_MAX        6          // 最大值，便于判断是否在支持的类型内，随着类型的扩展，该值需要更改

#define TRIG_TYPE_EDGE           0          // 双边沿
#define TRIG_TYPE_RAISE          1          // 上升沿
#define TRIG_TYPE_FALL           2          // 下升沿
#define TRIG_TYPE_MAX            2          // 最大值，便于判断是否在支持的类型内，随着类型的扩展，该值需要更改

#define FREEZE_LOG_ENERGY        0          // 电量
#define FREEZE_LOG_DEMAND        1          // 需量

    // 引用表变量属性位置
#define TYPE_REFER_INDEX1        1          // 记录类型属性1，最大记录条数
#define TYPE_REFER_INDEX2        2          // 记录类型属性2，扩展属性，可作为其他接口的标签字段

#define TRIG_REFER_INDEX1        1          // 触发属性1，触发分组矩阵
#define TRIG_REFER_INDEX2        2          // 触发属性2，触发类型
#define TRIG_REFER_INDEX3        3          // 触发属性3，扩展属性

#define ITEM_REFER_INDEX1        1          // 记录内容属性1，变量分组矩阵
#define ITEM_REFER_INDEX2        2          // 记录内容属性2，扩展属性

    /*******************************************************************/
#define FREEZE_THREAD_UNFINISH              0x55
#define FREEZE_THREAD_FINISH                0xAA

#define LOG_REDUNDANT_SIZE               (4*1024)	    // 元件需FLASH剩余空间下限,单位K


/*******************************************************************/
typedef struct
{
    IN_VALUE value;        // 实际存储的值
    Uint16 index;          // 变量在这个item引用表中的索引值，包括隐含变量
    Uint16 nop;            // 32个bit对齐
} DATA_LOG_ITEM;

// 文件头部分(控制部分)
typedef struct
{
    Uint16 log_addr;       // 新文件写入指针
    Uint16 log_gate;       // 当前可用文件个数
    Uint16 log_num;        // 最大可存储文件数量
    Uint16 log_nof_no;     // 文件序号, 0~4095循环，不考虑多个触发同时产生的报文显示在一个报文里面，此种情况按多条报告算，61850是在后台查询文件列表时全部上送，不需要更新，后台识别新文件是文件名全匹配（谢文君）
    Uint16 log_type;       // 记录类型
    Uint16 log_item_num;   // 记录内容item个数，排除隐含变量后的个数
    Uint16 log_item_num_org;// 记录内容item个数，排除隐含变量前的个数
    Uint16 nop;             // 
} DATA_LOG_HEADER;

typedef struct
{
    Uint32 info_time_s;     // 记录时间s
    Uint16 info_time_ms;    // 记录时间ms
    Uint16 info_nof_no;     // 记录序号序号，最新的序号对应HEADER中的log_nof_no
    Uint16 trigger_index;   // 触发变量的序号
    Uint8  trigger_value;    // 触发变位后的状态
    Uint8  trigger_value_old;// 触发变位后的状态
	DATA_LOG_ITEM item[1];  // 注意由于value个数不定，所以需要用log_info_size计算偏移量，不能使用数组定位
} DATA_LOG_INFO;

typedef struct
{
    DATA_LOG_HEADER header;
    DATA_LOG_INFO info[1];
} DATA_LOG_CTRL;

// 文件列表
typedef struct
{
	Uint16 log_addr;       // 新文件写入指针
	Uint16 log_gate;       // 当前可用文件个数
	Uint16 log_num;        // 最大可存储文件数量
	Uint16 log_nof_no;     // 文件序号, 0~4095循环，不考虑多个触发同时产生的报文显示在一个报文里面，此种情况按多条报告算，61850是在后台查询文件列表时全部上送，不需要更新，后台识别新文件是文件名全匹配（谢文君）
    Uint16 log_wr_addr;    // 当前需要写的报告,可保证断电后再写入
    Uint16 nop;            // 
} DATA_LOG_FILE_HEADER;

typedef struct
{
    Uint16 info_nof_no;    // 记录序号序号，最新的序号对应HEADER中的log_nof_no
    Uint8  thread_state;   // 写盘记号
    Uint8  nop;
	char file_name[64];    // NANDFLASH中的文件名称
} DATA_LOG_FILE_INFO;

typedef struct
{
	DATA_LOG_FILE_HEADER header;
	DATA_LOG_FILE_INFO info[1];
} DATA_LOG_FILE_CTRL;
/*******************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* _DATALOGExtern_H */

