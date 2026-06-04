
#ifndef _Wave_Child_H
#define _Wave_Child_H

#include <semaphore.h>

#include "WaveExtern.h"
#include "EventExtern.h"
#include "HMISub.h"
#include "Wave.h"

/*******************************************************************/
#define SDRAM_WAVECHILD_BLOCK_MAX           2
#define SDRAM_WAVECHILD_BLOCK_MASK          1

#define WAVE_CHILD_REDUNDANT_SIZE           (4*1024)      // 子录波FLASH至少剩余空间大小,单位K

// 子录波复合文件结构定义
#define WC_SUB_FILE_VALID_NUM      2      // 实际子文件个数，变化时增加
// 子录波复合文件中的子文件索引号
#define WC_SUB_FILE_INDEX_APP      0      // 录波相关的WAVE_CONTENT
#define WC_SUB_FILE_INDEX_TRG      1      // 录波时的触发信息，存储TRIGER_DATA结构体

// 子录波触发信息记录结构体
#define WAVE_TRIGER_ITEM_MAX                16
typedef struct
{
    Uint32 trig_time_s;             // 触发时间s
    Uint16 trig_time_ms;            // 触发时间ms
    Uint16 item_index;              // 触发量的索引
    Uint32 current_htm_tics;        // 用于计算触发相对时间
} TRIGER_CONTENT;
typedef struct
{
    Uint16 num;      // 触发量的个数统计，最大不超过WAVE_TRIGER_ITEM_MAX
    TRIGER_CONTENT triger_content[WAVE_TRIGER_ITEM_MAX];
} TRIGER_DATA;


