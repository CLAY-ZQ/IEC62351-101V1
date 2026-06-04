#ifndef   __UAPC_SLAVE_H
#define   __UAPC_SLAVE_H

#ifdef __cplusplus
extern "C" {
#endif  

#ifndef CPU_TYPE_MACRO
#define CPU_TYPE_MACRO
#define MPC5200     0
#define BLACKFIN    1
#define TI2812      2
#define LPC2XXX     3
#define ADSP21161   4
#define ADSP21369   5
#define PIC33       6
#define R8C23       7
#define MPC5200B    8
#define C674X       9
#define TI28346     10
#define ADSP21469   11
#define C66X        12
#define CORTEXA9    13
#endif

#define NR1101      0
#define NR1111      1
#define NR1121      2
#define NR1131      3
#define NR1501      4
#define NR1116      5

/*define the description and name string length*/
#define NAME_STRING_LEN     50
#define REF_STRING_LEN      80          // ���ñ�ÿ��ITEM�ĳ���
#define NSEC_PER_SEC        1000000000  // The number of nsecs per sec

// ������?������
#define SUPPORT_GOOSE_OUT 0x01          // ֧��GOOSE����
#define SUPPORT_RST_TIME  0x02          // ֧�ְ忨��λʱ���趨
#define SUPPORT_100US     0x08          // ֧��0.1msʱ�꾫��

// ȡ����־
#define USE_PROCESS_VALUE           0   // ʹ�ñ����Ĺ���ֵ
#define USE_SUBSTITUTE_VALUE        1   // ʹ�ñ�����ȡ��ֵ
#define CANCEL_ALL_SUBSTITUTE_VALUE 2   // ȫ�����ù���ֵ,��ȡ��,�������˳�

#include "enums.h"
#include "board.h"
#include "Component.h"
#include "taskque.h"
#include "signaldef.h"
#include <stdio.h>
#include <stdlib.h>

/*define some system variable,maybe set by application*/
extern  Uint16          local_ms;       // ��ǰ����
extern  Uint32          local_s;        // ��ǰ��
extern  Uint32          utc_sec;        // ������
extern  Uint32          local_us;
extern  Uint8           local_100us;    // 0.1ms
extern  Uint8           current_leap_utc_flag; // ��ǰ����������
extern  Uint8           current_neg_leap_utc_flag; // ��ǰ���Ǹ�����
extern  Uint8           init_finished;
extern  Uint8           my_address;
extern  Uint8           mcpu_address;
extern  Uint8           quick_boot_enable;
extern  Uint8           register_support_type;
extern  Uint8           dsp_reset_time_s;
extern  char           *null_value;     // δ���ߵ�����ָ��ÿռ�?

extern  int  appNewComponent(void);
extern  int  appInitComponent(void);
extern  int  dyncNewCompoent(void);
extern  int  dyncInitCompoent(void);
extern  void setHtmInterruptMode(char htm0_interrupt, char htm1_interrupt);
extern  void setHtmInterruptDelayTime(unsigned short htm0_delay_time, unsigned short htm1_delay_time);

#if CPU_TYPE == MPC5200
#include "fd.h"
#include "desc.h"
#include "setting.h"
#include "database.h"
#include "htm.h"

typedef struct
{
    Uint32  can0_write_error;
    Uint32  can0_read_error;
    Uint32  htm0_write_error;
    Uint32  htm1_write_error;
    Uint32  htm_read_error; 
    Uint32  fifo_write_error;
    Uint32  fifo_read_error;
    Uint32  level2_stall;
    Uint32  level3_stall;
    Uint32  level4_stall;
}ERROR_RECORD;

typedef struct func_list
{
    void (*func)(SIGNAL_VALUE *,void *,int);
    void  *arg;
    int    ref_index;
    struct func_list *next;
}FUNC_LIST;

struct PPC_LOCAL
{
    Uint16 size;
    Uint8 type;
    Uint8 task_wr;          // ����д��־
    void *var_addr;
    void *dest_addr;
    FUNC_LIST *head;        // �¼��ص�����,��֧��BOOL,INT8,SOE
    SIGNAL_VALUE *shmem;    // ָ����������Ĺ����ڴ�ṹ
    struct PPC_LOCAL *next;
};

extern IN_VALUE *getInVarVal(SIGNAL_VALUE *in);
extern Uint16    getInVarQ(SIGNAL_VALUE *in);
extern struct    PPC_LOCAL *getSignalShmemAddr(void *var_addr);
extern void      writeVarToShmem(struct PPC_LOCAL *p);
extern void      updateLocalVarList(void);
extern void      getHtmFrameIndex();
extern void      writeOutVarVal(void *addr);
extern void      localBufWrite(Uint32 var_index, void *var_addr, Uint8 var_size, Uint32 utc_s, Uint16 utc_ms);
extern void      localBufSync();
extern char     *getConfigArgs();
extern char     *myfgets(char *s, int size, FILE *stream); // �ӿ�OMAPƽ̨��nandflash�Ķ�ȡ�ٶ�

extern ERROR_RECORD error_record;
extern int newThread(unsigned char policy,int priority,void *thread_func,void *param);
extern void setSysTimeWithExternTime(struct timeval *set_tv);
extern void setBsj(char control);
extern void setBjj(char control);
extern Uint8 sync_ok;
extern Uint8 fake_sync_ok;
extern Uint8 last_local_buf0_rd;// OMAPDSP��������ѭ�������ϴζ�ָ��
extern Uint8 cur_local_buf0_rd; // OMAPDSP��������ѭ�����汾�ζ�ָ��
extern char master_exist;
extern int self_pid;
extern const char *mS_str;      // "mS",��������strcmp()�����ı��뾯��
extern Uint8 htm_buf_valid;

// ��������UTF8��ʽת��
extern void ChineseToUtf8(char *gb_str,char *utf8_str);
extern void RussianToUtf8(char *gb_str,char *utf8_str);
extern void FrenchToUtf8(char *gb_str,char *utf8_str);
extern void Utf8ToChinese(char *gb_str,char *utf8_str);
extern void Utf8ToRussian(char *gb_str,char *utf8_str);
extern void Utf8ToFrench(char *gb_str,char *utf8_str);

#elif CPU_TYPE == C674X || CPU_TYPE == CORTEXA9
#include "database.h"

struct PPC_LOCAL
{
    SIGNAL_VALUE *shmem;    // ָ����������Ĺ����ڴ�ṹ
    struct PPC_LOCAL *next;
};

extern IN_VALUE *getInVarVal(SIGNAL_VALUE *in); // �ṹ���������ʱ����?

#else
typedef union
{
    float          f_value;
    Uint32         l_value;
    Uint16         i_value;
    Uint8          c_value;
}IN_VALUE;

typedef struct
{
    IN_VALUE       value;
    Uint32         utc_s;               //only valid for CAN SOE Var
    Uint16         fract_s;
} SIGNAL_VALUE;

extern  void *newClient(void);
extern  void lcdMainProcess(void);
extern  int  delSignalInCanOvt(void *out_addr);
#endif   //!MPC5200

// ���SOE���ͱ�����ʱ����Ϣ,����: ��,����,0.1ms,������?,resv(Ĭ��ֵ0)
extern void fillSoeTime(SIGNAL_VALUE *var_soe, Uint32 utc_s, Uint16 fract_s, Uint8 utc_100us, Uint8 utc_leap_s, Uint8 resv);
extern void fillSoeTimeBySysTime(SIGNAL_VALUE *var_soe);

struct COMP_CONFIG_ITEM
{
    char comp_type[50];
    char instance[50];
    char args[50];
};
struct COMP_CONFIGURATION
{
    int num;
    int max_num;
    struct COMP_CONFIG_ITEM item[1];
};
extern struct COMP_CONFIGURATION *comp_config;
extern void   confCompMsgProcess(unsigned char source,int len, char *data);

typedef struct
{
    char        *comp_module_name;
    Component*  (*comp_new_func_ptr)();
    int         (*comp_init_func_ptr)();
}COMP_INFO;     //��̬Ԫ����Ϣ

//define struct for reference list parameter
typedef struct
{
    int     num;                    //引用�?�?
    char    item[1][REF_STRING_LEN];
}REFPARAMETER;

typedef struct
{
    Uint8  subena;                  // 0:ʹ�ñ����Ĺ���ֵ,1:ʹ��subvalֵ,2:ȫ�����ù���ֵ,��ȡ��,�������˳�
    Uint8  subvaltype;              // 1:BITS,2:DBPOS,3:INT8,4:INT16,5:INT32,6:FLOAT
    Uint8  subcnt;                  // ��ʼΪ0,ÿ��һ��ȡ������������հ�?�Ӽ�
    Uint8  subflag;                 // 1:dataref����������,2:dataref���ݱ�����
    Uint8  board_addr;              // �忨��ַ
    Uint8  block_no;                // ���ƿ����?
    Uint8  fcda_no_h;               // FCDA���?(���ֽ�)
    Uint8  fcda_no_l;               // FCDA���?(���ֽ�)
    Uint8  subq_h;                  // Ʒ��(���ֽ�)
    Uint8  subq_l;                  // Ʒ��(���ֽ�)
    Uint8  reserved[2];
    char   dataref[64];
    char   subval[16];              // ȡ��ֵ,�ַ�������,��atof()ת��,����˫��λ��:0x00-�м�̬,0x40-��,0x80-��,0xC0-����̬
}SUBSTITUTE;

typedef struct
{
    int  (*func)();                 // �ص�����ָ��
    char  *name;                    // �ص���������
} FUNCTION_CALLBACK_TABLE;

typedef struct
{
    int   argc;                     // �ص��������βθ���
    float argv[33];                 // �ص��������β�
    float result;                   // �ص������ļ�����
} FUNCTION_CALLBACK_PARA;

extern int glb_func_table_num;      // �ص��������ұ��ĸ���
extern FUNCTION_CALLBACK_TABLE *glb_func_table;
extern FUNCTION_CALLBACK_PARA *glb_func_para;

// =====================================================================
// ͳһƷ�ʵĶ���(����ֵ0x0005)
#ifdef R213_Q16BITS
#define VALID_BIT           0x0001  // BIT0:  0-��Ч  1-����           'I' validty(0)
#define TEST_BIT            0x0002  // BIT1:  0-����  1-�Բദ�ڼ���̬ 'T' test(11)
#define LINK_OK_BIT         0x0004  // BIT2:  0-����  1-����           'L' linkErr(NR)
#define STRAP_ENA_BIT       0x0008  // BIT3:  0-�˳�  1-ѹ��Ͷ��       'E' strapEn(NR)
#define SYNC_ERR_BIT        0x0010  // BIT4:  0-����  1-MU��ͬ����־   'M' missing(NR)
#define SOURCE_BIT          0x0020  // BIT5:  0-����  1-���ݱ�ȡ��     'S' source(10)
#define INACCURATE_BIT      0x0040  // BIT6:  0-����  1-����ȷ             inaccurate(9)
#define INCONSIST_BIT       0x0080  // BIT7:  0-����  1-��һ��             inconsistent(8)

#define OLDDATA_BIT         0x0100  // BIT8:  0-����  1-��ֵ               oldData(7)
#define FAILURE_BIT         0x0200  // BIT9:  0-����  1-ʧ��               failure(6)
#define OSCILLATORY_BIT     0x0400  // BIT10: 0-����  1-����               oscillatory(5)
#define BADREFER_BIT        0x0800  // BIT11: 0-����  1-��������           badReference(4)
#define OUTOFRANGE_BIT      0x1000  // BIT12: 0-����  1-����Χ         'R' outOfRange(3)
#define OVERFLOW_BIT        0x2000  // BIT13: 0-����  1-�������?       'O' overflow(2)
#define VALID_BIT2          0x4000  // BIT14: 0-����  1-���ɵ�             validty(1)
#define OPBLOCKED_BIT       0x8000  // BIT15: 0-����  1-����               operatorBlocked(12)

#else
#define VALID_BIT           0x01    // BIT0: 0-��Ч 1-����             'I' Invalid
#define TEST_BIT            0x02    // BIT1: 0-���� 1-�Բദ�ڼ���̬   'T' Test
#define LINK_OK_BIT         0x04    // BIT2: 0-���� 1-����             'L' Linkerr
#define STRAP_ENA_BIT       0x08    // BIT3: 0-�˳� 1-ѹ��Ͷ��         'E' strapEn(NR add 20130716)
#define SYNC_ERR_BIT        0x10    // BIT4: 0-���� 1-MU��ͬ����־     'M' Missing
#define OVERFLOW_BIT        0x40    // BIT6: 0-���� 1-�������?         'O' Overflow
#define SOURCE_BIT          0x80    // BIT7: 0-���� 1-���ݱ�ȡ��       'S' Substitute
#endif

/*----------------------------------------�����쳣����---------------------------------------*/
#define  TRACE_CORE_TIME_IRQ           0          //core_timer
#define  TRACE_HTM0_IRQ                1          //HTM0�ж�
#define  TRACE_CAN1TX_IRQ              2          //CAN1�����ж�
#define  TRACE_CAN1RX_IRQ              3          //CAN1�����ж�
#define  TRACE_HTM1_IRQ                4          //HTM1�ж�
#define  TRACE_TIMER_IRQ               5          //��ʱ���ж�
#define  TRACE_MONITOR_ERR             6          //�ڴ����?
#define  TRACE_CAN2TX_IRQ              7          //CAN2�����ж�
#define  TRACE_CAN2RX_IRQ              8          //CAN2�����ж�
#define  TRACE_EXT_CAN1_TX_IRQ         9          //EXT_CAN1�����ж�
#define  TRACE_EXT_CAN1_RX_IRQ         10         //EXT_CAN1�����ж�
#define  TRACE_EXT_CAN2_TX_IRQ         11         //EXT_CAN2�����ж�
#define  TRACE_EXT_CAN2_RX_IRQ         12         //EXT_CAN2�����ж�
#define  TRACE_MAIN_LOOP               15         //��ѭ��
extern Uint8 unused_int_src;
extern Uint8 int_mode;


// =====================================================================
#define IEC103_COMM_ID      1
#define IEC61850_COMM_ID    2
#define LCD_COMM_ID         3
#define DNP_COMM_ID         4
#define MODBUS_COMM_ID      5
#define IEC104_COMM_ID      6
#define IEC101_COMM_ID      7
#define SC_COMM_ID          8
#define UBRIDGE_COMM_ID     9

#define SELECT              1
#define OPERATE             2
#define CANCEL              3

#define CHECK_NONE          0   // ����
#define CHECK_SYNC          1   // ��ͬ��
#define CHECK_NOVOLT        2   // ����ѹ
#define CHECK_LOOP          3   // ��ϻ�?
#define CHECK_LINE          4   // �ӵع���ѡ��
#define CHECK_AUTO          5   // һ��ң��(ң��ʱ��������,��ң���߼��Զ��ж�)
#define CHECK_SYNC_NOVOL    6   // ��ͬ�ڼ���ѹ

// orCat���ڲ���Լ
#define OWS_LOC             0   // ���ؼ��?
#define GWS_LOC             1   // Զ�����?,IEC103,IEC61850
#define AUTO_LOC            2   // �Զ�
#define LOCAL_LOC           3   // �͵�,LCD
#define PROCESS_LOC         4   // ���̲�͵�?

// orCat��61850��׼��Լ
#define ORCAT_NOT_SUPPORTED     0x00    // orCat is not supported
#define ORCAT_BAY_CONTROL       0x01    // Control operation issued from an operator using a client located at bay level
#define ORCAT_STATION_CONTROL   0x02    // Control operation issued from an operator using a client located at station level
#define ORCAT_REMOTE_CONTROL    0x03    // Control operation from a remote operater outside the substation (for example network control center)
#define ORCAT_AUTOMIC_BAY       0x04    // Control operation issued from an automatic function at bay level
#define ORCAT_AUTOMIC_STATION   0x05    // Control operation issued from an automatic function at station level
#define ORCAT_AUTOMIC_REMOTE    0x06    // Control operation issued from a automatic function outside of the substation
#define ORCAT_MAINTENANCE       0x07    // Control operation issued from a maintenance/service tool
#define ORCAT_PROCESS           0x08    // Status change occurred without control action (for example external trip of a circuit breaker or failure inside the breaker)

#define YK_CHECK_WORD       0xD2A3BFD8
#define YT_CHECK_WORD       0xD2A3B5F7

#if CPU_TYPE == MPC5200
typedef struct                  // ��Լģ�鷢�͸��߼�ģ��
{
    Uint16 console_id;          // 103����̨ID 61850��socket�ĵ��ֽ�����8λ+IP�ĵ��ֽ�
    Uint32 link_addr;           // ��Լ���ӵ�ַ
    Uint8  comm_id;             // ��ԼID 1=IEC103 2=IEC61850 3=LCD 4=DNP 5=MODBUS 6=IEC104 7=IEC101 8=SC
    Uint8  type;                // �������� 1=SELECT 2=OPERATE 3=CANCEL
    Uint8  cmd;                 // ���� 1=OPEN 2=CLOSE 4=STOP 4=SETVALUE
    Uint8  control_location;    // ����λ�� 0=OWS(���ؼ��?),1=GWS(Զ�����?),2=AUTO,3=LOCAL(�͵�),3+ORCAT_XXXX
    float  control_value;       // ң���趨ֵ
}COMM2LOGIC;

typedef struct                  
{
    Uint8 update_flag;          //每更新一次加1(用于查�?�方�?)
    Uint8 type;                 // SELECT/OPERATE/CANCEL
    Uint8 add_cause;            //  执�?�结�?
    Uint8 permit_index;         
    Uint32 permit_info;        
}LOGIC2COMM;

// ң��(��)����ͷ
typedef struct
{
    Uint16 rpt_addr;            // ����дָ��(ÿ��+1)
    Uint16 rpt_gate;            // ��������(��ǰ�Ѿ��γɵı��ĸ���)
    Uint16 rpt_num;             // ���ĸ���(��ֵ�趨�ı���������)
    Uint16 rpt_no;
    Uint16 rpt_gate_all;        // ��ʷ��������(��ǰ�Ѿ��γɵı��ĸ���),������ǰ����
    Uint16 nop[1];
    Uint32 crc_rpt;             // װ�ñ������crc�������¸��Ƶ�ʱ����Ҫ������ʷ����Ļָ�����?
} YKYT_HEADER;

// ң��(��)��������
typedef struct 
{
    struct timeval rpt_time;    // ����ʱ��
    Uint16 rpt_item_no;         // ÿ����Ŀһ�������?
    Uint16 item_index;          // ���ñ������?
    Uint16 console_id;          // ��̨ID��
    Uint8  comm_id;             // ��ԼID��: 1-IEC103 2-IEC61850 3-LCD
    Uint8  ctrl_loc;            // ����λ��: 0-OWS(���ؼ��?) 1-GWS(Զ�����?) 2-AUTO 3-LOCAL(�͵�)
    Uint8  ykyt_no;             // ң��(��)���?: ͬһ�β����������Ӧ��������?
    Uint8  cmd_type;            // ��������: 1-ѡ�� 2-ִ�� 3-ȡ��
    Uint8  cmd;                 // ң��(��)����
    Uint8  add_cause;           // ִ�н��?
    float  ctrl_value;          // ң������ֵ
    Uint8  his_flag:1;          // ��ʷ������?
    Uint8  nop[7];              // Ԥ��λ�ã�����
} YKYT_CONTENT;

typedef struct
{
    YKYT_HEADER header;
    YKYT_CONTENT content[1];    // ���Ĵ����ɲ�������
} YKYT_FILE;

extern int linkDigitalOrder(LOGIC2COMM *in,char *name,Uint16 ref_index,char comm_id,void (*pfunc)(void *,Uint16),void *args);
extern int linkAnalogOrder(LOGIC2COMM *in,char *name,Uint16 ref_index,char comm_id,void (*pfunc)(void *,Uint16),void *args);
extern void sendDigitalOrder(COMM2LOGIC *out);
extern void sendAnalogOrder(COMM2LOGIC *out);
extern void sendDigitalOrderWithReply(COMM2LOGIC *out);
extern void sendAnalogOrderWithReply(COMM2LOGIC *out);
#endif

extern void sendDigitalAck(Uint8 yk_no,Uint8 add_type,Uint8 add_cause,Uint8 comm_id,Uint8 permit_index,Uint32 permit_info);
extern void sendAnalogAck(Uint8 yk_no,Uint8 add_type,Uint8 add_cause,Uint8 comm_id,Uint8 permit_index,Uint32 permit_info);
extern void controlMsgProcess(char *data, int len);

#ifdef __cplusplus
}
#endif

#endif

