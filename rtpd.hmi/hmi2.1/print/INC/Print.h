
#ifndef _Print_H
#define _Print_H

#include <semaphore.h>

#include "uapcslave.h"

#include "PrintExtern.h"
#include "EventExtern.h"
#include "WaveExtern.h"
#include "DataLogExtern.h"
#include "HMISub.h"
#include "Hmicommon.h"
#include "listbuf.h"

#define MULTISET_PRINT_RECSET       0x08               // 本组定值在打印录波定值时打印；暂时不用
#define MULTISET_MULTI_SECTION      0x01               // 多区定值标志

#define PAPER_WIDTH                 (8*180)            // 打印纸宽度
#define PRINT_BUF_LENGTH            4350               // 打印缓存=8*180*3列+30
#define PRINT_LINE_CHAR_LEN         120                // 打印一行最多字符数
#define PRINT_LINE_ACT_CHAR_LEN     114                // 打印一行实际字符数
#define NET_BUFFER_MAX_LENGTH       (PRINT_BUF_LENGTH+16)   //发送及接收缓存空间

#define PRINT_MAX_BREAKER_NUM_ONCE  128

#define WITHOUT_RETURN               0
#define WITH_RETURN                  1

#define PRINT_RECV_BUF               1023

#define MAX_INDEX_NUM                4096

#define PRINT_DOT_PER_CYCLE          24

#define FAULT_INFO_MATRIX_NUM        32
#define FAULT_INFO_DISPLAY_NONZERO   0x01               // 1表示故障信息为0时不显示和打印,0表示任意值均显示
#define FAULT_INFO_FORWARD           0x02               // 1表示在动作报文前打印该故障信息,0表示在动作报文后打印
#define FAULT_INFO_MATRIX            0x04               // 1表示16进制数据按位展开,最多支持32位,0表示正常打印
#define FAULT_INFO_MATRIX_COMBINE    0x08               // 1表示16进制数据按位展开时,需要合并,0表示不合并
                                                        // 16进制数据按位展开打印描述必要条件:单位必须是H，数据类型是%X或%x，配有引用表B01.Print.fault_info_matrix_refer_table

#define PRINT_SETTING_TABLE_MAX      256
#define PRINT_SETTING_TABLE_GROUP_INDEX        3        // 多区定值标志
#define REFER_SETTING_TABLE_CHINESE    0
#define REFER_SETTING_TABLE_ENGLISH    1
#define REFER_SETTING_TABLE_TSL        2    
#define REFER_SETTING_TABLE_TD         3
#define REFER_SETTING_TABLE_RE         4                // 0--中文标题 1-英文标题 2--定值引用表 3--表格类型索引 4--重复计数

#define BIT_TABLE_VAL   0x0001
#define BIT_TABLE_DES   0x0002
#define BIT_TABLE_MAX   0x0004
#define BIT_TABLE_MIN   0x0008
#define BIT_TABLE_STEP  0x0010
#define BIT_TABLE_UNIT  0x0020
#define BIT_TABLE_DEF   0x0040
#define BIT_TABLE_INDEX 0x0080
#define BIT_TABLE_INC   0x8000
#define PRINT_ITEM_TABLE_MAX         512
#define PRINT_LINE_TABLE_MAX         256
#define PRINT_ROW_TABLE_MAX          128

#define CHAN_SELF_STAT_NUM  4

typedef struct
{
    Uint16 line_num;
    Uint16 row_num;
    Uint16 set_num;                                     // 需要的定值或者采样值的个数
    Uint16 rec_num;                                     // 需要填充单元格的个数
    Uint16 coordinate_x[PRINT_ITEM_TABLE_MAX];
    Uint16 coordinate_y[PRINT_ITEM_TABLE_MAX];
    Uint16 rectangle_x[PRINT_ITEM_TABLE_MAX];
    Uint16 rectangle_y[PRINT_ITEM_TABLE_MAX];
    Uint16 width_x[PRINT_ITEM_TABLE_MAX];
    Uint16 width_y[PRINT_ITEM_TABLE_MAX];
    Uint16 type_flag[PRINT_ITEM_TABLE_MAX];             // 0-值，1-描述，2-最大值，3-最小值，4-步长，5-单位，6-序号，7-是否增加位
    Uint16 times;                                       // 重复次数
    char   str[PRINT_LINE_TABLE_MAX][PRINT_ROW_TABLE_MAX];// 256行，每行不超过128个字符，32K大小
} TABLE_ITEM;
typedef struct
{
    void (*printFunction)();                            // 功能函数
    char*  print_function_name;                         // 功能函数名称描述
} PRINT_FUN_STR_STR;

