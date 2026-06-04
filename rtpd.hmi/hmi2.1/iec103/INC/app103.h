
#ifndef _App103_H
#define _App103_H

#include <pthread.h> 

#include "uapcslave.h"
#include "asdu.h"
#include "WaveExtern.h"
#include "HMISub.h"
#include "app103ZJ.h"
#include "fd103.h"
#include "listbuf.h"

#define IEC103_VSQ              0x81        // 可变结构限定词


#define COT_DBG                 0x80        // 内部通信或调试的传送原因
#define TYP_DBG                 0xA0        // 调试的类型标识

#define LIST_BUF_FRAME_NUM_MAX  2048

#define TIMER_MS                500

#define TELE_OVERTIME           30000       // 遥控、遥调超时时间30s
#define TELECTRL_OVERTIME_NUM   (TELE_OVERTIME/TIMER_MS)

#define EXPORT_OVERTIME         30000       // 出口传动超时时间30s
#define EXPORT_OVERTIME_NUM     (EXPORT_OVERTIME/TIMER_MS)


#define GS_WR_TIME              30          // 修改定值时间30分钟
#define GS_GROUP_FRAME          4           // 每帧通用分类服务的条目数 4*(2+1+3+50)+16<256  50为NAME_STRING_LEN

#define GS_WRITE_NUM_MAX        512         // 一次写定值的最大个数

#define SETGROUP_REMOTE_MODIFY  0x04           // 本组定值允许后台修改

enum IEC103_WAVE_LIST
{
    IEC103_WAVE_LIST_GI,
    IEC103_WAVE_LIST_SPON,
    IEC103_WAVE_LIST_REQ,
    IEC103_WAVE_LIST_GDWK219,
    IEC103_WAVE_LIST_END
};

#define IEC103_FILE_TRANS_INF_DYNAREC  201

// 调试通信命令定义
#define DBG_FUNFIRST               0x80                    // 第一个命令
#define DBG_RSTBOARD               (DBG_FUNFIRST+0x00)     // 复位插件
#define DBG_RDCPUTYP               (DBG_FUNFIRST+0x01)     // 读取CPU类型
#define DBG_CLRREPORT              (DBG_FUNFIRST+0x02)     // 清除报告
#define DBG_ERSFLASH               (DBG_FUNFIRST+0x03)     // 擦除FLASH
#define DBG_TRIPMATRIX             (DBG_FUNFIRST+0x04)     // 跳闸矩阵说明
#define DBG_ACCINF                 (DBG_FUNFIRST+0x05)     // 读取所有扰动通道号
#define DBG_LOGICGIN               (DBG_FUNFIRST+0x06)     // 中间变量说明
#define DBG_TRIPSETS               (DBG_FUNFIRST+0x07)     // 跳闸时定值数值
#define DBG_PRTWAVEPRAM            (DBG_FUNFIRST+0x08)     // 打印波形通道的设定与读取
#define DBG_PRINTCMD               (DBG_FUNFIRST+0x09)     // 打印命令
#define DBG_OUTTIME                (DBG_FUNFIRST+0x0A)     // 读出时间
#define DBG_OUTLIGHT               (DBG_FUNFIRST+0x0B)     // 读出信号灯状态
#define DBG_RPTVALID               (DBG_FUNFIRST+0x0C)     // 报文有效性查询
#define DBG_RPTCALL                (DBG_FUNFIRST+0x0D)     // 报告召唤和发送
#define DBG_GENERICEXT             (DBG_FUNFIRST+0x0E)     // 读取通用分类服务扩展 KOD=原始描述（可能随定值改变的描述，现用于母差）
#define DBG_COMBOXGROUP            (DBG_FUNFIRST+0x0F)     // 读取分组信息
#define DBG_READBUF                (DBG_FUNFIRST+0x10)     // 读取内存数据
#define DBG_WRITEBUF               (DBG_FUNFIRST+0x11)     // 向内存写入数据
#define DBG_DEBUGCMD               (DBG_FUNFIRST+0x12)     // 调试运行命令
#define DBG_CONTINUESHOW           (DBG_FUNFIRST+0x13)     // 读取连续显示包含的全部GIN
#define DBG_PHASEMATRIX            (DBG_FUNFIRST+0x14)     // 相别矩阵查询
#define DBG_CHECKCRC               (DBG_FUNFIRST+0x15)     // 读取校验和
#define DBG_REALGIN                (DBG_FUNFIRST+0x16)     // 读取实时数据包含的GIN
#define DBG_NOF_FAN                (DBG_FUNFIRST+0x17)     // 读取某次动作报文NOF所包含的FAN
//#define DBG_COMTRADE_FILE_LIST     (DBG_FUNFIRST+0x20)     // 读取当前暂态文件列表（以文件名上送）
#define DBG_DYNAREC_FILE_LIST      (DBG_FUNFIRST+0x21)     // 读取当前动态文件列表（以文件名、文件大小上送）
#define DBG_PMU_EVENT_ID           (DBG_FUNFIRST+0x22)     // 读取当前PMU事件ID（动作条目报文区间）
#define DBG_PMU_COMTRADE_DIR       (DBG_FUNFIRST+0x23)     // 读取当前暂态文件列表区间（以文件名上送）
#define DBG_PMU_COMTRADE_FILE      (DBG_FUNFIRST+0x24)     // 读取当前暂态文件内容区间
#define DBG_PMU_TRIGGER_WAVE       (DBG_FUNFIRST+0x25)     // PMU触发录波
#define DBG_CURRENT_RPTNO          (DBG_FUNFIRST+0x26)     // 报文最新编号
#define DBG_REC_FAULT_BRIEFING     (DBG_FUNFIRST+0x27)     // 录波器故障简报召唤和发送
#define DGB_FUNMAX                 (DBG_PMU_TRIGGER_WAVE-DBG_FUNFIRST+1)


