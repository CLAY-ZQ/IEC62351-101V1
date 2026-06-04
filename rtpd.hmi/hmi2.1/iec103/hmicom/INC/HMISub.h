
#ifndef _HMISub_H
#define _HMISub_H

#ifdef __cplusplus
extern "C" {
#endif

#include "uapcslave.h"
#include "Hmicommon.h"

#define MSB(x)  (((x) >> 8) & 0xff)   /* most signif byte of 2-byte integer */
#define LSB(x)  ((x) & 0xff)          /* least signif byte of 2-byte integer*/
#define MSW(x) (((x) >> 16) & 0xffff) /* most signif word of 2-word integer */
#define LSW(x) ((x) & 0xffff)         /* least signif byte of 2-word integer*/

/* swap the MSW with the LSW of a 32 bit integer */
#define WORDSWAP(x) (MSW(x) | (LSW(x) << 16))
#define BYTESWAP(x) (MSB(x) | (LSB(x) << 8))

#define LLSB(x) ((x) & 0xff)        /* 32bit word byte/word swap macros */
#define LNLSB(x) (((x) >> 8) & 0xff)
#define LNMSB(x) (((x) >> 16) & 0xff)
#define LMSB(x)  (((x) >> 24) & 0xff)
#define LONGSWAP(x) ((LLSB(x) << 24) | \
             (LNLSB(x) << 16)| \
             (LNMSB(x) << 8) | \
             (LMSB(x)))

//================================================================================
// HMI调试用公用宏定义 Create by YanDengxue at 2010-01-25 10:00
//================================================================================
// HMI进程异常跟踪宏定义
#define TRACE_EXCEPTION(fmt, args...)        printf("%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#define TRACE_EXCEPTION_SLAVE(fmt, args...)  printf("SLAVE:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#define TRACE_EXCEPTION_IEC103(fmt, args...) printf("IEC103:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#define TRACE_EXCEPTION_PRINT(fmt, args...)  printf("PRINT:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#define TRACE_EXCEPTION_MODBUS(fmt, args...) printf("MODBUS:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#define TRACE_EXCEPTION_DNP30(fmt, args...) printf("DNP30:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)

// SLAVE调试宏定义
#if (((defined DEBUG_SLAVE_FLAG) && (0 != DEBUG_SLAVE_FLAG)) || ((defined DEBUG_ALL_FLAG) && (0 != DEBUG_ALL_FLAG)))
#define DEBUG_SLAVE(fmt, args...) printf("SLAVE:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#else
#define DEBUG_SLAVE(fmt, args...) 
#endif

// IEC103调试宏定义
#if (((defined DEBUG_IEC103_FLAG) && (0 != DEBUG_IEC103_FLAG)) || ((defined DEBUG_ALL_FLAG) && (0 != DEBUG_ALL_FLAG)))
#define DEBUG_IEC103(fmt, args...) printf("IEC103:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#else
#define DEBUG_IEC103(fmt, args...) 
#endif

// PRINT调试宏定义
#if (((defined DEBUG_PRINT_FLAG) && (0 != DEBUG_PRINT_FLAG)) || ((defined DEBUG_ALL_FLAG) && (0 != DEBUG_ALL_FLAG)))
#define DEBUG_PRINT(fmt, args...) printf("PRINT:%s:%u:%s: "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##args)
#else
#define DEBUG_PRINT(fmt, args...) 
#endif

//================================================================================
// HMI输出信息公用宏定义
//================================================================================
// SLAVE输出信息宏定义
#define PRINT_TIP_SLAVE(fmt, args...) printf("mcputask TIP: %s(), "fmt"\r\n", __FUNCTION__, ##args)
//#define PRINT_TIP_SLAVE(fmt, args...)
#define PRINT_ERR_SLAVE(fmt, args...) printf("mcputask ERR: %s(), "fmt"\r\n", __FUNCTION__, ##args)

// IEC103输出信息宏定义
#define PRINT_TIP_IEC103(fmt, args...) printf("IEC103 TIP: %s(), "fmt"\r\n", __FUNCTION__, ##args)
//#define PRINT_TIP_IEC103(fmt, args...)
#define PRINT_ERR_IEC103(fmt, args...) printf("IEC103 ERR: %s(), "fmt"\r\n", __FUNCTION__, ##args)

// MODBUS输出信息宏定义
#define PRINT_TIP_MODBUS(fmt, args...) printf("MODBUS TIP: %s(), "fmt"\r\n", __FUNCTION__, ##args)
#define PRINT_ERR_MODBUS(fmt, args...) printf("MODBUS ERR: %s(), "fmt"\r\n", __FUNCTION__, ##args)

