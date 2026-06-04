
#ifndef _Wave_H
#define _Wave_H

#include <semaphore.h>

#include "WaveExtern.h"
#include "EventExtern.h"
#include "HMISub.h"

/*******************************************************************/
// 波形信息
// 在SDRAM中分配 (在任务中使用) , 该信息在线程中被读取并赋值到SRAM中
typedef struct
{
    Uint16 freq_index[WAVE_FAN_MAX];
    double  *p_analog_max;// 最大值
    double  *p_analog_max_debug;// 最大值
    IN_VALUE *p_analog_buffer;
    IN_VALUE *p_analog_buffer_debug;
    Uint8  *p_binary_buffer;
    Uint8  *p_binary_buffer_debug;
    IN_VALUE *p_fault_info;// 故障信息
    IN_VALUE *p_pretrig_info;// 启动前状态量
    Uint8  fault_info_finish;// 本地故障信息结束标识
    Uint8  pretrig_info_finish;// 启动前状态量结束标识
    Uint8  nof_thread_finish;// 波形写入nand完成标识
    Uint8  rsv1;
    Uint16 wave_bay_no;
    Uint16 rsv2;
    WAVE_CONTENT content;
} WAVE_DATA;


/*******************************************************************/
#define NOT_HTM_COMM_WAY                 ((1 << CAN0) | (1 << CAN1) |(1 << LOCAL) | (1 << FIFO))

#define SDRAM_WAVE_BLOCK_MAX             4
//#define SDRAM_NOF_MAX                    4
//#define SDRAM_NOF_MASK                   (SDRAM_NOF_MAX - 1)

#define CAN_LOCAL_BUF_SIZE               0xFFF

#define COMTRADE_1991                    1991
#define COMTRADE_1999                    1999

#define REC_WAVE_INST                    0   // 瞬时值/幅值
#define REC_WAVE_AMP                     1

#define NOF_THREAD_UNFINISH              0x55
#define NOF_THREAD_FINISH                0xAA

#define WAVE_REDUNDANT_SIZE              (16*1024)       // 录波FLASH至少剩余空间大小,单位K

#define WAVE_WRFLASH_BUF_SIZE            (256*1024)     // 录波写盘缓存256kByte
#define WAVE_WRFLASH_SAVE_LIMEN          (240*1024)     // 录波缓存存储上限值240kByte，超过时需执行一次写盘操作，注意 WAVE_WRFLASH_BUF_LIMEN < WAVE_WRFLASH_BUF_SIZE
#define WAVE_WRFLASH_ONCE_LIMEN          (16*1024)      // 单次写录波缓存上限16kByte，注意 (WAVE_WRFLASH_SAVE_LIMEN + WAVE_WRFLASH_ONCE_LIMEN) <= WAVE_WRFLASH_BUF_SIZE

//#define WAVE_TRIG_EDGE_0_1               0
//#define WAVE_TRIG_EDGE_1_0               1
//#define WAVE_TRIG_EDGE_EITHER            2
#define WAVE_TRIG_HIGH_LEVEL               1
#define WAVE_TRIG_LOW_LEVEL                2
#define WAVE_TRIG_RISING_EDGE              3
#define WAVE_TRIG_FALLING_EDGE             4
#define WAVE_TRIG_BOTH_EDGE                5

#define TASK_REC_IDLE    0// 空闲状态
#define TASK_RECORDING   1// 录波进行状态
#define TASK_REC_STOP    2// 录波结束
#define TASK_REC_INVALID 3// 无效报告

#define HTM_SYNC_PERIOD_DOT_PER_NS       50        

#define WAVE_LOCK_MAX_NUM                16              // 锁存波形个数上限，必须是2的幂次方


// 海外录波相关
#define WC_ERR_FREQ         0x0001
#define WC_ERR_TRIG         0x0002
#define WC_ERR_DIVIDER      0x0004
#define WC_ERR_DIVMODE      0x0008
#define WC_ERR_TIME          0x0010
#define WC_ERR_NULLPTR      0x8000