#define RDWR_BUF_LENGTH                 0xe0            // 每次最多发送或接收0xe0个内存数据字节
#define TRIP_MATRIX_BIT                 16              // 跳闸矩阵的总位数
#define DBG_RPT_VALID_MAX               32              // 每帧发送有效报告发送最大个数
#define DBG_RPT_UNIT_MAX                32              // 每帧发送报告发送bit最大个数
#define DBG_PHASE_MATRIX_UNIT_MAX       64              // 每帧发送相别矩阵最大个数
#define DBG_CONTINUE_SHOW_MAX           1024            // 连续显示最多可能包含GIN的总个数
#define DBG_CONTINUE_SHOW_UNIT_MAX      64              // 每帧发送连续显示最大GIN个数
#define DBG_ACC_INF_UNIT_MAX            64              // 每帧发送连续显示最大通道个数
#define DBG_GROUP_PROPERTY_PAGE_MAX     256             // 全部组最多可能的分组数
#define DBG_GROUP_COMBOX_MAX            32              // 最多可能的分组后每组最多包含的GIN标题个数
#define DBG_LOGIC_GIN_UNIT_MAX          4               // 每帧发送中间变量最大字数
#define DBG_TRIP_SET_UNIT_MAX           16              // 每帧发送保护动作时保护定值最大个数
#define DBG_RAW_DESCRIP_UNIT_MAX        4               // 每帧发送读取原始描述最大字数

#define GET_EWAVE_APP_FIRST_FRAME_BIT   0x80            // 应用层起始帧
#define GET_EWAVE_APP_CONT_BIT          0x40            // 应用层后续帧

// 地区103规约标志 PROTOCAL_TYPE_103
#define PT103_ZJ                        0x0001          // 浙江网络103(类104链路)
#define PT103_HD                        0x0002          // 华东网络103(类104链路)
#define PT103_GD                        0x0004          // 广东网络103
#define PT103_GDWK                      0x0008          // 广东稳控103(类104链路)

#define PT103_104LINK                   (PT103_ZEJIANG|PT103_HUADONG|PT103_GDWK)                // 使用类104链路的地区103规约


// 通用分类数据组类型定义
#define GSDT_UNDEF                      0               // 未定义
#define GSDT_TRIP                       1               // 动作元件
#define GSDT_SELFSUPERV                 2               // 装置自检
#define GSDT_BINARY                     3               // 遥信
#define GSDT_TELEMETER                  4               // 遥测
#define GSDT_TELECTRL                   5               // 遥控
#define GSDT_TELEREGULATE               6               // 遥调
#define GSDT_ENABLE_VBI                 7               // 软压板
#define GSDT_ENABLE_BI                  8               // 硬压板
#define GSDT_MEASURE                    9               // 测量
#define GSDT_SETTING                    10              // 定值
#define GSDT_PARAMETER                  11              // 参数
#define GSDT_FAULTINFO                  12              // 故障信息
#define GSDT_SETTING_GROUP              13              // 定值区号
#define GSDT_DISTURB_ANA                14              // 扰动数据模拟量
#define GSDT_DISTURB_BIN                15              // 扰动数据开关量
#define GSDT_DISTURB_BIN_DBG            16              // 扰动数据开关量调试级
#define GSDT_EXPORT                     17              // 出口传动
#define GSDT_EQUIP_DESC                 18              // 装置描述
#define GSDT_EXTENDED_OUTPUT            19              // 扩展输出
#define GSDT_TELEPLUSE                  20              // 遥脉
#define GSDT_TEST_OP                    21              // 接地试跳遥控
#define GSDT_TEST_ZPG                   22              // 接地选线数据

#define GSDT_MATRIX_DESC                23              // 跳闸矩阵位描述
#define GSDT_DEVICE_LOGS                24              // 装置日志(运行报告)
#define GSDT_COMMON_APP                 25              // 通用引用表

#define GSDT_TRIP_ZJ                    26              // 浙江规约保护事件
#define GSDT_PICKUP_CHG_ZJ              27              // 浙江规约启动变位
#define GSDT_PRINT_PAGE_ZJ              28              // 浙江打印分页
#define GSDT_SECTION_MODE_GDWK          29              // 断面运行方式
#define GSDT_SECTION_DESC_GDWK          30              // 断面方式描述
#define GSDT_DBG_VER                    31              // 调试接口信息
///////////////////////// 以下为选配内容 ///////////////////////////////
#define GSDT_EVENT_WITH_DATA            32              // 带值报告
#define GSDT_EWD_DATA                   33              // 带值报告关联数据
#define GSDT_TELESTEP                   34              // 档位，目前档位中的内容仅考虑调档内容，不考虑水位等信息，即对应引用表中的内容均可采用歩位置上送

///////////////////////// 以下为最大化点表确定后新加内容，采用固定分配的策略(与2.0的全分配规则保持一致) ///////////////////////////////
#define GSDT_FIX_EWD                    81              // 带值报告，普通
#define GSDT_FIX_EWD_TRP                82              // 带值报告，动作
#define GSDT_FIX_EWD_ALM                83              // 带值报告，自检
#define GSDT_FIX_EWD_CHG                84              // 带值报告，变位
#define GSDT_FIX_TELESTEP               184             // 档位，目前档位中的内容仅考虑调档内容，不考虑水位等信息，即对应引用表中的内容均可采用歩位置上送
#define GSDT_FIX_EWD_DATA               216             // 带值报告数据216~219

#define GS_GROUP_START_USER             1               // 未分配的用户级信息开始组（0组未用）
#define GS_GROUP_SETTING_GROUP          220             // 如果有XML文件时定值区号组固定220；如果无XML文件，定值区号组仍然顺序形成
#define GS_GROUP_START_DBG              221             // 调试级信息开始组

#define EQUIP_DESC_IDX_NUM              16              // 装置描述组条目个数（实际目前用了8个）
#define SETTING_GROUP_IDX_NUM           2               // 定值区号组条目个数
#define RUN_SETTING_GROUP_IDX           0               // 运行定值区号条目索引
#define EDIT_SETTING_GROUP_IDX          1               // 编辑定值区号条目索引
#define DBG_VER_IDX_NUM                 1               // 调试接口信息条目个数