typedef struct
{
	LANGUAGE_NODE **p_language_node;
	char *identity_str;
} PRINT_TRANSLATE_STR;

typedef struct
{
    double *p_analog_max;            // 最大值
    double *p_analog_buf;
    double *p_analog_coef_a;
    double *p_analog_coef_b;
    Uint16 *p_user_bin_buf;
    Uint16 *p_debug_bin_buf;
    VALUE  *p_set_buf;
    WAVE_CONTENT content;
} NFLASH_WAVE_DATA;

typedef struct
{
    Uint16 base_index;                                       // 某个基本单组的索引号

    Uint8 group_num;                                         // 一行波形中的小的组数(也即标度组数)
    float group_norm[EACH_PAGE_ANALOG_MAX_NUM];               // 一行波形中每一小组的RSV
    float group_prm[EACH_PAGE_ANALOG_MAX_NUM];                // 一行波形中每一小组的RFA
    Uint8 group_column_num[EACH_PAGE_ANALOG_MAX_NUM];         // 一行波形中每一小组包含波形个数
    double group_dada_max[EACH_PAGE_ANALOG_MAX_NUM];          // 一行波形中每一小组包含波形每个通道数据最大值
    char wave_unit[EACH_PAGE_ANALOG_MAX_NUM][8];             // 打印波形各个量量纲
    STRING_ONE_STR wave_format[EACH_PAGE_ANALOG_MAX_NUM];     // 打印波形各个量输出格式
    double max_value[EACH_PAGE_ANALOG_MAX_NUM];               // 打印波形各组量的最大值
    float limen_value[EACH_PAGE_ANALOG_MAX_NUM];              // 打印波形各组量的最大值的最小值(最小值为最小精工电流)
    Uint16 pulse_index[EACH_PAGE_PULSE_MAX_NUM];            // 某个单组波形的打印脉冲在pulse_refer_talbe中的偏移
    Uint16 position[EACH_PAGE_PULSE_MAX_NUM+EACH_PAGE_ANALOG_MAX_NUM];    // 打印脉冲及波形居中位置
    Uint16 wave_shift[EACH_PAGE_ANALOG_MAX_NUM][EACH_PAGE_ANALOG_MAX_NUM];  // 打印波形各个量在读取波形数据时相对于第一通道的偏移
    DESCRIPTION *p_description[EACH_PAGE_ANALOG_MAX_NUM][EACH_PAGE_ANALOG_MAX_NUM]; // 模拟量描述

    Uint16 unit_width;                                       // 单元象素宽度
    Uint16 graph_width;                                      // 图形象素宽度
    Uint16 line_number;                                      // 打印行数（用于1个及2个周波分隔线控制）
    Uint32 pulse_value;                                      // 跳闸脉冲值
    Uint32 pulse_last_value;                                 // 跳闸脉冲上点值
    double wave_stamp;                                       // 打印到的当前相对时间(时间戳)
    EVENT_CONTENT* p_pulse_rpt;                              // 打印脉冲报文
    int pulse_rpt_num;                                       // 打印脉冲报文的个数

} PRINT_SPECIFIC_INFO;             // 针对某页打印的相关信息