enum rec_freqency_type
{
    NULL_REC_FREQ,
    EQ_HTM1_FREQUENCY,
    EQ_HTM0_FREQUENCY,
    DIVIDE_HTM1_FREQUENCY,
    DIVIDE_HTM0_FREQUENCY,
};

#define HTM0_REFERENCE             0
#define HTM1_REFERENCE             1

typedef struct  // 本结构体定义一定要和COMMON_FILE_INFO结构体保持兼容！！！
{
    char    wave_file_name[64];
    Uint32  wave_time_s;	    // 录波文件形成时间的UTC秒值
    Uint16  wave_time_ms;       // 录波文件形成时间的毫秒值
    Uint16  wave_no;            // 录波文件编号
    Uint8   sys_reserved[4];    // 系统保留，不能用于扩充私有信息。应注意与COMMON_FILE_INFO的相应定义保持一致
    Uint8   history_rpt_flag:1; // 是否为历史波形1:历史波形,对应动作报告已变化;0:正常波形
    Uint8   history_wave_flag:1;// 是否为历史波形1:历史波形,对应波形通道已变化;0:正常波形
    Uint8   history_fault_info_flag:1;  // 是否为历史波形1:历史波形,对应故障信息已变化;0:正常波形
	Uint8   history_pretrig_info_flag:1;// 是否为历史波形1:历史波形,对应断面信息已变化;0:正常波形
    Uint8   reserved[3];        // 私有保留，可以根据需要增加定义
} WAVE_INFO;

typedef struct
{
    WAVE_HEADER header;
    WAVE_INFO info[1];
} WAVE_FILE_CTRL;

typedef struct
{
    Uint16 num;
    Uint16 *p_dest_index;
    Uint16 *p_src_index;
//    Uint8  *p_src_offset;
} REC_TRANSMIT_ANALOG_TYPE;

typedef struct
{
    Uint16 bit_num;
    Uint16 src_word_num;
    Uint16 *p_src_index;
    Uint32 *p_src_temp_buffer;
    Uint16 **p_group_dest_index;
    Uint8  **p_group_dest_bitpos;
    Uint16 *p_group_dest_count;
} REC_TRANSMIT_BINARY_TYPE;
typedef struct
{
    Uint16 num;
    Uint16 *p_src_index;
    Uint16 *p_grp_addr;
    Uint8  *p_src_offset;
    Uint8  *p_htm_grp_no;
    Uint16 *p_dest_index;
} REC_TRANSMIT_TYPE_HTM_NRT;

typedef struct
{
    REC_TRANSMIT_ANALOG_TYPE htm0_short;
    REC_TRANSMIT_ANALOG_TYPE htm0_long;
    REC_TRANSMIT_ANALOG_TYPE htm0_float;
    REC_TRANSMIT_ANALOG_TYPE htm0_char;

    REC_TRANSMIT_ANALOG_TYPE htm1_short;
    REC_TRANSMIT_ANALOG_TYPE htm1_long;
    REC_TRANSMIT_ANALOG_TYPE htm1_float;
    REC_TRANSMIT_ANALOG_TYPE htm1_char;

    REC_TRANSMIT_ANALOG_TYPE other_short;
    REC_TRANSMIT_ANALOG_TYPE other_long;
    REC_TRANSMIT_ANALOG_TYPE other_float;
    REC_TRANSMIT_ANALOG_TYPE other_char;

    SIGNAL_VALUE **p_local_value_short;
    SIGNAL_VALUE **p_local_value_long;
    SIGNAL_VALUE **p_local_value_float;
    SIGNAL_VALUE **p_local_value_char;
    
    int16 *p_local_buffer_short;
    int32 *p_local_buffer_long;
    float *p_local_buffer_float;
    int8  *p_local_buffer_char;
} REC_ANALOG_TYPE;