#define XML_PARSE_ERR_NUM_MAX           16              // 解析XML文件最大出错个数，超出直接报错返回


//内部FUN INF定义
#define INNER_FUN_START                 70              // 103内部起始FUN
#define INNER_FUN_END                   89              // 103内部结束FUN

#define COMM_RST_INF                    0x13            // 通信复归INF号
#define RECORD_UDP_INF                  0x28            // 录波器UDP上送开关INF号
#define NUM_SETGRP_INF                     4            // 泰国103定值区号支持4个
#define SETGRP1_INF                     0x17            // 泰国103定值区号1
#define SETGRP2_INF                     0x18            // 泰国103定值区号2
#define SETGRP3_INF                     0x19            // 泰国103定值区号3
#define SETGRP4_INF                     0x1a            // 泰国103定值区号4
// ----------------------------------------------------------------------------
//      Define for ASDUxx
// ----------------------------------------------------------------------------
// four octet binary time
typedef struct 
{
    Uint8 ms_l;
    Uint8 ms_h;
    Uint8 minu;                  // minutes (low 6 bits)
    Uint8 hour;                  // summer time (high 1 bits), hour(low 5 bits)
} FOUR_TIME;

//  // seven octet binary time  // 已经在HMISub.h中定义
//typedef struct {
//  //   short int ms;  milliseconds
//    Uint8 ms_l;
//    Uint8 ms_h;
//    Uint8 minu;                    // minutes (low 6 bits)
//    Uint8 hour;                    // summer time (high 1 bits), hour(low 5 bits)
//    Uint8 date;                    // week (high 3 bits), date (low 5 bits)
//    Uint8 month;               // month (low 4 bits)
//    Uint8 year;                    // year (low 7 bits)
//} SEVEN_TIME;

// short-circuit location
typedef struct 
{
    Uint8 low;                   // short-circuit location, fraction low byte
    Uint8 mid;                   // short-circuit location, fraction low byte
    Uint8 high;                  // short-circuit location, fraction low byte
    Uint8 exp;                   // short-circuit location, fraction low byte
} R32_23;


// 控制方向
typedef struct
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    char data[244];      // 256-(6+2+4)
} ASDU_103;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    SEVEN_TIME s_time;    // seven octet binary time
} ASDU6; // ASDU6两个方向都使用

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 scn;            // scan number
} ASDU7;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 ngd;            // number of generic data sets
    char data[240];
} ASDU10;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
} ASDU50_A;

typedef struct 
{
    Uint8 data_low;       // low
    Uint8 data_high;      // high
} ASDU50_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 qcc;            // control information
    Uint8 rii;            // return information identifier
} ASDU88;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
} ASDU36_A;

typedef struct 
{
    Uint8 cr[4];          // data
    Uint8 cp8;            // {SQ,CY,CA,IV}
} ASDU36_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 dcc;            // control information
    Uint8 rii;            // return information identifier
} ASDU64;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 ccc;            // control information
    Uint8 rii;            // return information identifier
} ASDU67;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 file_num_l;
    Uint8 file_num_h;
} ASDU19_A;

typedef struct 
{
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 nof_l;
    Uint8 nof_h;
    char file_name[40];
    SEVEN_TIME fault_time;
} ASDU19_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 dco;
    Uint8 rii;
} ASDU20;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 zero;
    Uint8 too;
    Uint8 tov;
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 acc;
} ASDU24_25;


// 监视方向
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 dpi;            // double-point information
    FOUR_TIME f_time;     // four octet binary time
    Uint8 sin;            // supplementary
} ASDU1;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 dpi;            // double-point information
    Uint8 ret_l;
    Uint8 ret_h;
    Uint8 fan_l;
    Uint8 fan_h;
    FOUR_TIME f_time;     // four octet binary time
    Uint8 sin;            // supplementary
} ASDU2;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 mea_BI_l;       // measurand phase B current
    Uint8 mea_BI_h;
    Uint8 mea_ABV_l;      // measurand phase AB voltage
    Uint8 mea_ABV_h;
    Uint8 mea_P_l;        // measurand power P
    Uint8 mea_P_h;
    Uint8 mea_Q_l;        // measurand power Q
    Uint8 mea_Q_h;
} ASDU3;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    R32_23 scl;           // short-circuit location
    Uint8 ret_l;          // relative time
    Uint8 ret_h;
    Uint8 fan_l;          // fault number
    Uint8 fan_h;
    FOUR_TIME f_time;     // four octet binary time
} ASDU4;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 col;            // compatibility level
    Uint8 asc[8];         // manufacturer name
    Uint8 free[4];        // free assignment
} ASDU5;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 scn;            // scan number
} ASDU8;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 mea_AI_l;       // measurand phase A current
    Uint8 mea_AI_h;
    Uint8 mea_BI_l;       // measurand phase B current
    Uint8 mea_BI_h;
    Uint8 mea_CI_l;       // measurand phase C current
    Uint8 mea_CI_h;
    Uint8 mea_AV_l;       // measurand phase A voltage
    Uint8 mea_AV_h;
    Uint8 mea_BV_l;       // measurand phase B voltage
    Uint8 mea_BV_h;
    Uint8 mea_CV_l;       // measurand phase C voltage
    Uint8 mea_CV_h;
    Uint8 mea_P_l;        // measurand power P
    Uint8 mea_P_h;
    Uint8 mea_Q_l;        // measurand power Q
    Uint8 mea_Q_h;
    Uint8 mea_f_l;        // measurand frequency f
    Uint8 mea_f_h;
} ASDU9;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 ngd;            // number of generic data sets
} ASDU10_A;