// PRINT输出信息宏定义
#define PRINT_TIP_PRINT(fmt, args...) printf("PRINT TIP: %s(), "fmt"\r\n", __FUNCTION__, ##args)
#define PRINT_ERR_PRINT(fmt, args...) printf("PRINT ERR: %s(), "fmt"\r\n", __FUNCTION__, ##args)

//================================================================================
// 程序返回结果 Create by YanDengxue at 2010-02-02 20:00
//================================================================================
#define NORMAL_ERROR       -1// 程序执行失败 
#define NORMAL_SUCCESS      0// 程序执行成功 
#define PTR_ERROR           NULL// 指针返回失败

//================================================================================
// HMI公用结构定义
//================================================================================
typedef union
{
    char c;
    int i;
    float f;
} UNION_4BYTE_VALUE;

// seven octet binary time
typedef struct 
{
    Uint8 ms_l;
    Uint8 ms_h;
    Uint8 minu;                  // minutes (low 6 bits)
    Uint8 hour;                  // summer time (high 1 bits), hour(low 5 bits)
    Uint8 date;                  // week (high 3 bits), date (low 5 bits)
    Uint8 month;                 // month (low 4 bits)
    Uint8 year;                  // year (low 7 bits)
} SEVEN_TIME;


typedef struct
{
    char item_str[NAME_STRING_LEN];
} STRING_ONE_STR;

typedef struct
{
    char item_str[2][NAME_STRING_LEN];
} STRING_TWO_STR;

typedef struct
{
    char item_str[32][NAME_STRING_LEN];
} STRING_ARRAY_STR;


typedef struct 
{
    STRING_ONE_STR name;        // 变量名
    STRING_TWO_STR desc;        // 变量中英文描述
} VAR_WITH_DESC_STR;

//typedef struct 
//{
//    STRING_TWO_STR name;        // 变量名(录波 变量名2个)
//    STRING_TWO_STR desc;        // 变量中英文描述
//} VAR2_WITH_DESC_STR;

typedef struct
{
    VALUE set_old_value;                   // 定值旧值
    VALUE set_new_value;                   // 定值新值
    struct timeval set_time_val;           // 定值修改时间
} CHANGED_SET_VALUE;

typedef struct
{
    VALUE set_old_value;                   // 定值旧值
    struct timeval set_time_val;           // 定值修改时间
} CHANGED_READY_SET_VALUE;

#define SDRAM_MAP_TO_NAND_DIR   "/home/wave/"
#define WAVE_REC_DEBUG_DIR      "/home/nrr/"
#define WAVE_REC_LOCAL_DIR      "/home/wave/"
#define WAVE_REC_NET_DIR        "/home/mnt/"
#define DYNAREC_DIR             "/home/dynarec/"           // 动态录波
#define WAVE_REC_EXTRACT_DIR    "/home/wave/extra_wave/"   // 暂态抽取录波

#define WAVE_FILE_NAME_MAX_LENGTH 64// 录波文件名最大长度


#define MAX_LANGUAGE_TYPE_NUM         3         //最多支持的语言种类
#define LANGUAGE_CHINESE              0
#define LANGUAGE_ENGLISH              1
#define LANGUAGE_OTHER                2
                                      
#define FORMAT_CTRL_SLAVE             0         // SLAVE输出使能
#define FORMAT_CTRL_LCD               1         // LCD输出使能
#define FORMAT_CTRL_IEC103            2         // IEC03输出使能         
#define FORMAT_CTRL_PRINT             3         // PRINT输出使能 
#define FORMAT_CTRL_UNIT_VAR          4         // 量纲可变
#define FORMAT_CTRL_NOT_REC           5         // 录波剔除位

#define REFER_LED_HOLD_INDEX          1
#define REFER_LED_COLOR_INDEX         2

#define REFER_FUN_INDEX               1
#define REFER_INF_INDEX               2
#define REFER_TRIP_BREAK              3         // 对于动作报文为附加信息1(按位使用,bit0是否为跳闸元件,bit1是否为PCS92X就地判据，bit2是否为GDWK出口报文)，对于变位报文为LCD是否主画面显示，对于自检报文为异常类型（广东稳控103）
#define REFER_AUX_INDEX               4         // 对于动作报文为附加信息2(按位使用) (交流印度海外按页分配优先级)，对于变位报文为是否硬压板
#define REFER_FILT_INDEX              5         // 事件滤波(消抖,展宽)时间长度(单位:ms)
#define REFER_KEY_INDEX               6         // 事件与status,valuea,b,c关联的关键字
 
