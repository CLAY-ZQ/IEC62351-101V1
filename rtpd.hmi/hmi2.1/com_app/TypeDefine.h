
#ifndef _PLAT_DEFINE_H_
#define _PLAT_DEFINE_H_

#ifdef __cplusplus
extern "C" {
#endif
/***********************************��������궨?**********************************************/
//#define _DEBUG_

/**************************************************************************************************/
#include <stddef.h>
#include <uapcslave.h>

#include <setting.h>

typedef unsigned char byte;
typedef unsigned char BOOL;
typedef unsigned char bool;
typedef unsigned short word;
typedef unsigned short ushort;
typedef unsigned long ulong;
typedef unsigned int uint;
typedef long long int64;
typedef unsigned long long uint64;
typedef wchar_t WCHAR;



/***********************************��������ͳһ����************************************************/
//#ifndef DATA_TYPES
//#define DATA_TYPES
//
//#ifndef LOCAL
//#define LOCAL  static
//#endif
//
//#ifdef EXTERN
//#undef EXTERN
//#define EXTERN  extern
//#else
//#define EXTERN  extern
//#endif

#ifdef INT8
#undef INT8
typedef char            	INT8;
#else
typedef char            	INT8;
#endif

#ifdef BYTE
#undef BYTE
typedef unsigned char    	BYTE;
#else
typedef unsigned char    	BYTE;
#endif

#ifdef UINT8
#undef UINT8
typedef unsigned char    	UINT8;
#else
typedef unsigned char    	UINT8;
#endif

#ifdef INT16
#undef INT16
typedef short				INT16;
#else
typedef short				INT16;
#endif

#ifdef UINT16
#undef UINT16
typedef unsigned short   	UINT16;
#else
typedef unsigned short   	UINT16;
#endif

#ifdef INT32
#undef INT32
typedef int			  	    INT32;
#else
typedef int			  	    INT32;
#endif

#ifdef UINT32
#undef UINT32
typedef unsigned int	  	UINT32;
#else
typedef unsigned int	  	UINT32;
#endif

#ifdef INT64
#undef INT64
typedef long long            INT64;
#else
typedef long long            INT64;
#endif

#ifdef UINT64
#undef UINT64
typedef unsigned long long   UINT64;
#else
typedef unsigned long long   UINT64;
#endif

#ifdef FLOAT32
#undef FLOAT32
typedef float               FLOAT32 ;
#else
typedef float               FLOAT32 ;
#endif

#ifdef FLOAT64
#undef FLOAT64
typedef double              FLOAT64 ;
#else
typedef double              FLOAT64 ;
#endif

#ifdef VOID
#undef VOID
typedef void                VOID ;
#else
typedef void                VOID ;
#endif

//#endif

#define    TRUE         1
#define    FALSE		0

#define    true         1
#define    false		0

typedef struct
{
    unsigned int             year;
    unsigned int             mon;
    unsigned int             day;
    unsigned int             week;
    unsigned int             hour;
    unsigned int             min;
    unsigned int             sec;
    unsigned int             ms;
} OBJ_TIME;

typedef struct _bit_data_
{
    UINT32    p0:1;
    UINT32    p1:1;
    UINT32    p2:1;
    UINT32    p3:1;
    UINT32    p4:1;
    UINT32    p5:1;
    UINT32    p6:1;
    UINT32    p7:1;
    UINT32    p8:1;
    UINT32    p9:1;
    UINT32    p10:1;
    UINT32    p11:1;
    UINT32    p12:1;
    UINT32    p13:1;
    UINT32    p14:1;
    UINT32    p15:1;
    UINT32    p16:1;
    UINT32    p17:1;
    UINT32    p18:1;
    UINT32    p19:1;
    UINT32    p20:1;
    UINT32    p21:1;
    UINT32    p22:1;
    UINT32    p23:1;
    UINT32    p24:1;
    UINT32    p25:1;
    UINT32    p26:1;
    UINT32    p27:1;
    UINT32    p28:1;
    UINT32    p29:1;
    UINT32    p30:1;
    UINT32    p31:1;
}BIT32;
//4�ֽ��޷�����
typedef union _val_4_bytes
{
    BIT32   bit;
    FLOAT32 f;
    INT32   i;
    UINT32  ui;
    INT16   s[2];
    UINT16  us[2];
    INT8    c[4];
    UINT8   uc[4];
} VAL_4B;

typedef union _val_8_bytes
{
    FLOAT64 d;
    FLOAT32 f;
    INT64   l;
    UINT64  ul;
    INT32   i;
    UINT32  ui;
    INT16   s[4];
    UINT16  us[4];
    INT8    c[8];
    UINT8   uc[8];
    BIT32   bit;
} VAL_8B;

#define TYPE_NAME_NULL      "NULL"
#define TYPE_NAME_BOOL      "BOOL"
#define TYPE_NAME_INT8      "INT8"
#define TYPE_NAME_UINT8     "UINT8"
#define TYPE_NAME_INT16     "INT16"
#define TYPE_NAME_UINT16    "UINT16"
#define TYPE_NAME_INT32     "INT32"
#define TYPE_NAME_UINT32    "UINT32"
#define TYPE_NAME_INT64     "INT64"
#define TYPE_NAME_UINT64    "UINT64"
#define TYPE_NAME_HEX       "HEX"
#define TYPE_NAME_FLOAT32   "FLOAT32"
#define TYPE_NAME_FLOAT64   "FLOAT64"
#define TYPE_NAME_STRING    "STRING"
#define TYPE_NAME_IP_ADDR   "IP_ADDR"
#define TYPE_NAME_MAC_ADDR  "MAC_ADDR"
#define TYPE_NAME_BLOB      "BLOB"

typedef enum _data_type_
{
    DT_NULL=0,
    DT_BOOL=1,
    DT_INT8=43,
    DT_UINT8=32,
    DT_INT16=33,
    DT_UINT16=45,
    DT_INT32=2,
    DT_UINT32=35,
    DT_INT64=36,
    DT_UINT64=37,
    DT_HEX=40,
    DT_FLOAT32=38,
    DT_FLOAT64=39,
    DT_STRING=4,
    DT_BLOB=5,
    DT_IP_ADDR=6,
    DT_MAC_ADDR=7,
} ENUM_DT;

#define  FUNC_CTRL_MX                "MX"
#define  FUNC_CTRL_ST                "ST"
#define  FUNC_CTRL_SG                "SG"
#define  FUNC_CTRL_CO                "CO"
#define  FUNC_CTRL_NULL              "NULL"

typedef enum _enum_fc_
{
    FC_NULL=0,
    FC_MX,
    FC_ST,
    FC_SG,
    FC_CO,
} ENUM_FC;
#if 0
//�������ݶ���
typedef struct
{
    int       dev_id;
    int       dev_no;
    int       id;
    int       gin;
    ENUM_DT   dt;
    ENUM_FC   fc;
    VAL_4B       val;
    VAL_4B    q;
    OBJ_TIME  t;
} OBJ_DATA;

//��ֵ���ݶ���
typedef struct
{
    int       dev_id;
    int       dev_no;
    int       id;
    int       gin;
    ENUM_DT   dt;
    ENUM_FC   fc;
    VAL_4B    val;
    VAL_4B    def;
    VAL_4B    max;
    VAL_4B    min;
    VAL_4B    q;
    OBJ_TIME  t;
} OBJ_SG;
#endif
//ƽ̨���ݶ���
typedef struct
{
    int             gin;
    ENUM_DT         dt;             /*< 数据类型    */
    SIGNAL_VALUE   *ptr;
    DESCRIPTION    *desc;
    VAL_4B          val;
    VAL_4B          q;
    OBJ_TIME        t;
    FLOAT32         coef;
    UINT32          cnt_check_mx;
    UINT32			send_period;
    FLOAT32         deadzone;
    FLOAT32         minVal;
    FLOAT32         maxVal;
    UINT8 table;    //note: 1 trip_ref 2 binchg 3 self
    UINT8 item_no;  
 
    int             dt_index;
    int             ddt_index[2];

    SIGNAL_VALUE   *quality_ptr;
    UINT8 save_quality;
    UINT8 cause; //是否是质量位突变  =1表示品质位发生变化
    UINT8 gi_soe_quality;
    VAL_4B gi_mx_val;

} OBJ_DATA;

typedef struct
{
    int           gin;
    LOGIC2COMM    *ptr;
    VAL_4B        val;
    VAL_4B        q;
    OBJ_TIME      t;
    //���ڹ�һ��ֵ����
    double         k;
    double         b;
    double         rk;
    double         rb;
    Uint8 plt_flg;
} OBJ_YT;

//typedef struct
//{
//    int             gin;
//    ENUM_DT         dt;
//    SIGNAL_VALUE   *ptr;
//    DESCRIPTION    *desc;
//    VAL_4B          val;
//    VAL_4B          q;
//    OBJ_TIME        t;
//    FLOAT32         deadzone;
//} OBJ_DATA;

typedef struct
{
    int       gin;
    VAL_4B    rw;
    ENUM_DT   dt;
    SETTING   info;
    VALUE     val;
    VAL_4B    q;
} OBJ_SG;

typedef struct
{
    int           gin;
    LOGIC2COMM    *ptr;
    VAL_4B        val;
    VAL_4B        q;
    OBJ_TIME      t;
    //�������ͣ�0����ͨң�أ�1����λ��2����ѹ��
    int           type;
    //��չ��ѹ������
    ENUM_DT       dt;
    SETTING       info;
    VALUE         val_sg;
    VAL_4B        q_sg;
    char          name[NAME_STRING_LEN];
} OBJ_CO;

/////////////////////////////////////////////////////
#define _INFO_                     "INFO: "
#define _DEBUG_                    "DEBUG: "
#define _WARN_                     "WARNNING: "
#define _ERROR_                    "ERROR: "


#define  FLAG_VISITOR_DISCONNECTED            0  // 连接断开
#define  FLAG_VISITOR_CONNECTED               1  // 已连接
#define  FLAG_VISITOR_ACTIVATED               2  // 已激活
#define  FLAG_VISITOR_NEED_CONFIG             3  // 

#define     MAX_BUFF_NUM        32768//1024//1024//��ײ�ѭ���շ����д�С����һ��
#define     MASK_BUFF           0x7fff//0x3FF
#define     MAX_CURVE_LEN       (MAX_BUFF_NUM>>2)
#define     MAX_NAME_LEN        128

typedef struct
{
    unsigned char                         buff[MAX_BUFF_NUM];
    unsigned short                        pt_in;
    unsigned short                        pt_out;
}QUEUE_BYTE;

typedef struct
{
    unsigned char           ctrl;
    unsigned short          gin;
    unsigned short          reg_num;
} MODBUS_CMD;

#define     MAX_LEN_APDU_DATA_MODBUS         255
#define     MODBUS_RETRY_TIMES   3

typedef struct
{
    UINT8                   addr;
    UINT8                   ctrl;
    INT8                    data[MAX_LEN_APDU_DATA_MODBUS+2];//include cs and tail(0x16)
    INT32                   len;
    INT32                   pt;
} OBJ_APDU_MODBUS;


#define PI    3.14159

#define QUAL_VALID                          0x00
#define QUAL_INVALID                        0x01
#define QUAL_CHG                            0x02
#define QUAL_UPDATE                         0x04

#define RESET_CAUSE_POWER_ON                0       //���ص�Դ����
#define RESET_CAUSE_RESET_LOCAL             1       //���ظ�λ
#define RESET_CAUSE_RESET_REMOTE            2       //Զ����λ

#define SEM_KEY_REDIS_CONN    0x2fe0
#define SEM_KEY_DB_CFG        0x2ff0
#define SEM_KEY_DB_HIS        0x2ff1
#define SEM_KEY_DB_RT         0x2ff2
#define SEM_KEY_60870_ULOG    0x2ff3
#define SEM_KEY_60870_SOE     0x2ff4
#define SEM_KEY_60870_CO      0x2ff5
#define SEM_KEY_60870_EXV     0x2fe1
#define SEM_KEY_60870_FRZ     0x2fe2
#define SEM_KEY_60870_FLOWREV 0x2fe3
#define SEM_KEY_60870_FIX     0x2fe4
#define SEM_KEY_UART_1        0x2ff6
#define SEM_KEY_UART_2        0x2ff7
#define SEM_KEY_UART_3        0x2ff8
#define SEM_KEY_UART_4        0x2ff9
#define SEM_KEY_UART_5        0x2ffa
#define SEM_KEY_UART_6        0x2ffb
#define SEM_KEY_UART_STM32    0x2ffc
#define SEM_KEY_STM32         0x2ffd
#define SEM_KEY_MEAS          0x2ffe
#ifdef __cplusplus
}
#endif

#endif