typedef struct 
{
    Uint8 gin_l;          // generic identification number
    Uint8 gin_h;
    Uint8 kod;            // kind of description
    Uint8 gdd_type;       // generic data description, datatype
    Uint8 gdd_size;       // generic data description, datasize
    Uint8 gdd_num;        // generic data description, datanumber (high 7 bits), CONT
// followed by 8*gdd_size*gdd_num bits
} ASDU10_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 gin_l;          // generic identification number
    Uint8 gin_h;          // generic identification number
    Uint8 nde;            // number of description element
} ASDU11_A;

typedef struct 
{
    Uint8 kod;            // kind of description
    Uint8 gdd_type;       // generic data description, datatype
    Uint8 gdd_size;       // generic data description, datasize
    Uint8 gdd_num;        // generic data description, datanumber (high 7 bits), CONT
// followed by 8*gdd_size*gdd_num bits
} ASDU11_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;
    Uint8 nog;
    struct
    {
        Uint8 gin_l;
        Uint8 gin_h;
        Uint8 kod;
    } data[80];
} ASDU21;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
} ASDU23_A;

typedef struct 
{
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 sof;            // status of fault, (high 4 bits) (OTEV TEST TM TP)
    SEVEN_TIME s_time;    // seven octet binary time
} ASDU23_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 unused1;        // unused
    Uint8 unused2;        // unused
    Uint8 tov;            // type of disturbance value
    Uint8 fan_l;          // fault number
    Uint8 fan_h;
    Uint8 nof_l;          // number of grid faults
    Uint8 nof_h;
    Uint8 noc;            // number of channels
    Uint8 noe_l;          // number of information elements of a channel
    Uint8 noe_h;
    Uint8 intvl_l;        // Interval between information elements
    Uint8 intvl_h;
    FOUR_TIME f_time;     // four octet binary time
} ASDU26;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 unused1;        // unused
    Uint8 unused2;        // unused
    Uint8 tov;            // type of disturbance value
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 acc;            // actual channel
    Uint8 rpv[4];         // rated primary value
    Uint8 rsv[4];         // rated secondary value
    Uint8 rfa[4];         // reference factor
} ASDU27;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 unused1;        // unused
    Uint8 unused2;        // unused
    Uint8 unused3;        // unused
    Uint8 fan_l;
    Uint8 fan_h;
} ASDU28;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 unused;         // information number
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 numot;          // number of tags
    Uint8 tap_l;
    Uint8 tap_h;
} ASDU29_A;

typedef struct 
{
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 dpi;            // double-point information
} ASDU29_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 unused1;        // information number
    Uint8 unused2;        // unused
    Uint8 tov;            // type of disturbance value
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 acc;            // actual channel
    Uint8 ndv;            // number of relevant disturbance values per ASDU
    Uint8 nfe_l;
    Uint8 nfe_h;
} ASDU30_A;

typedef struct 
{
    Uint8 sdv_l;          // single disturbance value
    Uint8 sdv_h;
} ASDU30_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 unused;         // information number
    Uint8 too;            // type of order
    Uint8 tov;            // type of disturbance value
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 acc;            // actual channel
} ASDU31;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 vti;            // 
    Uint8 qds;            // 
} ASDU38;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 vti;            // 
    Uint8 qds;            // 
    FOUR_TIME f_time;     // four octet binary time
} ASDU39;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // number of information
    Uint8 siq;            //IV NT BL SB 0 0 SPI
    Uint8 sin;            // SIN
} ASDU40;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // number of information
    Uint8 siq;            //IV NT BL SB 0 0 SPI
    FOUR_TIME f_time;     // four octet binary time
    Uint8 sin;            // SIN
} ASDU41;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
} ASDU41_A;

typedef struct 
{
    Uint8 inf;            // number of information
    Uint8 siq;            //IV NT BL SB 0 0 SPI
    FOUR_TIME f_time;     // four octet binary time
} ASDU41_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
} ASDU44_A;

typedef struct 
{
    Uint8 st_l;            // number of information
    Uint8 st_h;            // number of information
    Uint8 cd_l;            // IV NT BL SB 0 0 SPI
    Uint8 cd_h;            // IV NT BL SB 0 0 SPI
    Uint8 qds;           // four octet binary time
} ASDU44_B;

typedef struct 
{
    Uint8 type;
    Uint8 vsq;
    Uint8 cot;
    Uint8 com_addr;
    Uint8 fun;
    Uint8 inf;
} ASDU50;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 ngd;            // number of generic data sets
} ASDU100_A;

typedef struct 
{
    Uint8 gin_l;          // generic identification number
    Uint8 gin_h;
    Uint8 kod;            // kind of description
    Uint8 gdd_type;       // generic data description, datatype
    Uint8 gdd_size;       // generic data description, datasize
    Uint8 gdd_num;        // generic data description, datanumber (high 7 bits), CONT
    // followed by 8*gdd_size*gdd_num bits
} ASDU100_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 cmd;            // command
    char data[243];
} ASDU160;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 cmd;            // command
} ASDU160_A;


#define ASDU221_227_FILENAME_LENG  64
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 fnam_l;
    Uint8 fnam_h;
    Uint8 snam;
    Uint8 scq_afq;        // scq for 221,afq for 227
    char file_name[ASDU221_227_FILENAME_LENG];
    Uint8 content_len_l; // 帧长控制
    Uint8 content_len_h;
    Uint8 frame_cps_l;   // 流量控制
    Uint8 frame_cps_h;
} ASDU221_227;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
} ASDU222_A;

typedef struct 
{
    Uint8 fnam_l;
    Uint8 fnam_h;
    Uint8 flen_ll;
    Uint8 flen_lh;
    Uint8 flen_hl;
    Uint8 flen_hh;
    Uint8 sof;
    SEVEN_TIME s_time;
} ASDU222_B;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 fnam_l;
    Uint8 fnam_h;
    Uint8 flen_ll;
    Uint8 flen_lh;
    Uint8 flen_hl;
    Uint8 flen_hh;
    Uint8 frq;
} ASDU223;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 fnam_l;
    Uint8 fnam_h;
    Uint8 snam;
    Uint8 slen_ll;
    Uint8 slen_lh;
    Uint8 slen_hl;
    Uint8 slen_hh;
    Uint8 srq;
} ASDU224;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 fnam_l;
    Uint8 fnam_h;
    Uint8 snam;
    Uint8 dlen_l;
    Uint8 dlen_h;
} ASDU225;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 fnam_l;
    Uint8 fnam_h;
    Uint8 lsq;
} ASDU226;

