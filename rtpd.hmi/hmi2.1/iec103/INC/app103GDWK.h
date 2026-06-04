
#ifndef _App103GDWK_H
#define _App103GDWK_H

#include "uapcslave.h"

// 控制方向
// ASDU79 在线实测数据召唤
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
} GDWK_ASDU79;

// ASDU219 历史录波文件查询
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 trip_flag;      // trip flag    置1只上传动作录波文件，置0表示无限制
    Uint8 stage_flag;     // stage flag   置1按时间段上传录波文件，置0表示不限定时间段
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;
    Uint8 rii;            // return information identifier
} GDWK_ASDU219;

// ASDU220 历史事件信息查询
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    SEVEN_TIME start_time;
    SEVEN_TIME end_time;
    Uint8 rii;            // return information identifier
} GDWK_ASDU220;

// 监视方向
// ASDU42 总查询响应报文
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
} GDWK_ASDU42_A;

typedef struct 
{
    Uint8 gin_l;          // generic identification number
    Uint8 gin_h;
    Uint8 dpi;            // dpi of info
} GDWK_ASDU42_B;

// ASDU70 配置版本信息
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 cfg_ver_l;      // config version low byte
    Uint8 cfg_ver_h;      // config version high byte
} GDWK_ASDU70;

// ASDU71 定值版本信息
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 setting_ver_l;  // setting version low byte
    Uint8 setting_ver_h;  // setting version high byte
} GDWK_ASDU71;

// ASDU80 在线实测数据上传
typedef struct 
{
    Uint8 type;           // type identification
    Uint8 vsq;            // variable structure qualifier
    Uint8 cot;            // cause of transmission
    Uint8 com_addr;       // common address of ASDU
    Uint8 fun;            // function type
    Uint8 inf;            // information number
    Uint8 rii;            // return information identifier
    SEVEN_TIME smpl_time;
} GDWK_ASDU80_A;

typedef struct 
{
    Uint8 gin_l;          // generic identification number
    Uint8 gin_h;
    Uint8 kod;            // kind of description
    Uint8 gdd_type;       // generic data description, datatype
    Uint8 gdd_size;       // generic data description, datasize
    Uint8 gdd_num;        // generic data description, datanumber (high 7 bits), CONT
    Uint8 value[5];
// followed by 8*gdd_size*gdd_num bits
} GDWK_ASDU80_B;

extern int gdwkGenrtAsdu42Gs(APP103 *,Uint8);
extern void gdwkGenrtAsdu70(APP103 *, Uint16, Uint8);
extern void gdwkGenrtAsdu71(APP103 *, Uint16);
extern int gdwkGetOnlineMeasure(APP103 *,GDWK_ASDU79 *);
extern int gdwkGetFileList(APP103 *, GDWK_ASDU219 *);
extern int gdwkGetOldEvent(APP103 *, GDWK_ASDU220 *);
extern void gdwkNofFrameFormed(APP103 *dp);

#endif /* _App103GDWK_H */