typedef struct {
    #include "BaseComponent.h"
    
    // 输入变量
    Uint8 *p_signal_desc_modified;
    Uint8 *p_setting_modified;
    Uint8 *p_opt_print_input;              // 24V打印开入
    Uint8 *p_print_cancel;
    Uint8 *p_trip_rpt_update;
    Uint8 *p_selfsuperv_rpt_update;
    Uint8 *p_binchg_rpt_update;
    Uint8 *p_wave_nof_update;
    
    // 输出变量
    Uint8 print_ing;                       // 正在打印
    Uint8 print_offline;
    Uint32 timer_beat;					   // 进程监视,心跳计数器
    
    // 参数
    char component_args[NAME_STRING_LEN];
    Uint32 print_baudrate;
    Uint8 time_fmt;
    Uint8 auto_print_enable;
    Uint8 printer_high_speed;
    Uint8 language_type;
    Uint8 device_type_id;				     // 装置类型识别码
    float system_frequency;   
    Uint8 protocol_103_function_type;        // 主功能类型
    int wave_nof_dot_max_num;                // 扰动数据每个NOF最大录波点数(与WAVE元件相同)
    Uint8 procotol_103_acc_start;            // ACC通道号起始值
    char   station_name[64];// 厂站名称
    char   pri_device_name[64];// 一次设备名称，对应国网标准化的“被保护设备”
    char   pri_device_no[64];// 一次设备编号

    // 各个报文SRAM文件指针
    EVENT_FILE *sram_run_file;
    EVENT_FILE *sram_trip_file;
    EVENT_FILE *sram_selfsuperv_file;
    EVENT_FILE *sram_binchg_file;
    EVENT_FILE *sram_pulse_file;
    EVENT_FILE_RSV *sdram_run_file;
    EVENT_FILE_RSV *sdram_trip_file;
    EVENT_FILE_RSV *sdram_selfsuperv_file;
    EVENT_FILE_RSV *sdram_binchg_file;
    EVENT_FILE_RSV *sdram_pulse_file;
    EVENT_WITH_DATA_FILE *sram_ewd_file;	// 带值报告涉及到单位，暂不处理 
    CHAN_SUPERV_FILE *sram_chansuperv_file[CHAN_SELF_STAT_NUM];
    CHAN_STATISTIC_FILE *sram_chanstatistic_file[CHAN_SELF_STAT_NUM];
    WAVE_FILE *sram_wave_file;
    WAVE_FILE *sram_wave_lock_file;

    // 内部变量
    int print_fd;                           // 打开print口返回的文件描述符
    int init_finish;
    int htm1_frequency;
    
    int print_busy_cnt;
    Uint8 print_canceled;
    Uint8 setting_modified_old;
    Uint8 printer_offline;
    Uint8 printer_update;
    Uint8 print_port_opened;
    Uint8 print_opt_old;
    Uint8 first_auto_print_flag;

    char print_buf[PRINT_BUF_LENGTH];
    char *print_ptr;
    char print_title_device_no[3][NAME_STRING_LEN];
    Uint32 old_rec_total_dot_num;
    
    // 自动打印
    Uint16 print_trip_addr;                 // 用于自动打印的动作报文指针
    Uint16 print_selfsuperv_addr;
    Uint16 print_binchg_addr;
    Uint16 print_ewd_addr;
    
    // 模拟量
    REFPARAMETER* analog_title_refer_table;          // 中英文以':' 分隔,不同组标题以';'相隔
    int *p_analog_each_group_num_value;
    DESCRIPTION** analog_description;
    Uint8 *p_analog_ctrl_value;
    REFPARAMETER* analog_refer_table;
    Uint32 all_analog_content_num;
    SIGNAL_VALUE** p_analog_value;
    IN_VALUE *p_present_value;

    // 定值
    REFPARAMETER* matrix_name_refer_table;
    DESCRIPTION** setting_description;
    Uint8 *p_setting_ctrl_value;
    Uint32 *p_setting_content_num;
    Uint32 all_setting_content_num;
    Uint8 new_print_recent_set_flag;
    Uint32 *sram_print_time;
    VALUE *sram_set_recent_modify_buf[2];
	double **p_set_buf;

    // 表格打印相关
    REFPARAMETER* setting_table_group_refer_table;                              // 表格分组引用表
    REFPARAMETER* setting_table_define_refer_table;                             // 表格定义引用表
    REFPARAMETER* setting_table_value_refer_table[PRINT_SETTING_TABLE_MAX];     // 动态注册的表格定值引用表
    Uint8 setting_table_value_refer_table_used[PRINT_SETTING_TABLE_MAX];        // 动态注册的表格定值引用表初始化标记
    Uint8 setting_table_count_num;                                              // 表格的个数
    Uint16 *setting_table_item_num;                                             // 每个表格的元素个数
    Uint16 **setting_table_group_list;                                          // 定值组，  对应SETTING结构体的group
    Uint16 **setting_table_index_list;                                          // 定值序号，对应SETTING结构体的inf

    // 动作元件
    DESCRIPTION** trip_description;
    REFPARAMETER* trip_refer_table;
    Uint8 *p_trip_ctrl_value;
    Uint8 *p_trip_fun_value;
    Uint8 *p_trip_inf_value;
//  Uint16 *p_trip_gin_value;
    SIGNAL_VALUE** p_trip_value;
    STRING_ONE_STR print_breaker_once[PRINT_MAX_BREAKER_NUM_ONCE];
    
    // 装置自检
    DESCRIPTION** selfsuperv_description;
    REFPARAMETER* selfsuperv_refer_table;
    Uint8 *p_selfsuperv_ctrl_value;
    Uint8 *p_selfsuperv_fun_value;
    Uint8 *p_selfsuperv_inf_value;
//  Uint16 *p_selfsuperv_gin_value;
    SIGNAL_VALUE** p_selfsuperv_value;
//  Uint16 *p_selfsuperv_offset_in_bin;
//  Uint16 selfsuperv_ctrl_num;

    // 变位信息
    DESCRIPTION** binchg_description;
    REFPARAMETER* binchg_refer_table;
    Uint8 *p_binchg_ctrl_value;
    Uint8 *p_binchg_fun_value;
    Uint8 *p_binchg_inf_value;
//  Uint16 *p_binchg_gin_value;
    SIGNAL_VALUE** p_binchg_value;
//  Uint16 *p_binchg_offset_in_bin;
//  Uint16 binchg_ctrl_num;
    Uint8 *p_binchg_bi_value;                // 是否为硬压板
    
    // 运行报告
    DESCRIPTION** run_description;
    REFPARAMETER* run_refer_table;
    Uint8 *p_run_ctrl_value;
//  Uint16 *p_run_gin_value;
    SIGNAL_VALUE** p_run_value;

    // 带值报告
    DESCRIPTION** ewd_description;
    REFPARAMETER* ewd_refer_table;
    Uint16 ewd_ctrl_num;
    Uint8 *p_ewd_ctrl_value;

    DESCRIPTION **p_ewd_data_desc;
    REFPARAMETER *ewd_data_refer_table;
    Uint16 ewd_data_ctrl_num;
    Uint8 *p_ewd_data_ctrl_value;
    
    // 通道自检报告
    REFPARAMETER* chan_superv_refer_table[CHAN_SELF_STAT_NUM];
    CHAN_SUPERV_FILE *sram_lock_chan_superv_file;
    Uint32 chan_superv_file_size;

    // 通道统计报告
    REFPARAMETER* chan_statistic_refer_table[CHAN_SELF_STAT_NUM];
    DESCRIPTION** chan_statistic_description[CHAN_SELF_STAT_NUM];
    Uint8 *p_chan_statistic_ctrl_value[CHAN_SELF_STAT_NUM];

    // 故障信息
    REFPARAMETER* fault_info_refer_table;
    DESCRIPTION** fault_info_description;
    Uint8  *fault_info_option_flag_org;   // 为16进制,bit0:1表示故障信息为0时不显示和打印,0表示任意值均显示; bit1:1表示在动作报文前打印该故障信息,0表示在动作报文后打印; 
                                          // bit2:1表示16进制数据按位展开,最多支持32位,0表示正常打印; bit3:1表示16进制数据按位展开时,需要合并,0表示不合并; 
    REFPARAMETER* fault_info_matrix_refer_table; // 故障信息16进制数据按位展开描述引用表
    DESCRIPTION** fault_info_matrix_description;

    // 启动前状态量
    REFPARAMETER* pretrig_info_refer_table;
    DESCRIPTION** pretrig_info_description;
    
    REFPARAMETER* wave_inst_user_refer_table;
    DESCRIPTION** wave_analog_description;
    Uint8 *p_wave_analog_ctrl_value;
    Uint16 wave_inst_user_ctrl_num;
    Uint8 *acc_number;                                               // 通道编号
    HDR_TRIPINFO *hdr_trip_info;
    HDR_FAULTINFO *hdr_fault_info;
    HDR_PRETRIG_INFO *hdr_pretrig_info;

    REFPARAMETER* wave_bin_user_refer_table;                         // 跳闸脉冲必须同时放于本引用表中，否则打印时取不到初始值
    DESCRIPTION** wave_bin_description;
    Uint8 *p_wave_bin_ctrl_value;
    Uint32 wave_user_bin_int16_num;
    Uint16 wave_bin_user_ctrl_num;
    
    REFPARAMETER* wave_pulse_refer_table;
    DESCRIPTION** wave_pulse_description;
    Uint8 *p_wave_pulse_ctrl_value;

    float *p_wave_i_min_op_value;                                    // 最小精工电流(用于设置打印门坎)
    float *p_wave_i_min_op_ctrl_value;                               // 最小精工电流(用于设置打印门坎)(经过ctrl处理的)
    
    // 波形打印分页
    REFPARAMETER* wave_title_refer_table;                            // 分页页标题 最大支持32页
    Uint32 *p_wave_page_value;
    Uint16 each_page_analog_num[PRINT_WAVE_PAGE_MAX];                // 每页包含的波形通道个数(经过ctrl处理)
    Uint16 each_page_pulse_num[PRINT_WAVE_PAGE_MAX];                 // 每页包含的脉冲个数(经过ctrl处理)
    Uint16 *p_each_page_analog_offset[PRINT_WAVE_PAGE_MAX];          // 每页包含的波形通道在wave_inst_user_refer_table中的偏移(经过ctrl处理)
    Uint16 *p_each_page_pulse_offset[PRINT_WAVE_PAGE_MAX];           // 每页包含的波形通道在wave_bin_user_refer_table中的偏移(经过ctrl处理)
    Uint16 *p_wave_pulse_page_value;

    // 记录类型引用表
    REFPARAMETER* data_log_type_refer_table;
    Uint8 *p_data_log_type;
    STRING_ONE_STR *data_log_ctrl_filename;
    STRING_ONE_STR *data_log_file_ctrl_filename;
    DATA_LOG_CTRL **sram_data_log_ctrl;
    DATA_LOG_FILE_CTRL **sram_data_log_file_ctrl;

    // 记录触发引用表
    REFPARAMETER* data_log_trig_refer_table;
    DESCRIPTION **data_log_trig_description;

    // 记录内容引用表
    REFPARAMETER* data_log_item_refer_table;
    DESCRIPTION **data_log_item_description;

    NFLASH_WAVE_DATA  nflash_wave_data;
    Uint8 print_rec_set_flag;
    PRINT_SPECIFIC_INFO specific_info;

    // FIFO命令相关
    Uint8 link_rcv_buf[PRINT_RECV_BUF+1];
    Uint16 link_rcv_buf_wr_ptr;
    Uint16 link_rcv_buf_rd_ptr;
    Uint16 link_proc_buf_wr_ptr;
    Uint16 link_proc_buf_rd_ptr;
    Uint8 link_proc_buf[PRINT_RECV_BUF+1];
    Uint16 link_rpt_char_index;
    Uint8 link_rpt_check_sum;
    
    Uint32 print_busy_sta;
    Uint16 printed_line_num;
    Uint16 print_debug_cnt;
    Uint32 printed_char_num;

    int fifo_fd;
    
    PRINT_FIFO_CMD print_fifo_cmd;
    
    // 网络PTS打印相关
    int connected;                     // TCP已连接
    int socket_valid;                  // TCP连接有效
    int tcp_socket;                    // TCP socket id
    int socket_print_canceled;         // 网络PTS发送的打印取消命令
    int rd_cursor;                     // SOCKET缓存指针
    char rd_buf[NET_BUFFER_MAX_LENGTH];// SOCKET缓存
    char wr_buf[NET_BUFFER_MAX_LENGTH];// SOCKET缓存
    Uint8  tcp_timeout;                // TCP超时标志
    Uint32 tcp_timeout_cnt;            // TCP超时计数器
    Uint16 net_pts_port;               // TCP监听端口号
    int socket_fifo_fd;                // 内部传输数据用FIFO
    pthread_mutex_t l1_mutex;          // 缓存信号量
    pthread_mutex_t msg_send_mutex;    // 数据发送信号量
    struct LBC* l1_list_buf;           // 数据缓存
    
    MEM_SYS_TO_APP_STR sys_to_app;
    
    Uint16 index_array[MAX_INDEX_NUM];             // 用于存储打印时对应的索引
} PRINT;