//召唤文件列表
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 rii;
    Uint8 wave_type;      //文件类型 1-暂态全录波 2-暂态抽取录波 3-稳态录波 4-电能质量录波 5-PCS985试验录波 
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;    
} ASDU235;

//召唤文件列表应答
typedef struct
{        
    Uint8 com_addr;
    char file_name[40];                      //录波文件名，不含扩展名
    SEVEN_TIME file_time;
} ASDU236_CONTENT;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 rii;
    Uint8 cont;
    Uint8 list_num_l;
    Uint8 list_num_h;
    Uint8 wave_type;      //文件类型 1-暂态全录波 2-暂态抽取录波 3-稳态录波 4-电能质量录波 5-PCS985试验录波
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;
} ASDU236;

// 故障简报单条报文结构
typedef struct
{
    Uint8 rt_ll;		// 32位相对时间
    Uint8 rt_lh;
    Uint8 rt_hl;
    Uint8 rt_hh;
    Uint8 gin_l;		// 动作报文条目号低字节
    Uint8 gin_h;		// 动作报文条目号高字节
} TRIG_INFO;

//故障简报报文结构
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;
    Uint8 inf;
    Uint8 trig_info_num_l;
    Uint8 trig_info_num_h;
    TRIG_INFO trig_info[10];
    Uint8 nof_l;
    Uint8 nof_h;
    Uint8 rptno_l;
    Uint8 rptno_h;
    char file_name[40];           // 录波文件名，不含扩展名
    char faulty_bay_name[40];     // 故障(一次)设备名称（如线路名称）
    Uint8 faulty_phase_type;      // 故障相别及类型
    Uint8 trip_phase;             // 跳闸相别
    Uint8 location_distance[4];   // 故障测距（有名值）
    Uint8 location_percent[4];    // 故障测距（百分比）
    Uint8 voltage_dip[4];         // 电压跌落值（百分比）
    Uint8 fault_current[4];       // 最大故障电流
    Uint8 auto_reclose;           // 重合闸
    SEVEN_TIME trig_time;         // 故障时间CP56Time2a
    Uint8 extract_valid;          // 是否存在抽取文件
    Uint8 fault_keep_time_ll;     // 故障持续时间
    Uint8 fault_keep_time_lh;
    Uint8 fault_keep_time_hl;
    Uint8 fault_keep_time_hh;
} ASDU237;

typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 file_num_l;
    Uint8 file_num_h;
} ASDU247_A;

typedef struct 
{
    Uint8 gin_l;
    Uint8 gin_h;
    Uint8 nof_l;
    Uint8 nof_h;
    char file_name[40];
    SEVEN_TIME fault_time;
    Uint8 wave_type;      // 文件类型 1-暂态全录波 6-开机试验录波
} ASDU247_B;


typedef struct 
{
    Uint8 dpi;
    FOUR_TIME f_time;
    Uint8 sin;
} DATATYPE18;

typedef struct 
{
    Uint8 dpi;
    Uint8 ret_l;
    Uint8 ret_h;
    Uint8 fan_l;
    Uint8 fan_h;
    FOUR_TIME f_time;
    Uint8 sin;
} DATATYPE19;

typedef struct 
{
    Uint8 dpi;
    SEVEN_TIME s_time;
    Uint8 sin;
} DATATYPE203;

typedef struct 
{
    Uint8 dpi;
    Uint8 ret_l;
    Uint8 ret_h;
    Uint8 fan_l;
    Uint8 fan_h;
    SEVEN_TIME s_time;
    Uint8 sin;
} DATATYPE204;

typedef struct 
{
    R32_23 val;
    Uint8 ret_l;
    Uint8 ret_h;
    Uint8 fan_l;
    Uint8 fan_h;
    SEVEN_TIME s_time;
} DATATYPE205;

// 用于向调试软件上送增强型的动作报文信息
typedef struct 
{
    Uint8 dpi;
    Uint8 phase;        // 故障相别
    Uint8 ret_ll;       // 相对时间，四个字节
    Uint8 ret_lh;
    Uint8 ret_hl;
    Uint8 ret_hh;
    Uint8 fan_l;        // 故障号，两个字节       
    Uint8 fan_h;
    Uint8 rpt_no_l;     // 整组报文序号，两个字节
    Uint8 rpt_no_h;
    SEVEN_TIME s_time;
    Uint8 sin;
    Uint8 nop[6];
} DATATYPE214;

//--------------------------------------------
typedef struct
{
    double *p_analog_max;            // 最大值
    double *p_analog_buf;
    double *p_analog_coef_a;
    double *p_analog_coef_b;
    double *p_analog_primary;       // 一次值  
    double *p_analog_secondary;     // 二次值
    Uint8 *p_comtrade_base;        // 当前波形的一二次值标志
    Uint16 *p_user_bin_buf;
    Uint16 *p_debug_bin_buf;
    VALUE  *p_set_buf;
    WAVE_CONTENT content;
} NFLASH_WAVE_DATA;

typedef struct 
{
    Uint16 gin;
    Uint8 kod;
    Uint8 type;
    Uint8 size;
    Uint8 num;
    Uint8 attr; //bit0: 0:对普通客户端上送 1:不上送
    char value[NAME_STRING_LEN];
} GS_DATA_STR;