#define SUB_RPT_AUX_DPI_INDEX         0         // 双点信息
#define SUB_RPT_AUX_REDUNDANT_INDEX   1         // 是否冗余
#define SUB_RPT_AUX_TRIGGER_INDEX     2         // 触发标志 bit2~3
 
#define REFER_ZGP_FACTOR              1

#define REFER_CTR_FUN_INDEX           2         // 1为LCD使用，因为配置人员总是希望使用B01.Lcd.yk_refer_table+B01.Iec103.telectrl_wave_trigger的方式，所以需要兼容
#define REFER_CTR_INF_INDEX           3
                                      
#define REFER_I_MIN_INDEX             1
#define REFER_PRINT_GROUP_INDEX       2
#define REFER_WAVE_INST_USER_PHASE_INDEX   3         // COMTRADE相别识别符（有效字符 A、B、C、N、AB、BC、CA）

#define REFER_WAVE_INST_DEBUG_PHASE_INDEX  1         // COMTRADE相别识别符（有效字符 A、B、C、N、AB、BC、CA）

//#define REFER_WAVE_TRIGER_PREDOT_INDEX  1
//#define REFER_WAVE_TRIGER_POSTDOT_INDEX 2
#define REFER_WAVE_TRIGER_EDGE_INDEX    1

#define REFER_WAVE_INST_AMP_INDEX     1
#define REFER_WAVE_TOTAL_DOT_INDEX    2

#define REFER_ANALOG_ENGLISH_INDEX    1
#define REFER_ANALOG_EACH_NUM_INDEX   2
//#define REFER_ANALOG_ANA_BIN_INDEX    3    // 0--模拟量组 1-开关量组
#define REFER_ANALOG_UART_INDEX       3    // 串口组标题

#define REFER_COMMON_EACH_NUM_INDEX   2    //各个引用表的个数

#define REFER_PULSE_GROUP_INDEX       1


#define REFER_TELEMETER_DB_INDEX      1
#define REFER_TELEMETER_ZERODB_INDEX  2

#define REFER_DLT645_VAR_2007TAB_INDEX 1
#define REFER_DLT645_VAR_2007_M_INDEX  2
#define REFER_DLT645_VAR_2007_N_INDEX  3
#define REFER_DLT645_VAR_1997TAB_INDEX 4
#define REFER_DLT645_VAR_1997_M_INDEX  5
#define REFER_DLT645_VAR_1997_N_INDEX  6

#define REFER_FAULT_FINISH_IDENTIFY   1// fault_info_finish标识符的位置,该标识符用于区分不同的保护装置

#define REFER_FAKE_RPT_FLAG_IDENTIFY  1// fake_rpt_flag标识符的位置,该标识符用于区分不同的保护装置

enum RPT_TYPE               {RPT_NULL,RPT_TRIP,RPT_SELFSUPERV,RPT_BINCHG,RPT_RUN,RPT_DEVMON,RPT_ADVTRIP,RPT_EWD};

#define COMPONENT_BUF_SIZE               8192 // 元件公用缓存大小

#define PRINT_WAVE_PAGE_MAX         32                 // 打印最多分页数
#define EACH_PAGE_ANALOG_MAX_NUM    24                 // 每页模拟量最多路数
#define EACH_PAGE_PULSE_MAX_NUM     32                 // 每页打印脉冲最多路数(1长字,便于移位等操作)

#define EWD_TYPE_COM 0                                 // 通用
#define EWD_TYPE_TRP 1                                 // 动作
#define EWD_TYPE_ALM 2                                 // 自检
#define EWD_TYPE_CHG 3                                 // 变位

typedef struct 
{
#ifdef APP_DC
    Uint8 settinggrps_buf[8192];         // 最大可以支持定值分组数为 8192-4/(sizeof(SETTINGRPS)-4) = 8188/(50*3+16) = 49
#endif
    SETTINGRPS *p_settinggrps;

    Uint8 devicedesc_buf[2048];
    DEVICEDESC *p_devicedesc;
} MEM_SYS_TO_APP_STR;

extern int init_cnt;	// 装置上电或者定值整定重启初始化计数器

extern Uint16 swapInt16(Uint16 value);
extern Uint32 swapInt32(Uint32 value);
extern int judgeUint16Valid2Pow(Uint16 value);

extern int convBaud(Uint32 baudrate);
extern void getCurrentSevenTime(SEVEN_TIME* p_current_time);

extern int getPrecisionFromFormat(DESCRIPTION *p_signal_desc,char *p_m,char *p_n);
extern Uint8 hexToAscHalfByte(Uint8 halfbyte);
extern void  fillTwoAscCode(Uint8* ptr,Uint8 data_in);
extern void  fillFourAscCode(Uint8* ptr,Uint16 data_in);
extern void  fillEightAscCode(char* ptr,Uint32 data_in);
extern void changeArrowToNull(char* str_in);