typedef struct
{
    REC_TRANSMIT_BINARY_TYPE htm0_ulong;
    REC_TRANSMIT_BINARY_TYPE htm1_ulong;
    REC_TRANSMIT_BINARY_TYPE other_ulong;

    SIGNAL_VALUE **p_local_value;
    Uint8 *p_local_buffer;
} REC_BINARY_TYPE;


typedef struct 
{
    #include "BaseComponent.h"
        
    Uint32 htm0_frequency;// htm0频率
    Uint32 htm1_frequency;// htm1频率
    
    // 输入
    Uint8 const *p_pretrig_info_finish;// 稳控装置启动前状态量断面可读标识输入
    Uint8 const *p_fault_info_finish;// 故障信息可读标识输入
    Uint8 const *p_comm_test_enable;// 通讯传动标识输入
    Uint8 const *p_clear_rpt_cmd;// 清报文标识输入
    Uint8 const *p_fake_rpt;// 假报告标识输入
    Uint16 *p_extract_wave_bay_no;
    Uint32 *p_rec_coff_time;// 录波调整时间,用于数字采样时模拟量与开关量之间的同步
    Uint32 *p_trig_coff_time;// 录波调整时间,用于数字采样时模拟量与开关量之间的同步
    Uint32 rec_coff_time;// 录波调整时间,用于数字采样时模拟量与开关量之间的点数
    Uint32 trig_coff_time;// 录波调整时间,用于数字采样时模拟量与开关量之间的点数
    Uint32 trig_coff_tick;// tick调整时间
    Uint8 *logic_edit_wave_trigger;// 开入触发录波,可编程触发录波
    Uint8 *p_setting_modified;  // 从master引入的定值修改输入
    
    // 输出
//  Uint8 wave_nof_update;// 事件更新标识输出
    Uint8 wave_cleared;// 清除波形输出通知给EVENT做运行报告
    Uint8 BI_trigger_DFR;// 开入触发录波,可编程触发录波
    Uint16 wave_htm0_overflow_cnt;
    Uint16 wave_htm1_overflow_cnt;
    
    Uint32 wave_use_sdram;          // 录波占用内存大小，单位MB
    Uint32 single_rec_use_flash;    // 最大单个录波数据文件大小（包含DAT和DBG文件），单位KB
    
    int    wr_flash_err_no;         // 写盘失败错误码
    Uint32 wr_flash_err_cnt;        // 写盘失败计数
    Uint8  wr_flash_error;          // 写盘失败告警
    Uint32 wave_dir_error;          // 录波空间满或者写盘失败
    
    // 参数 
    char component_args[NAME_STRING_LEN];
    Uint8 language_type;            // 语言类型
    Uint8 device_type_id;           // 装置类型识别码
    Uint8 comtrade_data_base;       // 录波基准侧：0-二次，1-一次
    float system_frequency;
    int32 nof_dot_max_num;          // 每个NOF最大录波点数
    Uint32 rec_set_total_num;       // 所有录定值的个数 (即除内部参数定值组及引用表定值组外的所有定值组的定值个数和)
    Uint32 hdr_coding_type;         // HDR编码格式：0-GB码，1-UTF8
    Uint32 phase_type;              // 相别信息类型，0-ABCN，1-L1L2L3N
    char   wave_file_name_prefix[64];// 波形列表名称里的第一个字符串，目前固定为“PCS900”，录波器后台识别该名字
    char   logic_device_name[64];   // 逻辑设备名，目前固定为“RCD”，录波器后台识别该名字
    char   station_name[64];        // 厂站名称
    char   pri_device_name[64];     // 一次设备名称，对应国网标准化的“被保护设备”
    char   pri_device_no[64];       // 一次设备编号
    Uint8 enable_lock_wave;         // 锁存功能使能
    Uint8 wave_file_name_format;    // 录波文件名格式
    
    // 用周波数代替具体时间以适应50Hz和60Hz的自动切换
    Uint16 cycles_before_trigger;   // 一次录波启动时前推的录波周波数,默认值2
    Uint16 cycles_after_trigger;    // 一次录波所有变量返回后还要继续录波的周波数,默认值0
    
    // 为保持兼容性,以下两个定值不用
    Uint32 reserved_predot_ms;
    Uint32 reserved_postdot_ms;
    
    Uint16 ip_used[4];//IP是否使用索引值
    Uint16 ip_addr[4];//IP地址索引值
    
    // 内部
    volatile int8   wave_clearing_flag;// 录波正在清除标识
    Uint8 setting_modified_old;  // 定值修改旧值
    Uint8 clear_cmd_old;
    Uint8 need_clear_wave_flag;// bit0:需清除所有报告和波形 ; bit1:当下载配置或者程序时，置历史波形标志，仅删除报告，保留历史波形
    Uint8 extract_wave_flag;
    Uint8 wave_extract_config;// 在配置文件冒号参数决定

    // 录波频率
    REFPARAMETER* rec_frequency_table;// 该值用引用表,是考虑录波器应用(A,B,C,D,E五段,五个各不相同的频率)
    Uint32 *p_rec_frequecny_value;// 根据引用表得到值
    int8   *p_rec_htm_sel;// 根据引用表得到值
    int32  *p_wave_freq_inst_amp_value;// 录波FAN与瞬时值/幅值的对应表 0-瞬时值,1-幅值 (对于保护为0:1:0:1:0:1...,对于录波器为0:0:1:1:1...)
    Uint32 *p_wave_dot_num_per_freq;// 包含每个FAN,若为保护录波(幅值录波长度事先不定),则对应幅值录波部分添0
    int32 *p_rec_each_dot_num;// 当录波频率为htm0频率时,每次任务周期需要至少读的录波点数
    int32 *p_rec_low_freq_cnt_period;// 低频录波时,计数周波点数(也即htm1_freq/low_freq的值)
    Uint32 rec_valid_freq_num;

    // 录波触发
    Uint32 wave_triger_htm_ticks;// 录波触发时的htm_ticks值
    REFPARAMETER* wave_triger_var_table;// 变量表
    SIGNAL_VALUE **p_wave_triger_var_value_org;
    SIGNAL_VALUE **p_wave_triger_var_value;       
    int *p_wave_triger_type_org;// 录波触发条件(0->1 或 1->0,主要用于海外)
    int *p_wave_triger_type;// 录波触发条件(0->1 或 1->0,主要用于海外)
    int wave_triger_valid_num; 
    IN_VALUE *p_wave_triger_var_value_old;

    // 录波过程控制
    int wave_max_orig_num;   // 原始录波的波形个数上限
    int wave_max_lock_num;  // 锁存录波的波形个数上限 
    Uint8 wave_freq_index;// 录波频率索引(范围:0~rec_frequency_table->num)
    Uint8 wave_fan_index;// 用于确定当前录波的FAN计数(范围:不定)
    Uint8 wave_rec_state;// 是否有录波正在进行
    Uint8 wave_nof_finish;// 录波结束标识
    Uint8 wave_rec_enable;// 由于存在波形满后没有整组,此时wave_triger_progress=1,但wave_triger_end=0,因而需要引入本变量
    Uint32 wave_nof_dot_cnt;// 当前录触发点之后的点数
    Uint8 wave_triger_progress;// 是否有录波正在进行
    Uint8 fake_rpt_value;// 假报告门限(本地),门限为1时为假报告(母差保护平时一直为1,一次波形中有一个点为0则为真报告;其他保护将一直为0,时刻为真报告)
    int32 htm_sync_period_time_val_max_diff;
    Uint32 current_fan_start_dot;
    Uint32 current_fan_end_dot;
    Uint32 rec_predot_ms;
    Uint32 rec_postdot_ms;
    Uint32 rec_predot_num;
    Uint32 rec_ensure_dot_num;
    Uint32 rec_predot_htm0_num;
    Uint32 rec_predot_htm1_num;
    Uint32 rec_last_dot_htm1_rec;
    Uint32 rec_timer_for_after_max_cnt;
    Uint32 rec_timer_for_after_max_s;
    Uint32 rec_timer_for_after_max_dot;
    Uint32 rec_dot_last_trigger;
    
    Uint8 wr_ram_wave_page;// 录波任务中SDRAM写当前页指针
    Uint8 rd_ram_wave_page;// 录波写入nand线程中当前读SDRAM的指针(检测到可写则立即更新,实际写NANDFLASH是不用此指针)
    Uint8 rd_ram_wave_page_now;// 录波写入nand线程中当前读SDRAM的指针(实际写NANDFLASH时使用的指针)

    Uint32 htm0_read_ptr;// 向SDRAM写录波数据的过程中的HTM0读指针
    Uint32 htm1_read_ptr;// 向SDRAM写录波数据的过程中的HTM1读指针
    Uint32 htm1_read_ptr_old;;// 向SDRAM写录波数据的过程中的HTM1上一次读指针
    Uint32 local_read_ptr;// 向SDRAM写录波数据的过程中的Local_buffer读指针,CAN0/CAN1/FIFO/LOCAL
                          // (续)当然,如果故障连续,而线程迟迟得不到执行,则也无法避免写错定值页
    // SRAM文件
    Uint16 *p_nof_value;// 指向SRAM中wavNOF.val 指针
    Uint16 *p_fan_value;// 指向SRAM中wavFAN.val 指针,记录当前录波的fan块数
    Uint16 *p_struct_value;// 指向SRAM中wavStruct.val 指针,记录wave结构变化次数，当结构体改变，则宏参数WAVE_STRUCT_CHG_COUNT人为增1
    Uint16 *p_extra_fan_value;
    Uint32 wave_orig_file_length;
    Uint32 wave_lock_file_length;
    WAVE_FILE *sram_wave_orig_file;// 指向SRAM中wavNof.rpt 指针,用于记录nandflash中原始录波波形的控制信息,在初始化时将 WAVE_INFO_HEADER 部分赋值
    WAVE_FILE *sram_wave_lock_file;// 指向SRAM中wavLock.rpt 指针,用于记录nandflash中锁存录波波形的控制信息,在初始化时将 WAVE_INFO_HEADER 部分赋值
    WAVE_FILE_CTRL *sram_wave_orig_file_ctrl;
    WAVE_FILE_CTRL *sram_wave_lock_file_ctrl;
    EXTRACT_WAVE_FILE *sram_extra_wave_file;
    EVENT_FILE *sram_trip_file;// 指向SRAM中evtTrip.rpt 指针
    EVENT_FILE *sram_selfsuperv_file;// 指向SRAM中evtSelf.rpt 指针
    EVENT_FILE *sram_binchg_file;// 指向SRAM中evtBin.rpt 指针
    EVENT_FILE *sram_pulse_file;// 指向SRAM中evtPul.rpt 指针
    
    // SDRAM录波存储区
    WAVE_DATA wave_data[SDRAM_WAVE_BLOCK_MAX];
    Uint8 *wave_analog_comm_type;
    Uint8 *wave_analog_comm_type_debug;    
    double *wave_analog_coefficient_local;
    double *wave_analog_coefficient_local_debug;
    double *comtrade_coefficient_a;
    double *comtrade_coefficient_b;
    double *comtrade_coefficient_a_debug;
    double *comtrade_coefficient_b_debug;
    
    // 用户级录波瞬时值
    REFPARAMETER* wave_inst_user_refer_table;
    DESCRIPTION **p_wave_inst_desc;
    SIGNAL_VALUE **p_wave_inst_value_org;
    SIGNAL_VALUE **p_wave_inst_value;
    STRING_ONE_STR *p_wave_phase_identity_str_org;
    STRING_ONE_STR *p_wave_phase_identity_str;
    STRING_ONE_STR *p_wave_group_identity_str_org;
    STRING_ONE_STR *p_wave_group_identity_str;
    Uint16 *p_wave_analog_index_valid;

    // 调试级录波瞬时值
    REFPARAMETER* wave_inst_debug_refer_table;
    DESCRIPTION **p_wave_inst_desc_debug;
    SIGNAL_VALUE **p_wave_inst_value_org_debug;
    SIGNAL_VALUE **p_wave_inst_value_debug;
    STRING_ONE_STR *p_wave_phase_identity_str_org_debug;
    STRING_ONE_STR *p_wave_phase_identity_str_debug;
    STRING_ONE_STR *p_wave_group_identity_str_org_debug;
    STRING_ONE_STR *p_wave_group_identity_str_debug;
    Uint16 *p_wave_analog_index_valid_debug;

    // 用户级录波幅值
    REFPARAMETER* wave_amp_user_refer_table;
    SIGNAL_VALUE **p_wave_amp_value_org;
    SIGNAL_VALUE **p_wave_amp_value;

    // 调试级录波幅值
    REFPARAMETER* wave_amp_debug_refer_table;
    SIGNAL_VALUE **p_wave_amp_value_org_debug;
    SIGNAL_VALUE **p_wave_amp_value_debug;

    // 用户级录波开关量值
    REFPARAMETER* wave_bin_user_refer_table;
    DESCRIPTION **p_wave_bin_desc;
    SIGNAL_VALUE **p_wave_bin_value_org;
    SIGNAL_VALUE **p_wave_bin_value;
    Uint16 *p_wave_digital_index_valid;
    Uint16 *p_wave_self_stat_index;         // 存放开关量初始化位置，放置在HDR形成过程中再嵌套检索，只有WAVE和LITEWAVE有
    Uint16 *p_wave_bin_stat_index;          // 存放开关量初始化位置，放置在HDR形成过程中再嵌套检索，只有WAVE和LITEWAVE有
    Uint16 wave_self_stat_valid_num;
    Uint16 wave_bin_stat_valid_num;

    // 调试级录波开关量值
    REFPARAMETER* wave_bin_debug_refer_table;
    DESCRIPTION **p_wave_bin_desc_debug;
    SIGNAL_VALUE **p_wave_bin_value_org_debug;
    SIGNAL_VALUE **p_wave_bin_value_debug;

    REC_ANALOG_TYPE rec_type_instant;
    REC_ANALOG_TYPE rec_type_amplitude;
    REC_BINARY_TYPE rec_type_binary;

    REC_ANALOG_TYPE rec_type_instant_debug;
    REC_ANALOG_TYPE rec_type_amplitude_debug;
    REC_BINARY_TYPE rec_type_binary_debug;

    Uint8  *p_rec_dest_binary_temp_buffer;
    Uint8  *p_rec_dest_binary_temp_buffer_debug;

    int  rec_valid_analog_num;
    int  rec_valid_analog_inst_num;
    int  rec_valid_analog_amp_num;
    int  rec_valid_binary_bit_num;

    int  rec_valid_analog_num_debug;
    int  rec_valid_analog_inst_num_debug;
    int  rec_valid_analog_amp_num_debug;
    int  rec_valid_binary_bit_num_debug;

    int  rec_comtrade_total_byte_per_dot;
    int  rec_comtrade_analog_halfword_num_per_dot;
    int  rec_comtrade_binary_halfword_num_per_dot;
    int  rec_comtrade_analog_byte_num_per_dot;
    int  rec_comtrade_binary_byte_num_per_dot;

    int  rec_comtrade_total_byte_per_dot_debug;
    int  rec_comtrade_analog_halfword_num_per_dot_debug;
    int  rec_comtrade_binary_halfword_num_per_dot_debug;
    int  rec_comtrade_analog_byte_num_per_dot_debug;
    int  rec_comtrade_binary_byte_num_per_dot_debug;

    double *comtrade_primary;
    double *comtrade_secondary;
    double *comtrade_primary_debug;
    double *comtrade_secondary_debug;

    // 录波基准侧
    REFPARAMETER* wave_inst_user_primary_refer_table;
    REFPARAMETER* wave_inst_user_secondary_refer_table;
    REFPARAMETER* wave_inst_debug_primary_refer_table;
    REFPARAMETER* wave_inst_debug_secondary_refer_table;

    // 故障信息
    REFPARAMETER* fault_info_refer_table;
    DESCRIPTION **fault_info_description;
    DESCRIPTION **fault_info_description_org;
    SIGNAL_VALUE **p_fault_info_value_org;
    SIGNAL_VALUE **p_fault_info_value;
    Uint8  *fault_info_option_flag_org;   // 为16进制,bit0:1表示故障信息为0时不显示和打印,0表示任意值均显示; bit1:1表示在动作报文前打印该故障信息,0表示在动作报文后打印; 
    Uint8  *fault_info_option_flag;       // bit2:1表示16进制数据按位展开,最多支持32位,0表示正常打印; 
    Uint16 *fault_info_org_index;
    int  rec_valid_fault_info_num;
//  int8 fault_info_index_enable;

    // 启动前状态量
    REFPARAMETER* pretrig_info_refer_table;
    DESCRIPTION **pretrig_info_description;
    DESCRIPTION **pretrig_info_description_org;
    SIGNAL_VALUE **p_pretrig_info_value_org;
    SIGNAL_VALUE **p_pretrig_info_value;
    Uint16 *pretrig_info_org_index;
    int  rec_valid_pretrig_info_num;

    // 录波抽取
    Uint16 extract_wave_analog_num;
    Uint16 extract_wave_digital_num;
    Uint16 *p_extract_wave_analog_offset;
    Uint16 *p_extract_wave_digital_offset;
    Uint16 *p_extract_new_analog_offset;// 经过抽取CFG文件形成后再次定位各量在原始波形的偏移
    Uint16 *p_extract_new_digital_offset;
    int before_extract_dat_dot_num;
    int before_extract_analog_num;
    int before_extract_digital_num;
    
    // 录波定值
    double  **p_set_buf;
    DESCRIPTION **p_set_desc;

    // 动作报文（写入HDR文件时使用）
    REFPARAMETER* trip_refer_table;
    DESCRIPTION **trip_description;
    Uint8 *p_trip_item_attribute;
    Uint8 *p_trip_ctrl_value;

    // CAN,FIFO,LOCAL类型变量需要本地BUF
    Uint32 local_buf_wr_index;// 本地buf的读指针,用于CAN0/CAN1/FIFO/LOCAL时记录数据

    // 线程相关信息
    int32 rec_dat_data_size;

    Uint32 fan_start_time_s;// 录波中每个FAN的开始时间s
    Uint16 fan_start_time_ms;// 录波中每个FAN的开始时间ms

    float rec_hdisk_total_space;// 录波磁盘总空间(MB)
    float rec_hdisk_remainder_space;// 录波磁盘剩余空间(MB)
    float redundant_space_lowlimit;// 磁盘最小剩余空间

    int8   sdram_file_exclude_rec_wr_nand_flag;
    int8   *p_sdram_file_exclude_rec;
    char   **p_sdram_file_exclude_rec_name;
    int8   **p_sdram_file_exclude_rec_addr;
    Uint32 *p_sdram_file_exclude_rec_length;
    Uint32 sdram_file_exclude_rec_num;
    Uint32 **p_sdram_file_exclude_rec_sq;
    Uint32 *sdram_file_exclude_rec_sq_old;

    Uint8   sdram_wave_block_num;
    Uint8   sdram_wave_block_mask;

    // 信号量
    sem_t write_nandflash_sem;

    MEM_SYS_TO_APP_STR sys_to_app;

    // 元件公用缓存
    char component_buf[WAVE_WRFLASH_BUF_SIZE];
    char buf_8192[8192];

    int8 byte_endian_flag;// 0:小端; 1:大端
    
    // 海外录波相关
    Uint8 rec_frequency_type;
    Uint8 rec_dots_changed;
    Uint8 rec_frequency_changed;
    Uint8 rec_frequency_reference;
    
    
    Uint16 rec_frequency_div;
    Uint32 rec_frequency_divider;
    Uint32 error_flag;    
    int rec_frequency;
    int rec_each_dot_num;                     // 当录波频率为htm0频率时,每次任务周期需要至少读的录波点数
    struct HtmBuf *p_base_htm_buf;
    Uint32 *p_base_htm_read_ptr;
    Uint8 para_freq_error;
    Uint8 para_dot_error;
    Uint8 parse_cfg_error;
    Uint32 rec_time_limit;
     
    Uint32 rec_frequency_divider_old;
    Uint8 rec_frequency_reference_old;
    Uint32 rec_predot_ms_old;
    Uint32 rec_postdot_ms_old;
    Uint32 rec_time_limit_old;
    
    Uint32 prefault_rec_dot;
    Uint32 postfault_rec_dot;
    Uint32 rec_postdot_htm0_num;
    Uint32 rec_postdot_htm1_num;
    Uint32 old_nof_dot_max_num;
    
    Uint32 trig_start_htm_tics;    
} WAVE;