typedef struct 
{
    Uint8  type;            // 根据type可找到对应的引用表
    Uint8  num;             // 条目实际个数（包括隐含量）
    Uint16 gs_start_index;  // 本组在gs_data_103开始索引
    Uint16 gs_end_index;    // 本组在gs_data_103结束索引（实际应该-1）
    Uint8  group_index;     // 子组索引，从1开始；如果是定值，表示dp->sys_to_app.p_settinggrps->group[]
    Uint8  used:1;          // 组号是否被占用。按照解析配置形成的点表，被占用组条目可能全部隐含，即valid=0。按照老程序形成的点表，该组一定是有效的，即valid=1
    Uint8  valid:1;         // 组号有效（包含有效条目）
    Uint8  debug:1;         // 调试级组，用于和工具通讯，不上送后台
    Uint8  cfg:1;           // XML文件配置的组，用于修改定值时，不需要重新形成这些组号
    Uint8  ewd:2;           // ewd_type
    Uint8  gin_idx[256];    // 索引对应的条目号，便于按照索引顺序形成组
} GS_GROUP_STR;

typedef struct 
{
    Uint16 index;          // 在引用表里的索引
    Uint8  used:1;         // 是否被占用，被占用时报错（用来判断是否有重复配置的gin号）
    Uint8  valid:1;        // 条目号有效（没有隐含）;暂时未用，可以扩展为配置为0，则隐含不上送
    Uint8  cfg:1;            // XML文件配置的信息，用于修改定值时，不需要重新形成这些信息号
    Uint8  nop;
} GS_ATTR_STR;

typedef struct 
{
    Uint16 tap;
    Uint16 gin;
    Uint8 fun;
    Uint8 inf;
    Uint8 dpi;
    Uint8 nop;
} STATE_CHG;
//state_chg[] ---- for used by ASDU29, put many FUN INF DPIs

typedef struct 
{
    Uint16 gin;
    Uint8 kod;
    Uint8 gdd_type;
    Uint8 gdd_size;
    Uint8 gdd_num;
    Uint8 gid[32];
    Uint16 string_gsdata_index;       // 对于字符串类型的修改,需要修改gsdata库中的size,只有整定成功后本变量才起作用
} STORE_GS_WRT;
//StoreGsWrt[MaxSerial][] ---- store the actual value from RTU in generic service writing operation.

// 根据配置文件得到的信息
typedef struct 
{
    Uint8 gin_l;
    Uint8 gin_h;
    Uint8 fun;
    Uint8 inf;
    VAR_WITH_DESC_STR var;
} GIN_FUN_STR;  

typedef struct 
{
    VALUE  set_write_value;
    DESCRIPTION set_write_info;
    Uint16 set_write_group;
    Uint16 set_write_index;
    Uint16 set_write_section;
    Uint16 string_gsdata_index;       // 对于字符串类型的修改,需要修改gsdata库中的size,只有整定成功后本变量才起作用
    Uint16 string_gsdata_size;
} GENE_WRITE_STR;

typedef struct 
{                                     // 通讯用动作、自检、变位报文存储结构
    Uint16 rt;                        // 只在动作报文里有效
    Uint16 fan;                       // 只在动作报文里有效
    Uint16 no;
    Uint8 gin_l;
    Uint8 gin_h;
    Uint8 fun;
    Uint8 inf;
    Uint8 dpi;                        // 当前状态
    Uint8 nop[5];
} GIN_BIT_STR;

typedef struct
{
    Uint16 rt;
    Uint16 fan;
    Uint16 no;
    Uint8 gin_l;
    Uint8 gin_h;
    Uint8 dpi;
    Uint8 bit;                       // 用于运行报告
    Uint8 num;                       // 用于运行报告
    Uint8 xor;                       // 自检报文的Item是否为异或值,以便DBG是否显示0->1或不显示
    Uint8 nop[4];
} DBG_RPT_GIN_STR;  

typedef struct
{
    Uint8 gin_l;
    Uint8 gin_h;
    Uint8 index;
    Uint8 nop;
} DBG_PHASE_MATRIX_STR;  

typedef struct
{
    IN_VALUE recv_gid[2];          // 从后台接收到的命令或遥调值
    Uint8 write_type[2];           // 从后台接收到的遥控数据类型（9或206）
//  Uint16 write_gin[2];
    Uint16 write_index[2];         // write_gin不再使用，改用write_index，对应引用表里的序号
    Uint16 write_node[2];
    Uint16 write_addr[2];
    Uint16 write_num[2];
    
    Uint8 in_progress;             // 用于同一后台在前一操作未完成时互斥后一对象
    Uint32 overtime_cnt;
    char apply_data_ok[1024];     // 遥控、遥调成功返校缓存(深度只有1级)
    Uint16 apply_data_ok_length;
    char apply_data_err[1024];    // 遥控、遥调失败返回缓存(深度只有1级)
    Uint16 apply_data_err_length;
} TELE_CHECK_STR;

typedef struct
{
    struct LBNODE  *start;
    struct LBNODE  *end;
    int num;
} PRIO_POS;