extern int copyGlbSettingGrps(MEM_SYS_TO_APP_STR *p_sys_to_app,SETTINGRPS *input_ptr);
extern void copyGlbSettingDesc(MEM_SYS_TO_APP_STR *p_sys_to_client,DESCRIPTION *input_ptr);
extern void copyGlbRdSettingValue(MEM_SYS_TO_APP_STR *p_sys_to_client,VALUE *input_ptr);
extern void copyGlbWrSettingValue(MEM_SYS_TO_APP_STR *p_sys_to_client,VALUE *input_ptr);
extern void copyGlbSignalDesc(MEM_SYS_TO_APP_STR *p_sys_to_client,DESCRIPTION *input_ptr);
extern void copyGlbDeviceDesc(MEM_SYS_TO_APP_STR *p_sys_to_client,DEVICEDESC *input_ptr);
extern void copyGlbBoardInfo(MEM_SYS_TO_APP_STR *p_sys_to_client,BOARDDESC *input_ptr);
extern int copySignalDecs(DESCRIPTION **destination_ptr,REFPARAMETER *refer_table);
extern DESCRIPTION* appGetSignalDesc(DESCRIPTION **destination_ptr,int num,Uint8 *name);
extern int checkFormatString(char *p_format);
extern int getDescFormatCtrlValue(DESCRIPTION* p_signal_desc,int *p_ctrl_value);
extern int changeFloatValueWithUnit(float in_value,float *p_out_value);
extern int getUnitWithUnitVar(DESCRIPTION* p_signal_desc,char *p_out_unit,int unit_k);
extern int getFormatbValue(DESCRIPTION* p_signal_desc);
extern void longSecToManTime(Uint32 tv_sec,char* p_man_time);
extern void longSecAndVsecToManTime(Uint32 tv_sec,Uint16 tv_msec,char* p_man_time);

extern int readOneValidLine(FILE *fp,char *out_str);
extern int findCfgKeySection(FILE *fp,const char* key_str);
extern int getCfgFileOneSectionRowNum(FILE *fp,const char* key_str);
extern int getCfgFileOneSectionNum(FILE *fp,const char* key_str,int* p_column_num);
extern int getCfgFileOneSectionItem(FILE *fp,const char* key_str,STRING_ONE_STR* p_output_name);
extern int calcArraySum(int num,int *p_input);

extern double* getCurentSectionSettingInPool(SETTINGRPS *p_group, int item_no,double *p_set);
extern double* getSpecificSectionSettingInPool(SETTINGRPS *p_group, int section, int item_no,double *p_set);
extern int getSignalName(char* p_input,char* p_output);
extern int getSignalAttribute(char* p_input,int index,char* p_output);
extern char * getStringByStartEnd(char* in_str,char* p_start,char *p_end);

extern int rmDirFile(char const *dir_name);// 清空dir_name指定的文件夹下的所有文件

extern int descValueFormatToBuffer(DESCRIPTION* p_signal_desc, IN_VALUE* p_in_value, char *p_str_buf);
extern int setValueFormatToBuffer(DESCRIPTION* p_signal_desc, VALUE* p_value, Uint8 lang_type, char *p_str_buf);

extern char *getStringByFormat(char *prm_str, const char *begin_str, const char *end_str);

extern int regFilesClassInfo(FILES_CLASS_DAT *p_file, FILES_CLASS_CONTENT *p_info);

extern int8 judgeDescSign(DESCRIPTION *p_signal_desc);
extern void formatHdrTimeStr(char *src_str,char *det_str,Uint8 time_fmt);
extern void formatDateStr(char *src_str,char *det_str,Uint8 time_fmt);
extern void longSecToManTimeWithTimeFmt(Uint32 tv_sec,char* p_man_time,Uint8 time_fmt);
extern void longSecAndVsecToManTimeWithTimeFmt(Uint32 tv_sec,Uint16 tv_msec,char* p_man_time,Uint8 time_fmt);
extern void HEX_TO_BCD_FLOAT(float value,Uint8 * Data_TAB,Uint8 m,Uint8 n);
// CRC32 IEEE 802.3 
extern void GenCrc32Tbl(void);
extern Uint32 CalcCRC32File(void *DataBuff,Uint32 BufLen);
extern Uint32 CalcCRC32Block(void *DataBuff,Uint32 BufLen, Uint32 CRC_REC);
#ifdef __cplusplus
}
#endif

#endif /* _HMISub_H */