typedef struct 
{
    #include "BaseComponent.h"
        
    Uint32 htm0_frequency;// htm0频率
    Uint32 htm1_frequency;// htm1频率
    
    // 输入
    Uint8 const *p_fault_info_finish;// 故障信息可读标识输入
    Uint8 const *p_comm_test_enable;// 通讯传动标识输入
    Uint8 const *p_clear_rpt_cmd;// 清报文标识输入
    
    // 输出
    Uint8 wave_cleared;// 清除波形输出通知给EVENT做运行报告
    Uint16 wave_htm0_overflow_cnt;
    Uint16 wave_htm1_overflow_cnt;
    
    Uint32 wave_use_sdram;          // 录波占用内存大小，单位MB
    Uint32 single_rec_use_flash;    // 最大单个录波数据文件大小（包含DAT和DBG文件），单位KB
    
    int    wr_flash_err_no;         // 写盘失败错误码
    Uint32 wr_flash_err_cnt;        // 写盘失败计数
    Uint8  wr_flash_error;          // 写盘失败告警
    
    // 参数 
    int32 nof_dot_max_num;          // 每个NOF最大录波点数
    Uint32 rec_set_total_num;       // 所有录定值的个数 (即除内部参数定值组及引用表定值组外的所有定值组的定值个数和)
    char   logic_device_name[64];   // 逻辑设备名，目前固定为“RCD”，录波器后台识别该名字
    
    // 用周波数代替具体时间以适应50Hz和60Hz的自动切换
    Uint16 cycles_before_trigger;   // 一次录波启动时前推的录波周波数,默认值2
    Uint16 cycles_after_trigger;    // 一次录波所有变量返回后还要继续录波的周波数,默认值0
    
    Uint16 ip_used[4];//IP是否使用索引值
    Uint16 ip_addr[4];//IP地址索引值
    
    // 内部
    volatile int8   wave_clearing_flag;// 录波正在清除标识
    Uint8 clear_cmd_old;
    Uint8 need_clear_wave_flag;// bit0:需清除所有报告和波形
    char component_args[NAME_STRING_LEN];
    char component_idstr[16];           // 元件的标识字符串
    char triger_no_filename[32];
    char wave_nof_filename[32];
    char wave_ctrl_filename[32];
    char wave_content_filename[32];
    int  enable_wave_child;
    char wave_child_comp_index;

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
    DESCRIPTION **p_wave_triger_var_desc_org;       // 描述
    Uint16 *p_wave_triger_var_idx;
//    DESCRIPTION **p_wave_triger_var_desc;       // 描述
    SIGNAL_VALUE **p_wave_triger_var_value_org;
    SIGNAL_VALUE **p_wave_triger_var_value;
    int *p_wave_triger_type_org;// 录波触发条件(0->1 或 1->0,主要用于海外)
    int *p_wave_triger_type;// 录波触发条件(0->1 或 1->0,主要用于海外)
    int wave_triger_valid_num; 
    IN_VALUE *p_wave_triger_var_value_old;
    TRIGER_DATA triger_data[SDRAM_WAVECHILD_BLOCK_MAX];      // 录波触发信息，仅记录0->1
    
    // 录波过程控制
    int wave_max_num;   // 录波的波形个数上限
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
    Uint16 *p_nof_value;// 指向SRAM中xxxNOF.val 指针
    Uint16 *p_triger_no_value;// 指向SRAM中xxxTrgNo.val 指针
    Uint16 *p_struct_value;// 指向SRAM中wavStruct.val 指针,记录wave结构变化次数，当结构体改变，则宏参数WAVE_STRUCT_CHG_COUNT人为增1
    
    Uint32 wave_file_length;
    WAVE_FILE *sram_wave_file;// 指向SRAM中wavNof.rpt 指针,用于记录nandflash中原始录波波形的控制信息,在初始化时将 WAVE_INFO_HEADER 部分赋值
    WAVE_FILE_CTRL *sram_wave_file_ctrl;
//    EXTRACT_WAVE_FILE *sram_extra_wave_file;
//    EVENT_FILE *sram_trip_file;// 指向SRAM中evtTrip.rpt 指针
//    EVENT_FILE *sram_selfsuperv_file;// 指向SRAM中evtSelf.rpt 指针
//    EVENT_FILE *sram_binchg_file;// 指向SRAM中evtBin.rpt 指针
//    EVENT_FILE *sram_pulse_file;// 指向SRAM中evtPul.rpt 指针
    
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
    SIGNAL_VALUE **p_fault_info_value_org;
    SIGNAL_VALUE **p_fault_info_value;
    Uint8  *fault_info_option_flag_org;   // 为16进制,bit0:1表示故障信息为0时不显示和打印,0表示任意值均显示; bit1:1表示在动作报文前打印该故障信息,0表示在动作报文后打印; 
    Uint8  *fault_info_option_flag;       // bit2:1表示16进制数据按位展开,最多支持32位,0表示正常打印; 
    Uint16 *fault_info_org_index;
    int  rec_valid_fault_info_num;
//  int8 fault_info_index_enable;
    
    // 录波定值
    double  **p_set_buf;
    DESCRIPTION **p_set_desc;

//    // 动作报文（写入HDR文件时使用）
//    REFPARAMETER* trip_refer_table;
//    DESCRIPTION **trip_description;
//    Uint8 *p_trip_item_attribute;
//    Uint8 *p_trip_ctrl_value;

    // CAN,FIFO,LOCAL类型变量需要本地BUF
    Uint32 local_buf_wr_index;// 本地buf的读指针,用于CAN0/CAN1/FIFO/LOCAL时记录数据

    // 线程相关信息
    int32 rec_dat_data_size;

    Uint32 fan_start_time_s;// 录波中每个FAN的开始时间s
    Uint16 fan_start_time_ms;// 录波中每个FAN的开始时间ms

//    float rec_hdisk_total_space;// 录波磁盘总空间(MB)
//    float rec_hdisk_remainder_space;// 录波磁盘剩余空间(MB)
    float redundant_space_lowlimit;// 磁盘最小剩余空间

    Uint8   sdram_wave_block_num;
    Uint8   sdram_wave_block_mask;

    // 信号量
    sem_t write_nandflash_sem;

    MEM_SYS_TO_APP_STR sys_to_app;

    // 元件公用缓存
    char component_buf[WAVE_WRFLASH_BUF_SIZE];
    char buf_8192[8192];

    int8 byte_endian_flag;// 0:小端; 1:大端
} WAVE_CHILD;

//================================================================================
// WAVE外部接口变量
//================================================================================
//extern Uint16 trip_item_change_cnt;// 动作报告条目计数,波形启动时该值清0
//extern Uint32 pickup_time_ms;// 总起动HTM时标
extern Uint8 sram_clear_flag;

//================================================================================
// WAVE外部接口函数
//================================================================================
extern WAVE_CHILD *newWaveChild(Component *Parent,const char *Name);
extern int initWaveChild(WAVE_CHILD *dp);
extern int clearWaveChildCmd(WAVE_CHILD *dp);

extern int copyChildDataInitial(WAVE_CHILD *dp);
extern int copyChildData(WAVE_CHILD *dp);

extern void runWaveChildThread(WAVE_CHILD *dp);

#endif /* _Wave_Child_H */