typedef struct
{
    Component *parent;

    unsigned char  active;
    Uint8  addr;
    Uint8  mode_103;                        //通用分类服务或fun inf
    Uint8  time_103;                        //时间格式
    Uint8  wave_send_way;                   //波形文件上送方式 0－以ASDU23～ASDU31上送,1－以ASDU221～227上送
    Uint8  is_uapc_debug;
    Uint8  is_pmu_console;
    Uint8  is_intime_pmu_console;
    Uint8  is_recorder_console;
    Uint8  is_serial_port;                  // 是否是串口
    Uint16 node_addr;                       // 后台节点地址,用于遥控、遥调记录区分后台(目前只网口有效)
    int port;
    struct CONSOLE *console;   
    
    // 103规约类型
    Uint16  special_103_type;                // 专用103规约类型
    
//  Uint8   is_zhejiang_103;                // 为浙江103规约后台连接
//  Uint8   is_huadong_103;                 // 为华东103规约后台连接
//  Uint8   is_guangdong_103;               // 为广东103规约后台连接
    
    struct LBC* l1_list_buf;
    struct LBC* l2_list_buf;
    pthread_mutex_t l1_mutex;
    pthread_mutex_t l2_mutex;
    pthread_mutex_t msg_send_mutex;

    // 广东稳控规约标志
    Uint16 gdwk_asdu70_trigger:1;						// 广东稳控规约主动发送ASDU70标志
    
    Uint16 *p_sram_103_trip_addr;
    Uint16 *p_sram_103_selfsuperv_addr;
    Uint16 *p_sram_103_binchg_addr;
    Uint16 *p_sram_103_ewd_addr;
    Uint16 *p_sram_103_nof_addr;
    Uint16 *p_sram_103_run_addr;

    // 遥控
    LOGIC2COMM *p_telectrl_logic2comm;
    TELE_CHECK_STR telectrl_check;
    
    // ASDU64遥控开关(软压板不需要通讯模块)
    LOGIC2COMM *p_asdu64_logic2comm;
    TELE_CHECK_STR asdu64_check;

    // 通用分类服务接地试跳遥控
    LOGIC2COMM *p_telectrl_zpg_logic2comm;
    TELE_CHECK_STR telectrl_zpg_check;
    
    // ASDU67遥控接地试跳
    LOGIC2COMM *p_asdu67_logic2comm;
    TELE_CHECK_STR asdu67_check;

    // 遥调
    LOGIC2COMM *p_teleregulate_logic2comm;
    TELE_CHECK_STR teleregulate_check;

    // 扰动数据传输
    NFLASH_WAVE_DATA nflash_wave_data;

    STATE_CHG *state_chg;
    Uint32 num_state_chg;
    Uint8 distb_fail;
    Uint16 asdu26_fan;
    Uint16 fan_index;
    Uint8 acc_no;
    Uint16 nandflash_wave_addr;             // 给后台上送的从NANDFLASH中读出的波形指针
    Uint16 dynarec_waveaddr[16];            // 用于区分不同的PMU后台可能同时读取文件的情况
    
    // 文件传输
    Uint8 filetrans_snam;                   // 节名称
//  int filetrans_fd;                       // 传输文件指针(由于考虑DAT很大的文件,不能把文件内容一次全部读入内存)
    char filetrans_buf[5000];
    Uint8 filetrand_snam_finsish;           // 节传输结束标志
    struct timeval filetrans_time_start,filetrans_time_end;         // 广东稳控103可按时间段搜索文件（GDWK_ASDU219）
    Uint8 filetrans_tripflag,filetrans_stageflag;                   // 广东稳控103文件传输的动作标志和时段标志（GDWK_ASDU219）
    
    Uint8 ngd_count;                        // 通用分类服务数据集数目中后续状态位CONT，每帧翻转，下面4种操作均可能用到

    Uint8 modify_set_ing;                   // 有修改定值标志
    Uint32 gs_wrt_err;                      // 通用分类服务数据错
    Uint8 overtime_gs_wrt;
    Uint8 comp_hour;
    Uint8 comp_min;
    GENE_WRITE_STR  set_write_str[GS_WRITE_NUM_MAX];
    Uint16 set_write_num;
    Uint16 edit_set_section;
    Uint16 edit_set_section_modified;       // 编辑定值区是否曾经修改，若未修改，则编辑定值区号随运行定值区号变化
    Uint8 write_set_section_flag;
    Uint8 write_set_section_gin_h;
    Uint16 write_set_section_value;
    STORE_GS_WRT store_gs_wrt[64];          // 原来 最多240/7＝35,考虑网络通讯时可能多,由于有&0x3f操作,因而最大为63
    
    Uint8 extended_output_write_num;        // 通用分类服务写扩展输出标志
    
    char gs_data_value[64];
    
    //应用层优先级控制
    PRIO_POS prio_pos[FUN_MAX];
    Uint8 scn;
        
    Uint16  gi_index;           // 总召索引
    Uint16  gi_step_index;      // 总召歩位置索引
    Uint8   gi_flag;            // 总召标志
    Uint8   bi_com_flag;        // 全遥信标志
    
    Uint32 last_wave_addr;      // 上次读取波形的地址，采用32位，初值为0x10000，保证第一个报告能正确读取
    char *wave_buffer;
} APP103; 


extern APP103 app103[12];
extern FD103 fdt_app;

extern int newApp103(Component *dp);
extern int initApp103(Component *dp);

extern void app103Process(FD103 *dp);
extern void procAsdu(APP103 *app103,struct ASDU* asdu,int asdu_len);

extern int monBlockRpt(APP103 *dp,Uint8 dpi);

extern int getTripRt0RptAddr(APP103 *dp,Uint16 in_addr,Uint16 *p_out_addr);
extern int genrtTripRptSpon(APP103 *dp, Uint8 type, Uint16 rpt_no, Uint8 sram_rpt_flag);
extern int genrtFaultInfoSpon(APP103 *dp, Uint16 rpt_no);
extern int genrtNonTripRptSpon(APP103 *dp,Uint8 type,Uint16 rpt_no);
extern int genrtEwdRptSpon(APP103 *dp,Uint8 type,Uint16 rpt_no);

extern void startupReport(APP103 *dp,Uint8 ctrl);

extern void timeSynchrUdp(ASDU6 const *asdu);
extern void timeSynchr(APP103 *dp,ASDU6 *asdu);

extern void asdu1GI(APP103 *dp,Uint8 scan_num);
extern void asdu8Gen(APP103 *dp,Uint8 scan_num);
extern void generalInterr(APP103 *dp,ASDU7 *asdu);

extern void commandTrUdp(ASDU20 const *asdu);
extern void commandTr(APP103 *dp,ASDU20 *asdu);
extern void testModeFun(APP103 *dp);
extern void moniBlockFun(APP103 *dp);

extern void disturbTrans(APP103 *dp,ASDU24_25 *asdu);

extern int callocWaveData(APP103 *dp, Uint32 nof_dot_num);
extern int freeWaveData(APP103 *dp);
extern int callocStChgData(APP103 *dp);
extern void freeStChgData(APP103 *dp);

