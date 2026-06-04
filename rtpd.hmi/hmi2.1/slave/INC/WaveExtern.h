
/*****************************************************************************************************
 考虑到61850对文件的读取必须使用COMTRADE格式，考虑空间及保密措施，在本地存储情况下，对外部分存储为BIN的COMTRADE格式，
 调试部分存储为内部格式。定值及ANALOG最大值存储为内部格式。
*****************************************************************************************************/

#ifndef _WaveExtern_H
#define _WaveExtern_H

#include "uapcslave.h"
// ------------以下内容全部放于SRAM中---------


#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************/
#define WAVE_STRUCT_CHG_COUNT 5    // 如果录波对应的结构体大小或者内容顺序改变，该值增1。从而删除所有波形及报告
                                   // 包括WAVE_FILE、WAVE_HEADER、WAVE_CONTENT和WAVE_FILE_CTRL、WAVE_INFO和"wavNOF.val"、"wavFAN.val"

// 波形头部分(控制部分)，本结构体定义一定要和COMMON_FILE_HEADER结构体保持兼容！！！
typedef struct
{
    Uint16 wave_addr;           // 当前最新的(待写入的文件指针)
    Uint16 wave_gate;           // 波形门限(当前波形文件个数. 由于每个波形大小不同,且NANDFLASH的损坏,因而有变化)
    Uint16 wave_num;            // 可以存储的波形总数 (根据所录内容及波形深度和NANDFLASH大小2个定值计算后获得)
    Uint16 wave_no;             // 当前录波编号
    Uint8  sys_reserved[8];     // 系统保留，不能用于扩充私有信息。应注意与COMMON_FILE_HEADER的相应定义保持一致
    Uint16 analog_user_num;     // 非调试模拟量通道个数
    Uint16 bin_user_num;        // 非调试开关量通道个数
    Uint16 analog_debug_num;    // 调试模拟量通道个数
    Uint16 bin_debug_num;       // 调试开关量通道个数
    Uint16 rec_set_total_num;   // 所录定值为除内部参数组外的其余所有组定值
    Uint16 reserved[3];         // 私有保留，可以根据需要增加定义
    Uint32 nof_dot_max_num;     // 最大录波点数
    Uint32 crc_rpt;             // 装置动作报告相关crc,实际与动作报告中的crc一致，为防止不同进程交叉设置属性，分别在WAVE和EVENT设置改CRC
    Uint32 crc_wave;            // 装置波形相关crc
    Uint32 crc_fault_info;      // 装置故障信息相关crc
    Uint32 crc_pretrig_info;    // 装置故障前模拟量相关crc
    Uint16 nop[6];              // 私有保留，可以根据需要增加定义
    //Uint16 p_rpt_gate_ld[16];   // 报文门限，方便，按照LD维护
    //Uint16 p_rpt_nof_no_ld[16]; // 报文序号，按照LD维护
    //Uint16 p_rpt_item_no_ld[16];// 每个条目一个的序号,不清零，按照LD维护
} WAVE_HEADER;

// 一个FAN包含信息
typedef struct
{
    Uint32 wave_start;// 记录本fan录波的起始点
    Uint32 wave_end;// 记录本fan录波的结束点
    Uint32 fan_start_time_s;// 本fan开始的绝对时间s
    Uint16 fan_start_time_ms;// 本fan开始的绝对时间ms
    Uint16 com_port_sended; // 是否某个bit对应的103端口已经发送
    Uint16 freq;// 当前fan的录波频率
    Uint16 nof;
    Uint16 fan;// 记录当前fan块对应的全局fan
//  Uint8 sof;
//  Uint8 nop[5];
} WAVE_FAN;

#define WAVE_FAN_MAX          32