//================================================================================
// WAVE外部接口变量
//================================================================================
extern Uint16 trip_item_change_cnt;// 动作报告条目计数,波形启动时该值清0
extern Uint32 pickup_time_ms;// 总起动HTM时标
extern Uint8 sram_clear_flag;

extern LANGUAGE_NODE *equip_desc_str;
extern LANGUAGE_NODE *serial_no_str;
extern LANGUAGE_NODE *description_str;
extern LANGUAGE_NODE *actual_value_str;

extern LANGUAGE_NODE *station_name;
extern LANGUAGE_NODE *pri_device_name;
extern LANGUAGE_NODE *pri_device_no;

extern LANGUAGE_NODE *equip_name;
extern LANGUAGE_NODE *equip_type;
extern LANGUAGE_NODE *instance_name;
extern LANGUAGE_NODE *prog_time;
extern LANGUAGE_NODE *prog_chksum;

extern LANGUAGE_NODE *print_time_str;
extern LANGUAGE_NODE *program_version_str;
extern LANGUAGE_NODE *subq_no_str;
extern LANGUAGE_NODE *develop_no_str;

//================================================================================
// WAVE外部接口函数
//================================================================================
extern WAVE *newLiteWave(Component *Parent,const char *Name);
extern WAVE *newWave(Component *Parent,const char *Name);
extern int initWave(WAVE * dp);
extern int initLiteWave(WAVE * dp);
extern int initWaveStage2(WAVE * dp);
extern int initLiteWaveStage2(WAVE * dp);
extern int clearWaveCmd(WAVE *dp);

extern int copyDataInitial(WAVE *dp);
extern int copyLiteDataInitial(WAVE *dp);
extern int copyData(WAVE *dp);
extern int copyLiteData(WAVE *dp);

extern void runWaveThread(WAVE *dp);
extern void runLiteWaveThread(WAVE *dp);
extern int waveExtractRec(WAVE *dp, WAVE_DATA *p_sdram_wave_ctrl, char const *file_name);
extern int copyFile(char const *src_file_name, char const *dst_file_name);
extern int checkWaveDirSpace(WAVE *dp);
#endif /* _Wave_H */

