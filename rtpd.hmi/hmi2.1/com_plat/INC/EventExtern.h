
#ifndef _EventExtern_H
#define _EventExtern_H

/*********************************************************************/
#define REPORT_NO_MAX                   0x0FFF  // 报文编号0~4095

#define EVENT_WITH_DATA_RPT_NUM         256     // 带值报告报文个数
#define MAX_DATA_NUM_PER_EVENT          8       // 每个带值报告的关联数据个数上限

#define CHAN_STAT_RPT_NUM               256     // 通道统计报文个数固定为256，以减少sram空间占用
#define CHAN_SUPE_RPT_NUM               256     // 通道自检报文个数固定为256，以减少sram空间占用

#ifdef __cplusplus
extern "C" {
#endif

#define EVENT_STRUCT_CHG_COUNT 2    // 如果事件对应的结构体大小或者内容顺序改变，该值增1。从而删除所有波形及报告
                                   // 包括EVENT的SRAM结构体改变 EVENT_FILE, EVENT_HEADER, EVENT_CONTENT

typedef union
{
    Uint32  l_value;
    float   f_value;
    Uint16  i_value[2];
    Uint8   c_value[4];
}UNION_4BYTE;

//////////////////////////////////////////// NVRAM中事件记录的数据结构//////////////////////////////////////////////////
// 报文头部分(控制部分),32个字节
typedef struct
{
    Uint16 rpt_addr;// 报文写指针(每个条目+1)
    Uint16 rpt_gate;// 报文门限(当前已经形成的报文个数)
    Uint16 rpt_num;// 报文个数(定值设定的报文最大个数)
    Uint16 item_num;// item个数(根据引用表获得的报文项个数)
    Uint16 rpt_nof_no;// 报文序号(若为动作报文,则对应NOF相同;其他报文对应绝对时间相同)
    Uint16 rpt_item_no;// 每个条目一个的序号,不清零
    Uint16 nof;// 对应与波形的NOF相同，动作报文序号从0开始
    Uint8 nop[2];
    Uint32 crc_rpt;// 装置报告相关crc，在重新复制的时候需要进行历史报告的恢复工作
    Uint16 rpt_gate_all;// 历史报文门限(当前已经形成的报文个数),包括当前报告
    Uint8 reserved[10];
} EVENT_HEADER;

// 常规报文内容部分,32个字节
typedef struct
{
    Uint32 rpt_time_s;// 报文时间s
    Uint16 rpt_time_ms;// 报文时间ms
    Uint16 rpt_nof_no;// 报文序号(若为动作报文,则对应NOF相同;其他报文对应绝对时间相同)
    Uint16 rpt_item_no;// 每个条目一个的序号
    Uint16 item_index;// 非遥控报文,则为在对应报文的item中的索引
                      // 遥控报文,则拆分使用 bit0~7:遥控对象(遥控点)
                      //                  bit8~15:遥控原因(包含选择、执行、取消)
    Uint16 nof;// 电网故障序号
    Uint16 fan;// 故障序号
    Uint8 value;// 在遥控报文中,本value拆分使用bit0-1:类型00-无效;01-选择;10-执行;11-取消 
                //                          bit2-3:操作类型00-无效;01-开;02-合;03-无效
                // 非遥控报文中,为Bype或BOOL类型
    Uint8 old_value;//记录变位前的状态
    Uint16 rpt_rst:1;// 本报文已经信号复归,新产生报文该位为0
    Uint16 phase_only:1;// 仅相别变化的报文，动作报文有效，自检、变位等无效
    Uint16 run_rpt_ext:1;// 该值有效时（目前仅运行报文数据类型为INT16），multi_value的i_value[2]分别记录运行报文新值和旧值
    Uint16 utc_100us:4;// 时标的0.1s部分
    Uint16 utc_leap_s:1;// 闰秒标志
    Uint16 dps_flag:1;// 变位报告支持双点数据类型
    Uint16 his_flag:1;// 历史报告标志
//  unsigned int item_page:8;// 海外印度开始使用：优先级及分组,bit0优先级最高，bit15优先级最低
    Uint32 current_htm_tics;// 动作报文tick时标,用于计算相对时间
//  Uint32 pick_up_htm_tics;// 整组录波启动报文tick时标,用于计算相对时间，仅动作报文有效，自检、变位等无效
    UNION_4BYTE multi_value;// l_value记录动作报文启动报文tick时标，自检、变位等无效；i_value[2]记录运行报文新值和旧值
    Uint16 event_type;// 用于PMU识别事件类型
    Uint16 quality;//品质
} EVENT_CONTENT;

// 常规报文SRAM完整报文区
typedef struct
{
    EVENT_HEADER header;
    EVENT_CONTENT content[1];// 报文次数由参数分配
} EVENT_FILE;

//////////////////////////////////////////// SDRAM中事件记录的数据结构//////////////////////////////////////////////////
//NAND报文文件头
typedef struct
{
    Uint32 endian;      // 大小端标志，全是0为小端，否则为大端
    Uint32 crc_file;    // 范围不包括NAND_RPT_HEADER结构体
    Uint16 comp_num;    // 范围不包括NAND_RPT_HEADER结构体
    Uint16 cnt;         // 文件刷新的计数器
    Uint8 sec;
    Uint8 min;
    Uint8 hour;
    Uint8 day;
    Uint8 mon;
    Uint8 year;
    Uint8 nop[14];
} NAND_RPT_HEADER;

#define DESC_MAX_NUM                   64// 描述长度

// 报文内容部分
typedef struct
{
    Uint32 rpt_time_s;// 报文时间s
    Uint16 rpt_time_ms;// 报文时间ms
    Uint16 rpt_nof_no;// 报文序号(若为动作报文,则对应NOF相同;其他报文对应绝对时间相同)
    Uint16 rpt_item_no;// 每个条目一个的序号
    Uint16 item_index;// 非遥控报文,则为在对应报文的item中的索引
    // 遥控报文,则拆分使用 bit0~7:遥控对象(遥控点)
    //                  bit8~15:遥控原因(包含选择、执行、取消)
    Uint16 nof;// 电网故障序号
    Uint16 fan;// 故障序号
    Uint8 value;// 在遥控报文中,本value拆分使用bit0-1:类型00-无效;01-选择;10-执行;11-取消 
    //                          bit2-3:操作类型00-无效;01-开;02-合;03-无效
    // 非遥控报文中,为Bype或BOOL类型
    Uint8 old_value;//记录变位前的状态
    Uint16 rpt_rst:1;// 本报文已经信号复归,新产生报文该位为0
    Uint16 phase_only:1;// 仅相别变化的报文，动作报文有效，自检、变位等无效
    Uint16 run_rpt_ext:1;// 该值有效时（目前仅运行报文数据类型为INT16），multi_value的i_value[2]分别记录运行报文新值和旧值
    Uint16 utc_100us:4;// 时标的0.1s部分
    Uint16 utc_leap_s:1;// 闰秒标志
    Uint16 dps_flag:1;// 变位报告支持双点数据类型
    Uint16 his_flag:1;// 历史报告标志
    //  unsigned int item_page:8;// 海外印度开始使用：优先级及分组,bit0优先级最高，bit15优先级最低
    Uint32 current_htm_tics;// 动作报文tick时标,用于计算相对时间
    //  Uint32 pick_up_htm_tics;// 整组录波启动报文tick时标,用于计算相对时间，仅动作报文有效，自检、变位等无效
    UNION_4BYTE multi_value;// l_value记录动作报文启动报文tick时标，自检、变位等无效；i_value[2]记录运行报文新值和旧值
    Uint16 event_type;// 用于PMU识别事件类型
    Uint16 quality;//品质
    Uint16 nop[8];//预留位置，新增
    char desc[3][DESC_MAX_NUM];//文字描述，新增
} EVENT_CONTENT_RSV;            // 用于LCD读取的含有历史报文的数据结构

// SDRAM完整报文区
typedef struct
{
    EVENT_HEADER header;
    EVENT_CONTENT_RSV content[1];// 报文次数由参数分配
} EVENT_FILE_RSV;               // 用于LCD读取的含有历史报文的数据结构

//////////////////////////////////////////// NVRAM中带值报告记录的数据结构//////////////////////////////////////////////////
// 带值报文内容部分
typedef struct
{
    Uint32 rpt_time_s; 	        // 报文时间s
    Uint16 rpt_time_ms;	        // 报文时间ms
    Uint16 rpt_nof_no;  	    // 报文序号
    Uint16 rpt_item_no;	        // 每个条目一个的序号
    Uint16 item_index; 	        // 在对应报文的item中的索引
    Uint16 nof;			        // 电网故障序号
    Uint16 fan;			        // 故障序号
    Uint8 value;			    // Byte或BOOL类型
    Uint8 old_value;		    // 记录变位前的状态
    Uint16 rpt_rst:1;		    // 本报文已经信号复归,新产生报文该位为0
    Uint16 phase_only:1;	    // 仅相别变化的报文，动作报文有效，自检、变位等无效
    Uint16 run_rpt_ext:1;// 该值有效时（目前仅运行报文数据类型为INT16），multi_value的i_value[2]分别记录运行报文新值和旧值
    Uint16 utc_100us:4;// 时标的0.1s部分
    Uint16 utc_leap_s:1;// 闰秒标志
    Uint16 dps_flag:1;// 变位报告支持双点数据类型
    Uint16 his_flag:1;// 历史报告标志
    Uint32 current_htm_tics;    // 动作报文tick时标,用于计算相对时间
    Uint32 pick_up_htm_tics;    // 整组录波启动报文tick时标,用于计算相对时间，仅动作报文有效，自检、变位等无效
    Uint16 quality;		        // 品质
	Uint8 event_type;		    // 用于PMU识别事件类型，由Uint16改为Uint8
    Uint8 associated_num;		// 关联数据个数
    Uint16 associated_index[MAX_DATA_NUM_PER_EVENT];	    // 关联数据索引值
	IN_VALUE associated_data[MAX_DATA_NUM_PER_EVENT];       // 关联数据实际值
} EVENT_WITH_DATA_CONTENT;

// 带值报文SRAM完整报文区
typedef struct
{
    EVENT_HEADER header;
    EVENT_WITH_DATA_CONTENT content[1];// 报文次数由参数分配
} EVENT_WITH_DATA_FILE;

//////////////////////////////////////////// SDRAM中带值报告记录的数据结构//////////////////////////////////////////////////
// 带值报文内容部分
typedef struct
{
    Uint32 rpt_time_s; 	        // 报文时间s
    Uint16 rpt_time_ms;	        // 报文时间ms
    Uint16 rpt_nof_no;  	    // 报文序号
    Uint16 rpt_item_no;	        // 每个条目一个的序号
    Uint16 item_index; 	        // 在对应报文的item中的索引
    Uint16 nof;			        // 电网故障序号
    Uint16 fan;			        // 故障序号
    Uint8 value;			    // Byte或BOOL类型
    Uint8 old_value;		    // 记录变位前的状态
    Uint16 rpt_rst:1;		    // 本报文已经信号复归,新产生报文该位为0
    Uint16 phase_only:1;	    // 仅相别变化的报文，动作报文有效，自检、变位等无效
    Uint16 run_rpt_ext:1;// 该值有效时（目前仅运行报文数据类型为INT16），multi_value的i_value[2]分别记录运行报文新值和旧值
    Uint16 utc_100us:4;// 时标的0.1s部分
    Uint16 utc_leap_s:1;// 闰秒标志
    Uint16 dps_flag:1;// 变位报告支持双点数据类型
    Uint16 his_flag:1;// 历史报告标志
    Uint32 current_htm_tics;    // 动作报文tick时标,用于计算相对时间
    Uint32 pick_up_htm_tics;    // 整组录波启动报文tick时标,用于计算相对时间，仅动作报文有效，自检、变位等无效
    Uint16 quality;		        // 品质
    Uint8 event_type;		    // 用于PMU识别事件类型，由Uint16改为Uint8
    Uint8 associated_num;		// 关联数据个数
    Uint16 associated_index[MAX_DATA_NUM_PER_EVENT];	    // 关联数据索引值
    IN_VALUE associated_data[MAX_DATA_NUM_PER_EVENT];       // 关联数据实际值
    Uint16 nop[8];//预留位置，新增
    char desc[3][DESC_MAX_NUM];//文字描述，新增
    char desc_data[MAX_DATA_NUM_PER_EVENT][3][DESC_MAX_NUM];// 关联数据文字描述，新增
} EVENT_WITH_DATA_CONTENT_RSV;

// 带值报文完整报文区
typedef struct
{
    EVENT_HEADER header;
    EVENT_WITH_DATA_CONTENT_RSV content[1];// 报文次数由参数分配
} EVENT_WITH_DATA_FILE_RSV;

//////////////////////////////////////////// SDRAM中操作报告的数据结构//////////////////////////////////////////////////
// 遥控(调)报文内容
typedef struct 
{
    struct timeval rpt_time;	// 报文时间
    Uint16 rpt_item_no;			// 每个条目一个的序号
    Uint16 item_index;			// 引用表中序号
    Uint16 console_id;			// 后台ID号
    Uint8  comm_id;				// 规约ID号: 1-IEC103 2-IEC61850 3-LCD
    Uint8  ctrl_loc;			// 控制位置: 0-OWS(本地监控) 1-GWS(远方监控) 2-AUTO 3-LOCAL(就地)
    Uint8  ykyt_no;				// 遥控(调)序号: 同一次操作的请求和应答序号相等
    Uint8  cmd_type;			// 命令类型: 1-选择 2-执行 3-取消
    Uint8  cmd;					// 遥控(调)命令
    Uint8  add_cause;			// 执行结果
    float  ctrl_value;			// 遥调设置值
    Uint8  his_flag:1;          // 历史报告标志
    Uint8  nop[7];              // 预留位置，新增
    Uint8  yk_type:1;			// 遥控命令类型 0-分合 1-升降停
    Uint8  nop1[3];             // 预留位置，新增
    char desc[3][DESC_MAX_NUM]; //文字描述，新增
} YKYT_CONTENT_RSV;

typedef struct
{
    YKYT_HEADER header;
    YKYT_CONTENT_RSV content[1];	// 报文次数由参数分配
} YKYT_FILE_RSV;
/*********************************************************************/
#define CHAN_SUPERV_MAX_NUM           16
// 通道自检报文内容部分
typedef struct
{
    Uint32 rpt_time_s;// 报文时间s
    Uint16 rpt_time_ms;// 报文时间ms
    Uint16 rpt_nof_no;// 报文序号
    Uint16 value[CHAN_SUPERV_MAX_NUM];
}CHAN_SUPERV_CONTENT;

// 通道自检报文SRAM完整报文区
typedef struct
{
    EVENT_HEADER header;
    CHAN_SUPERV_CONTENT content[1];// 报文次数由参数分配
} CHAN_SUPERV_FILE;

#define CHAN_STATISTIC_MAX_NUM        16
// 通道统计报文内容部分
typedef struct
{
    Uint32 rpt_time_s;// 报文时间s
    Uint16 rpt_time_ms;// 报文时间ms
    Uint16 rpt_nof_no;// 报文序号
    Uint32 value[CHAN_STATISTIC_MAX_NUM];
}CHAN_STATISTIC_CONTENT;

// 通道统计报文SRAM完整报文区
typedef struct
{
    EVENT_HEADER header;
    CHAN_STATISTIC_CONTENT content[1];// 报文次数由参数分配
} CHAN_STATISTIC_FILE;

#ifdef __cplusplus
}
#endif

#endif /* _EventExtern_H */