typedef struct
{
    char   wave_file_name[64];// 波形无效则文件名为空
    Uint32 rec_total_dot_num;// 录波总点数
    Uint32 trip_rpt_sended;// 本波形对应的动作报文已经上送过(103或其他规约使用)
    Uint32 trip_rpt_sended_61850;// 本波形对应的动作报文已经上送过(61850规约使用)
    Uint32 com_port_sended;// 用于文件传输波形时，以NOF为单位
    Uint32 nof_triger_htm_ticks;// 录波开始时的htm_ticks值
    Uint32 nof_wave_time_s;// 录波开始时间(包含录波前周波数的时间)
    Uint32 nof_trig_time_s;// 录波触发时间(不包含录波前周波数的时间)
    Uint32 nof_end_time_s;// 录波结束时间(包含录波前周波数的时间)
    Uint16 nof_wave_time_ms;// 录波开始时间(包含录波前周波数的时间)
    Uint16 nof_trig_time_ms;// 录波触发时间(不包含录波前周波数的时间)
    Uint16 nof_end_time_ms;// 录波结束时间(包含录波前周波数的时间)
    Uint16 trip_start;// 指向当前波形的动作报文的起始值
    Uint16 trip_end;// 指向当前波形的动作报文的结束值
    Uint16 selfsuperv_start;// 指向当前波形的自检报文的起始值
    Uint16 selfsuperv_end;// 指向当前波形的自检报文的结束值
    Uint16 binchg_start;// 指向当前波形的变位报文的起始值
    Uint16 binchg_end;// 指向当前波形的变位报文的结束值
    Uint16 pulse_start;// 指向当前波形的PULSE报文的起始值
    Uint16 pulse_end;// 指向当前波形的PULSE报文的结束值
    Uint16 nof;// 记录当前的nof号
    Uint16 fault_rpt_no;// 波形对应故障报文的序号（波形区间内第一个动作报文）
    Uint8 wave_fan_num;// 一次波形对应的fan总数
    Uint8 fault_info_valid;// 故障信息有效标识
    Uint8 trip_lock:1;// 本次波形对应的动作报告是否已经锁存
    Uint8 send_state:1;// 是否已经通过TCP自定义协议发送给陈宏君编写的后台client软件 1:已经发送，0:还未发送
    Uint8 wave_extract:1;// 是否有波形抽取
    Uint8 gentest_flag:1;// 是否为测试录波
    Uint8 history_rpt_flag:1;// 是否为历史波形1:历史波形,对应动作报告已变化;0:正常波形
    Uint8 history_wave_flag:1;// 是否为历史波形1:历史波形,对应波形通道已变化;0:正常波形
    Uint8 history_fault_info_flag:1;// 是否为历史波形1:历史波形,对应故障信息已变化;0:正常波形
    Uint8 history_pretrig_info_flag:1;// 是否为历史波形1:历史波形,对应断面信息已变化;0:正常波形
    //Uint16 rpt_nof_no_ld;// 报文序号，按照LD维护
    //Uint16 rpt_item_no_ld;// 每个条目一个的序号,不清零，按照LD维护
    //Uint8 no_ld;// ld号,范围0~15
    //Uint8 nop[15];
} REC_WAVE_CONTENT;
// 波形信息内容部分(包含了故障信息)
typedef struct
{
    char   wave_file_name[64];// 波形无效则文件名为空
    Uint32 rec_total_dot_num;// 录波总点数
    Uint32 trip_rpt_sended;// 本波形对应的动作报文已经上送过(103或其他规约使用)
    Uint32 trip_rpt_sended_61850;// 本波形对应的动作报文已经上送过(61850规约使用)
    Uint32 com_port_sended;// 用于文件传输波形时，以NOF为单位
    Uint32 nof_triger_htm_ticks;// 录波开始时的htm_ticks值
    Uint32 nof_wave_time_s;// 录波开始时间s(包含录波前周波数的时间)
    Uint32 nof_trig_time_s;// 录波触发时间s(不包含录波前周波数的时间)
    Uint32 nof_end_time_s;// 录波结束时间s(包含录波前周波数的时间)
    Uint16 nof_wave_time_ms;// 录波开始时间ms(包含录波前周波数的时间)
    Uint16 nof_trig_time_ms;// 录波触发时间ms(不包含录波前周波数的时间)
    Uint16 nof_end_time_ms;// 录波结束时间ms(包含录波前周波数的时间)
    Uint16 trip_start;// 指向当前波形的动作报文的起始值
    Uint16 trip_end;// 指向当前波形的动作报文的结束值
    Uint16 selfsuperv_start;// 指向当前波形的自检报文的起始值
    Uint16 selfsuperv_end;// 指向当前波形的自检报文的结束值
    Uint16 binchg_start;// 指向当前波形的变位报文的起始值
    Uint16 binchg_end; // 指向当前波形的变位报文的结束值
    Uint16 pulse_start; // 指向当前波形的PULSE报文的起始值
    Uint16 pulse_end;// 指向当前波形的PULSE报文的结束值
    Uint16 nof;// 记录当前的nof号
    Uint16 fault_rpt_no;// 波形对应故障报文的序号（波形区间内第一个动作报文）
    Uint8  wave_fan_num; // 一次波形对应的fan总数
//  Uint8  fault_info_valid;// 故障信息有效标识
    Uint8  trip_lock:1;// 本次波形对应的动作报告是否已经锁存
    Uint8  send_state:1;// 是否已经通过TCP自定义协议发送给陈宏君编写的后台client软件 1:已经发送，0:还未发送
    Uint8  wave_extract:1;// 是否有波形抽取
    Uint8  gentest_flag:1;// 是否为测试录波
    Uint8  history_rpt_flag:1;// 是否为历史波形1:历史波形,对应动作报告已变化;0:正常波形
    Uint8  history_wave_flag:1;// 是否为历史波形1:历史波形,对应波形通道已变化;0:正常波形
	Uint8  history_fault_info_flag:1;// 是否为历史波形1:历史波形,对应故障信息已变化;0:正常波形
    Uint8  history_pretrig_info_flag:1;// 是否为历史波形1:历史波形,对应断面信息已变化;0:正常波形
    //Uint16 rpt_nof_no_ld;// 报文序号，按照LD维护
    //Uint16 rpt_item_no_ld;// 每个条目一个的序号,不清零，按照LD维护
    //Uint8  no_ld;// ld号,范围0~15
    //Uint8  nop[15];
//  IN_VALUE fault_info[FAULT_INFO_MAX];// 故障信息
    WAVE_FAN wave_fan[WAVE_FAN_MAX];// 最大支持FAN个数,由于被其他结构体包含,故不好再动态分配
} WAVE_CONTENT;