extern int genrtAsdu23(APP103 *dp,Uint8 cot_type);
extern int genrtAsdu26(APP103 *dp,Uint16 fan);
extern void genrtAsdu27(APP103 *dp,Uint16 fan,Uint8 acc);
extern void genrtAsdu28(APP103 *dp,Uint16 fan);
extern int arrngStChg(APP103 *dp,Uint16 fan,Uint8 get_data_flag);
extern int genrtAsdu29(APP103 *dp,Uint16 fan);
extern int genrtAsdu30(APP103 *dp,Uint16 fan,Uint8 acc);
extern void genrtAsdu31(APP103 *dp,Uint16 fan,Uint8 acc,Uint8 too);

extern void fileTrans(APP103 *dp,ASDU221_227 *asdu);

extern int genrtAsdu222(APP103 *dp,Uint8 inf,Uint8 cot_type);
extern int genrtAsdu223(APP103 *dp,Uint8 inf,Uint16 nof,ASDU221_227 *asdu);
extern int genrtAsdu224(APP103 *dp,Uint8 inf,Uint16 nof,Uint8 snam,ASDU221_227 *asdu);
extern int genrtAsdu225(APP103 *dp,Uint8 inf,Uint16 nof,Uint8 snam,ASDU221_227 *asdu);
extern int genrtAsdu226(APP103 *dp,Uint8 inf,Uint16 nof,Uint8 snam,Uint8 s_end,ASDU221_227 *asdu);

extern int valueToGsData(APP103 *dp,Uint16 gin,Uint32 addr);
extern void genericReadOrGenI(APP103 *dp,ASDU21 *asdu);
extern int headToGsBuf(APP103 *dp,ASDU21 *asdu);
extern int vlAttrToGsBuf(APP103 *dp,ASDU21 *asdu);
extern int rdDirSnglToGsBuf(APP103 *dp,ASDU21 *asdu);
extern int rdSnglToGsBuf(APP103 *dp,ASDU21 *asdu);
extern int asdu10Gs(APP103 *dp,Uint8 rii);
extern void gsGiEnd(APP103 *dp,Uint8 rii);
extern void asdu10Cot4x(APP103 *dp,Uint16 gin,Uint8 rii,Uint8 inf,Uint8 cot,Uint8 ngd,Uint8 answer);
extern int genericWrite(APP103 *dp,ASDU10 *asdu);
extern int asdu64RemoteControl(APP103 *dp,ASDU64 *asdu);
extern int asdu67RemoteControl(APP103 *dp,ASDU67 *asdu);
extern int asdu88Teleplus(APP103 *dp,ASDU88 *asdu);
extern void illValToGsBuf(APP103 *dp,Uint16 gin,Uint8 rii,Uint8 inf,Uint8 type);
extern void teleCheckErrorReady(APP103 *dp,TELE_CHECK_STR *p_tele_check,Uint16 gin,Uint8 rii,Uint8 inf,Uint8 type);

extern void sendTelmeter(Uint8 check_threshold);
extern Uint8 teleControl(APP103 *dp);

extern Uint8 getDigitFromStrValue(char *str_value,char *p_n);
extern Uint8 chgEnumTypeTo103Type(DESCRIPTION *p_signal_desc);
extern Uint8 getEnumTypeSize(DESCRIPTION *p_signal_desc);

extern int  hasAsdu1(APP103 *app103);
extern int  hasAsdu2(APP103 *app103);
extern int  getAsdu1(APP103 *app103,char *asdu);
extern int  getAsdu2(APP103 *app103,char *asdu);

extern int addL1ListBufWithCheck(APP103 *dp,char* buf,int prio,int size);
extern int addL2ListBufWithCheck(APP103 *dp,char* buf,int size);
extern int delL1ListBufbykey(APP103 *dp,int prio);
extern int delL2ListBufbykey(APP103 *dp,int prio);
extern int addListBuf(APP103 *dp, struct LBC* lbcp,void* bufp,int prio,int size);
extern void delListBuflAll(APP103 *dp, struct LBC* lbcp);
extern void delListBuf(APP103 *dp, struct LBC* lbcp);
extern void delListBufByPtr(APP103 *dp, struct LBC* lbcp,struct LBNODE *ptr);
extern void delNodebyKey(APP103 *dp, struct LBC* lbcp, int prio);

extern void sendToAppFifo(char* buf,int length,int port);
extern void sendToFifoPrintCmd(APP103 *dp);
extern void appDebugProcess(APP103 *dp,ASDU160 *asdu);
extern void setDbgFrameHead(APP103 *dp,Uint8 dbg_cmd,char *buf);
extern void clearAPP103Cmd(APP103 *dp);
extern int clearRptCmd(APP103 *dp);
extern void printStatus(APP103 *dp);
extern void readoutTime(APP103 *dp);
extern int readRptValid(APP103 *dp,Uint8 type);
extern int readEwdRptValid(APP103 *dp,Uint8 type);
extern int readRptNofFan(APP103 *dp,Uint16 rpt_no);

extern int readComtradeFileList(APP103 *dp);
extern int readDynaRecFileList(APP103 *dp,char* data);
extern int readPmuEventID(APP103 *dp,char* data);
extern int readPmuComtradeDir(APP103 *dp,char* data);
extern int readPmuComtradeFile(APP103 *dp,char* data);
extern int transWaveList(APP103 *dp,ASDU235 *asdu);
extern int genrtFaultyAnalysisRpt(APP103 *dp,Uint16 rpt_no);
extern void readCurrentRptNo(APP103 *dp, Uint8 spon_flag);

extern void nofFanFileNameFrameFormed(APP103 *dp);

extern int getOneFileSize(char* p_file_name);

extern int sponSettingGroupSend(APP103 *dp);
extern int sponSettingGroupThailand(APP103 *dp,Uint8 setting_group_changed_old);
#endif /* _App103_H */


