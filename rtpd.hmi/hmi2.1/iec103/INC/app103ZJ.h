
#ifndef _App103ZJ_H
#define _App103ZJ_H

#include "uapcslave.h"

// 控制方向：召唤录波文件
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    char  file_name[40];
    Uint8 file_pos[4];
} ZJ_ASDU13;

// 监视方向：上送录波文件内容
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 cont;
    Uint8 file_pos[4];
} ZJ_ASDU14_A;

typedef struct 
{
    char  file_name[40];
    SEVEN_TIME fault_time;
    Uint8 hdr_type;
    Uint8 hdr_size[4];
    Uint8 cfg_type;
    Uint8 cfg_size[4];
    Uint8 dat_type;
    Uint8 dat_size[4];
} ZJ_ASDU14_B;

// 华东103规约用
typedef struct 
{
    char  file_name[64];
    SEVEN_TIME fault_time;
    Uint16 file_num;
    char  hdr_file_name[10];
    Uint8 hdr_size[4];
    char  cfg_file_name[10];
    Uint8 cfg_size[4];
    char  dat_file_name[10];
    Uint8 dat_size[4];
} HD_ASDU14_B;

// 控制方向：召唤文件列表
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;
} ZJ_ASDU15;

// 监视方向：响应召唤上送录波文件列表内容
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 cont;
    Uint8 file_num_l;
    Uint8 file_num_h;
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;
} ZJ_ASDU16_A;

typedef struct 
{
    char  file_name[40];
    SEVEN_TIME fault_time;
} ZJ_ASDU16_B;

// 控制方向：主站召唤装置故障历史信息
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // 华东有该RII
    Uint8 event_type;
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;
} ZJ_ASDU17;

// 监视方向：主动上送文件列表内容
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 cont;
    Uint8 file_num_l;
    Uint8 file_num_h;
} ZJ_ASDU19_A;

typedef struct 
{
    Uint8 fan_l;
    Uint8 fan_h;
    Uint8 nof_l;
    Uint8 nof_h;
    char  file_name[40];
    SEVEN_TIME fault_time;
} ZJ_ASDU19_B;

// 动作报告
typedef struct 
{
    Uint8 dpi;
    Uint8 ret[2];
    Uint8 fan[2];
    SEVEN_TIME fault_time;
    Uint8 fpt;
    Uint8 jpt;
    Uint8 sin;
} ZJ_DATATYPE120;
typedef struct 
{
    Uint8 type_17;
    Uint8 size_17;
    Uint8 num_17;
    Uint8 gid_17[2];       // fun,inf
    Uint8 type_120;
    Uint8 size_120;
    Uint8 num_120;
    ZJ_DATATYPE120 gid_120;
    Uint8 type_3_nof;
    Uint8 size_3_nof;
    Uint8 num_3_nof;
    Uint8 gid_3_nof[2];
    Uint8 type_3_para;
    Uint8 size_3_para;
    Uint8 num_3_para;     // 0
    Uint8 gid_3_para[2];
} ZJ_TRIP_DATATYPE23;
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            //0xfc
    Uint8 ngd;
    Uint8 gin[2];
    Uint8 kod;
    Uint8 type_23;
    Uint8 size_23;
    Uint8 num_23;
    ZJ_TRIP_DATATYPE23 trip;
} ZJ_TRIP_ASDU10;

// 启动变位
typedef struct 
{
    Uint8 dpi;
    Uint8 ret[2];
    Uint8 fan[2];
    Uint8 sin;
} ZJ_DATATYPE119;
typedef struct 
{
    Uint8 type_17;
    Uint8 size_17;
    Uint8 num_17;
    Uint8 gid_17[2];       // fun,inf
    Uint8 type_119;
    Uint8 size_119;
    Uint8 num_119;
    ZJ_DATATYPE119 gid_119;
    Uint8 type_3_nof;
    Uint8 size_3_nof;
    Uint8 num_3_nof;
    Uint8 gid_3_nof[2];
} ZJ_PICKUP_CHG_DATATYPE23;
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // 0xfb
    Uint8 ngd;
    Uint8 gin[2];
    Uint8 kod;
    Uint8 type_23;
    Uint8 size_23;
    Uint8 num_23;
    ZJ_PICKUP_CHG_DATATYPE23 pickup_chg;
} ZJ_PICKUP_CHG_ASDU10;

// 故障信息
typedef struct 
{
    Uint8 type_3_fan;
    Uint8 size_3_fan;
    Uint8 num_3_fan;
    Uint8 gid_3_fan[2];
    Uint8 type_3_nof;
    Uint8 size_3_nof;
    Uint8 num_3_nof;
    Uint8 gid_3_nof[2];
    Uint8 type_fault;
    Uint8 size_fault;
    Uint8 num_fault;
    char  gid_fault[64];  // 浮点，或长度小于64的字符串
} ZJ_FAULT_INFO_DATATYPE23;
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    Uint8 ngd;
    Uint8 gin[2];
    Uint8 kod;
    Uint8 type_23;
    Uint8 size_23;
    Uint8 num_23;
    ZJ_FAULT_INFO_DATATYPE23 fault_info;
} ZJ_FAULT_INFO_ASDU10;


#endif /* _App103ZJ_H */