extern PRINT *newPrint(Component *Parent,const char *Name);
extern int initPrint(PRINT *dp);

extern void asynchronousProcess(PRINT *dp);
extern void timerTask(PRINT *dp);

extern int printAddrSyncEventAddr(PRINT *dp);
extern void* printGetFunAddr(PRINT *dp,char* function_str);
extern int printUartInit(PRINT *dp);
extern void initPrinter(PRINT *dp);
extern void printHeaderLine(PRINT *dp,char *header_str);
extern void printComplete(PRINT *dp);
extern void clearPrintBuf(PRINT *dp);
extern void printCharLine(PRINT *dp,int if_return);
extern void printStringLine(PRINT *dp,char* string,int if_return);
extern void addStringToPrintBuf(PRINT *dp,char* string);
extern void addStringToPrintBufAndModifyPtr(PRINT *dp,char* string,int offset);
extern int getEventSramFile(PRINT *dp);
extern void setRecentValCopy(PRINT *dp,Uint8 init_flag);

// PrintFifoProc.c
extern int getPrintCmdFromFifo(PRINT *dp, int fd);
extern void copyOneCharToProcBuf(PRINT *dp,Uint8 c);
extern void clearProcBuf(PRINT *dp);


// PrintFunction.c
extern void printIdentityNo(PRINT *dp);
extern void printIdentity(PRINT *dp);
extern void printPresentValue(PRINT *dp);
extern void printSettings(PRINT *dp);
extern void printRecentModifySet(PRINT *dp);