// SRAM完整波形控制区
typedef struct
{
    WAVE_HEADER header;
#ifdef PCS996
    REC_WAVE_CONTENT content[1];
#else
    WAVE_CONTENT content[1];
#endif
} WAVE_FILE;

/*********************************************************************/
// 波形抽取波形头部分(控制部分)
typedef struct
{
    Uint16 wave_addr;// 当前最新的(待写入的文件指针)
    Uint16 wave_gate;// 波形门限(当前波形文件个数. 由于每个波形大小不同,且NANDFLASH的损坏,因而有变化)
    Uint16 wave_num;// 可以存储的波形总数 (根据所录内容及波形深度和NANDFLASH大小2个定值计算后获得)
} EXTRACT_WAVE_HEADER;

typedef struct
{
    char file_name[64];
    Uint32 nof_end_time_s;// 录波结束时间s(包含录波前周波数的时间)
    Uint16 nof_end_time_ms;// 录波结束时间ms(包含录波前周波数的时间)
    Uint16 fault_no_61850;// 给61850用的故障序号，每增加一个抽取波形，则加1
} EXTRACT_FILE_CONTENT;

// SRAM完整抽取波形控制区
typedef struct
{
    EXTRACT_WAVE_HEADER header;
    EXTRACT_FILE_CONTENT content[1];// 波形信息次数由参数分配,此值也决定了在NANDFLASH空间范围内的最大NOF录波次数（即实际由于FLASH空间限制，最大次数比该参数小）
} EXTRACT_WAVE_FILE;