extern void printOneItemRpt(PRINT *dp,Uint16 rpt_no,Uint8 rpt_type);

extern void printTripRpt(PRINT *dp);
extern void printAutoTrip(PRINT *dp);
extern void printOneDrawoffTripRpt(PRINT *dp);
extern int printDrawoffTripRpt(PRINT *dp);
extern void printOscillogram(PRINT *dp);
extern void printOscillogramWithPara(PRINT *dp);

extern void printEventInitState(PRINT *dp,Uint8 with_para);
extern Uint16 printStasticEventChangeNum(PRINT *dp,Uint16 addr_ptr);
// extern void printOneTypeEventChange(PRINT *dp,EVENT_CONTENT* p_event_rpt,Uint16 changed_num,DESCRIPTION** signal_desc,Uint32 pickup_time_sec,Uint16 pickup_time_msec);
extern void printOneTypeEventChange(PRINT *dp,EVENT_CONTENT* p_event_rpt,Uint16 changed_num,DESCRIPTION** signal_desc,Uint32 pickup_htm_ticks);
extern void printEventChangeState(PRINT *dp,Uint8 with_para);

extern void printWaveNof(PRINT *dp);
extern int calWaveParameter(PRINT *dp);
extern int printAmplitude(PRINT *dp);
extern int printWaveScale(PRINT *dp);
extern void printPulseDescrip(PRINT *dp);
extern void printWaveHead(PRINT *dp);
extern void setWaveAxis(PRINT *dp,Uint16 wave_frequency,Uint16 *mark_flag);
extern void processTripPulse(PRINT *dp,Uint16 frequency,Uint8 fan_index,Uint16 print_line_index,Uint8 lit_line_index);
extern int setTripPulse(PRINT *dp,Uint16 frequency,Uint8 fan_index,Uint16 print_line_index,int print_dot_num,double *p_pulse_time);
extern void setWaveInstant(PRINT *dp,Uint8 fan_index,Uint16 print_line_index,int print_dot_num,int fan_print_line_num);
extern void setWaveAmplitude(PRINT *dp,Uint8 fan_index,Uint16 print_line_index,int print_dot_num);
extern void setWaveDotAxis(PRINT *dp,Uint8 end_line);
extern void printWaveForm(PRINT *dp);

extern void printOneSelfsupervRpt(PRINT *dp,Uint16 addr_ptr);
extern void printAutoSelfsuperv(PRINT *dp);
extern void printSelfsupervRpt(PRINT *dp);

extern void printOneBinchgRpt(PRINT *dp,Uint16 addr_ptr);
extern void printAutoSwitch(PRINT *dp);
extern void printBinchgRpt(PRINT *dp);

extern void print103Inf(PRINT *dp);
extern void print103FunInf(PRINT *dp);
extern void print103GroupNO(PRINT *dp);
extern void print103AccTable(PRINT *dp);

extern void printSettingTables(PRINT *dp);

extern void printOneEwdItemRpt(PRINT *dp,Uint16 rpt_no,Uint8 rpt_type);

extern void printOneEwdRpt(PRINT *dp,Uint16 addr_ptr);
extern void printAutoEwd(PRINT *dp);
extern void printEwdRpt(PRINT *dp);

#endif /* _Print_H */