/*********************************************************************/
// 复合文件结构定义（包含多个子文件内容）
// 文件头部分(控制部分)
#define SUB_FILE_MAX_NUM        16      // 最大子文件个数
// 暂态录波复合文件结构定义
#define SUB_FILE_VALID_NUM      8       // 实际子文件个数，变化时增加

// 暂态录波复合文件中的子文件索引号
#define SUB_FILE_INDEX_APP      0       // 录波相关的WAVE_CONTENT
#define SUB_FILE_INDEX_SET      1       // 录波时的所有定值当前值
#define SUB_FILE_INDEX_MAX      2       // 录波通道最大值及调试通道比例系数
#define SUB_FILE_INDEX_TRP      3       // 录波过程中的条目动作报文记录
#define SUB_FILE_INDEX_SEL      4       // 录波过程中的条目自检报文记录
#define SUB_FILE_INDEX_BIN      5       // 录波过程中的条目变位报文记录
#define SUB_FILE_INDEX_PUL      6       // 录波过程中的条目脉冲报文记录
#define SUB_FILE_INDEX_PSV      7       // 录波启动时刻的用户开关量状态值

typedef struct
{
    Uint32 file_addr;                           // 子文件内容在整个复合文件中的偏移地址(字节单位)
    Uint32 file_length;                         // 子文件文件的内容长度(字节单位)
    Uint32 crc_cmp;                             // 记录波形时刻的对应报告crc
    Uint8  nop[12];                             // 备用信息
    char   ext_name[7];                         // 用于存储子文件的扩展名，子文件的主文件名与复合文件的主文件名相同
    Uint8  check_code;                          // 求和校验码，SUB_FILE_HEADER的全部内容按字节累加后应为0xFF
} SUB_FILE_HEADER;

typedef struct
{
    Uint16 lead_flag;                           // 固定等于0xEB90
    Uint8  file_max_num;                        // 固定等于SUB_FILE_MAX_NUM
    Uint8  file_valid_num;                      // 等于SUB_FILE_VALID_NUM
    Uint32 header_length;                       // 头部区域长度(字节单位) = sizeof(SUB_FILE_HEADER)*SUB_FILE_MAX_NUM + 16;
    Uint32 content_length;                      // 内容区域长度(字节单位)
    Uint32 total_length;                        // 文件总长度(字节单位)   
    SUB_FILE_HEADER file_info[SUB_FILE_MAX_NUM];// 复合文件的文件头部分
} COMP_FILE_HEADER;

/*********************************************************************/
// 动态长录波
// SRAM文件头部分(控制部分)
typedef struct
{
    Uint16 file_addr;
    Uint16 file_gate;
    Uint16 file_num;
} DYNAREC_FILE_HEADER;

#define DYNAREC_FILE_NAME_LENGTH 13
typedef struct
{
    char file_name[DYNAREC_FILE_NAME_LENGTH];
} DYNAREC_FILE_CONTENT;

// SRAM完整波形控制区
typedef struct
{
    DYNAREC_FILE_HEADER header;
    DYNAREC_FILE_CONTENT content[1];
} DYNAREC_FILE;

extern int getSubFileHeader(FILE* fp, Uint8 subfile_index, SUB_FILE_HEADER *p_subfile_header);
extern int getSubFileContent(FILE* fp, SUB_FILE_HEADER subfile_header, char *p_content);
extern int getSubFileValid(FILE* fp, Uint8 subfile_index);

#ifdef __cplusplus
}
#endif

#endif /* _WaveExtern_H */

