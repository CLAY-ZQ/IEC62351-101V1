
#ifndef _Iec103_H
#define _Iec103_H

#include <semaphore.h>
#include <sys/types.h>
#include <sys/socket.h>

#define COMM_PORT_NUM              4                        // 通讯口个数

#define COMM_CONNECT_MAX          (COMM_PORT_NUM-1+MAXCONSOLE)

#define RCV_SEND_BUFSIZE           255

#define GS_DATA_SIZE_MAX           0x10000 // 可能会更大
#define GS_DATA_GROUP_MAX          256     // 固定256
#define GIN_NUM_MAX                0x10000 // 固定256*256

#define VIRTUAL_LINK_GROUP_MAX    8
#define EXTENDED_OUTPUT_NUM       10       // 2015-11-25 从8个改为10个

#include "HMISub.h"
#include "app103.h"
#include "uart.h"
#include "sock.h"
#include "Hmicommon.h"
#include "EventExtern.h"
#include "WaveExtern.h"
#include "PrintExtern.h"

#define IEC103_DEBUG_VERSION       "01.00"                  // 调试接口功能版本号

#define NUM_SMPL_EACH_CYCLE        24                       // 每次传24点,用于103规约波形上送 (103规定ASDU30单次点数不能超过25)

extern Uint16 *sram_103_trip_addr;
extern Uint16 *sram_103_selfsuperv_addr;
extern Uint16 *sram_103_binchg_addr;
extern Uint16 *sram_103_ewd_addr;
extern Uint16 *sram_103_nof_addr;
extern Uint16 *sram_103_run_addr;

#define APP103_FIFO       "/dev/app103_fifo"

#define APP103_FIFO_START_FLAG         0xEB
#define APP103_FIFO_END_FLAG           0x90

#define APP103_FIFO_DATA_LENGTH        2048
#define APP103_FIFO_LENGTH             (APP103_FIFO_DATA_LENGTH+5)

union _APP103_RX_FIFO
{
    Uint8 buf[APP103_FIFO_LENGTH];
    struct
    {
        Uint8 start_flag;
        Uint8 data_length_low;
        Uint8 data_length_high;
        Uint8 port;              // 指明是给哪个后台端口的
        Uint8 app_buf[APP103_FIFO_DATA_LENGTH];
        Uint8 reserved_end_flag;       // 预留给app_buf满载时的end_flag
    }data;
} __attribute__((packed));

typedef union _APP103_RX_FIFO APP103_RX_FIFO;


typedef struct
{
    LANGUAGE_NODE **p_language_node;
    char *identity_str;
} IEC103_TRANSLATE_STR;

typedef struct {
    #include "BaseComponent.h"

    // 输入变量
    Uint8 *p_signal_desc_modified;
    Uint8 *p_setting_modified;
    Uint8 *p_setting_group_changed;
    Uint8 *p_opt_moniblk_input;                         // 24V投检修态开入
    Uint8 *p_comm_test_enable;
    Uint16 *p_lcd_telemeter_index;
    float *p_lcd_telemeter_value;
    Uint8 *p_extern_set_time_enable;
    Uint8 *p_event_rpt_cleared;
    Uint8 *p_event_wave_syn;

    Uint8 *p_print_ing;                                 // 打印元件正在打印
    Uint8 *p_printer_offline;                           // 打印机离线
    
//  Uint8 *p_trip_rpt_update;
//  Uint8 *p_selfsuperv_rpt_update;
//  Uint8 *p_binchg_rpt_update;
//  Uint8 *p_wave_nof_update;
    Uint8 *p_remote_control_input;
    int8  time_zone_hour;
    int8  time_zone_minute;
    
    // 输出变量
    Uint8 clear_rpt_cmd;
    Uint8 extern_cmd[EXTENDED_OUTPUT_NUM];	  // 2015-11-25 从8个改为10个
    Uint16 set_time_count;                    // 每对时一次，则该值+1
    Uint16 print_tcp_info_cnt;                // TCP链接信息打印输出的计数新值，当与旧值不一致时打印信息
    Uint8 alm_cfgfile_iec103;                 // 装置里存在COMM_INFO_CFG.XML文件，但是内容无效（四遥、模拟量、软压板等的个数不等）或者点号无效，则输出告警报文
    Uint32 timer_beat;						  // 进程监视,心跳计数器
    Uint32 link_process_cnt;			      // linkProcess()函数计数器1
    Uint32 link_select_cnt;	    		      // linkProcess()函数计数器2
    Uint32 link_read_cnt;	     	          // linkProcess()函数计数器3
    Uint32 app_process_cnt;				      // appProcess()函数计数器
    
    // 参数
    char component_args[NAME_STRING_LEN];

    Uint8 comm_test_enable_old;
    Uint8 remote_modify_set;// 远方修改定值
    Uint8 remote_control_vlink;// 远方控制压板
    Uint8 remote_control_setno;// 远方切区
    Uint8 comm_moniblk;
    Uint8 rpt_form_in_item;                  // 报文是否按条目上送(0-保护,1-直流)
    Uint8 language_type;
    Uint8 device_type_id;				     // 装置类型识别码

    Uint16 remote_control_vlink_gin;         // 远方控制软压板定值的gin号
    Uint16 remote_control_setno_gin;         // 远方控制切区定值的gin号
    Uint16 remote_modify_set_gin;            // 远方允许修改定值的定值的gin号
    Uint16 setting_setno_gin;                // 装置参数中配置的定值区号的gin号

    Uint8 main_function_type;                // 主功能类型
    Uint8 mon_block_inf;                     // 监视方向闭锁INF
    Uint8 acc_start;                         // ACC通道号起始值
    Uint8 reserved_guangzhou_protocol;

    int wave_nof_dot_max_num;                // 扰动数据每个NOF最大录波点数(与WAVE元件相同)

    float telemeter_threshold;               // 遥测上送阈值
    Uint16 telemeter_period;                 // 遥测上送周期
    Uint8 telemeter_format;                  // 遥测上送格式 0-类型12被测值  1-类型7浮点数
    Uint8 is_hongkong_recorder;
    Uint8 is_985_recorder;
    Uint32 group_header_fix_chinese;		 // 扩展使用，0-language选择的语言，1-中文，2-英文
    Uint8 en_uart_telemeter;		         // 扩展使用，使能串口使用ASDU50上送遥测
    Uint8 is_thailand_103;                   // 泰国103版本，切区与复归报文有所不同
    
    char   station_name[64];// 厂站名称
    char   pri_device_name[64];// 一次设备名称，对应国网标准化的“被保护设备”
    char   pri_device_no[64];// 一次设备编号
    
    // 内部变量
    int print_fifo_fd;
    int app103_fifo_fd;
    APP103_RX_FIFO app_rx_fifo;

    Uint16 *p_config_version;
    Uint16 *p_setting_version;

    Uint16 print_tcp_info_cnt_old;              // TCP链接信息打印输出的计数旧值
    
    Uint8 with_dynarec;
    Uint8 init_start;
    Uint8 init_step;
    Uint8 init_event_wave_syn;
    Uint8 setting_modified_old;
    Uint8 setting_group_changed_old;
    Uint8 language_type_old;
    Uint8 telemeter_format_old;
    Uint8 event_rpt_cleared_old;
    Uint8 ethernet_sock_no_fix;                  // 网口端口号固定
    Uint16 tcp_sock_no;
    Uint16 udp_send_sock_no;
    Uint16 udp_recv_sock_no;
    int32 time_zone_total_second;
    Uint8 rec_analog_over_max_flag;          // 用户级+调试级录波模拟量大于254，调试口仅录用户级波形
    int  gin_from_file;                      // 是否根据COMM_INFO_CFG.XML文件来生成GIN点表

    // 定时器函数相关
    Uint16 telmeter_timeout;                 // 遥测上送的时间周期
    Uint16 ftp_file_send_timeout;            // 给录波器子站定时上送文件列表
//    Uint16 check_set_cnt;                  // 处理定值完成后资源释放时间
    
    // 信号复归
    Uint8  signal_reset_out;                 // 后台下发的信号复归命令
    
    // 监视方向闭锁
    Uint8 mon_block_state;
    Uint8 mon_block_state_new;
    
    // 整定定值
    DESCRIPTION** setting_description;
    Uint8 *p_setting_ctrl_value;
    Uint32 *p_setting_content_num;
    Uint32 all_setting_content_num;
    double **p_set_buf;
    Uint16 multiset_group_max_value;          // 对于存在多定值区时的最大区值 init阶段获取
    Uint16 *p_setting_gin_value;
    Uint8 *p_setting_group_value;             // 目前仅包含软压板组，去除了定值组
    Uint16 run_setting_group_gin;

    // 模拟量
    REFPARAMETER* analog_title_refer_table;          // 中英文以':' 分隔,不同组标题以';'相隔
    int *p_analog_each_group_num_value;
//    int *p_analog_each_group_type_value;          // 0-模拟量组 1-开关量组 （MODBU使用）
    DESCRIPTION** analog_description;
    Uint8 *p_analog_ctrl_value;
    Uint16 *p_analog_gin_value;
    REFPARAMETER* analog_refer_table;
    Uint32 all_analog_content_num;
    SIGNAL_VALUE** p_analog_value;
    Uint8 *p_analog_group_value;

    // 出口传动
    REFPARAMETER* export_title_refer_table;          // 中英文以':' 分隔,不同组标题以';'相隔
    int *p_export_each_group_num_value;
    DESCRIPTION** export_description;
    Uint8 *p_export_ctrl_value;
    REFPARAMETER* export_refer_table;
    Uint32 all_export_content_num;
    SIGNAL_VALUE** p_export_value;
    Uint16 export_index;
    Uint16 export_flag;
    Uint16 export_control_value;
    Uint16 export_to_dsp_value;
    Uint32 export_overtime_cnt;

    // 遥测
    DESCRIPTION** telemeter_description;
    REFPARAMETER* telemeter_refer_table;
    SIGNAL_VALUE** p_telemeter_value;
    IN_VALUE* p_telemeter_value_old;
    Uint8 *p_telemeter_ctrl_value;
    Uint16 *p_telemeter_gin_value;
    float *p_test_telemeter_value;
    Uint8 *p_test_telemeter_valid;    // 遥测置数有效
    float *p_telemeter_threshold;
    Uint32 *p_telemeter_db;
    Uint32 *p_telemeter_zerodb;
	Uint16 telemeter_valid_num;
    Uint8 *p_telemeter_fun_value;
    Uint8 *p_telemeter_inf_value;

    // 遥控
    DESCRIPTION** telectrl_description;
    REFPARAMETER* telectrl_refer_table;
    Uint16 telectrl_ctrl_num;
    Uint16 *p_telectrl_gin_value;
    Uint8 *p_telectrl_ctrl_value;
    Uint8 telectrl_wave_trigger;
    Uint16 telectrl_wave_trigger_index;
    Uint16 telectrl_asdu64_wave_trigger_index;
    Uint8 *p_telectrl_fun_value;
    Uint8 *p_telectrl_inf_value;
    
    // 遥调
    DESCRIPTION** teleregulate_description;
    REFPARAMETER* teleregulate_refer_table;
    Uint16 teleregulate_ctrl_num;
    Uint16 *p_teleregulate_gin_value;
    Uint8 *p_teleregulate_ctrl_value;
    
    // 遥脉
    DESCRIPTION** telepulse_description;
    REFPARAMETER* telepulse_refer_table;
    Uint16 telepulse_valid_num;
    Uint16 *p_telepulse_valid_index;
    Uint16 *p_telepulse_gin_value;
    Uint8 *p_telepulse_ctrl_value;
    SIGNAL_VALUE** p_telepulse_value;
    Uint8 *p_telepulse_fun_value;
    Uint8 *p_telepulse_inf_value;

    // 软压板遥控
    DESCRIPTION** telectrl_virtual_link_description;
    REFPARAMETER*  telectrl_virtual_link_refer_table;
    Uint8 *p_telectrl_virtual_link_ctrl_value;
    Uint8 *p_telectrl_virtual_link_fun_value;
    Uint8 *p_telectrl_virtual_link_inf_value;

    // 接地试跳遥控
    DESCRIPTION** test_op_zpg_description;
    REFPARAMETER* test_op_zpg_refer_table;
    Uint16 test_op_zpg_ctrl_num;
    Uint16 *p_test_op_zpg_gin_value;
    Uint8 *p_test_op_zpg_ctrl_value;
    Uint8 *p_test_op_zpg_fun_value;
    Uint8 *p_test_op_zpg_inf_value;

    // 接地选线数据
    DESCRIPTION** test_zpg_description;
    REFPARAMETER* test_zpg_refer_table;
    Uint16 test_zpg_ctrl_num;
    Uint16 *p_test_zpg_gin_value;
    Uint8 *p_test_zpg_ctrl_value;
    SIGNAL_VALUE** p_test_zpg_value;
    float *p_test_zpg_factor;

    // 档位
    DESCRIPTION** telestep_description;
    REFPARAMETER* telestep_refer_table;
    SIGNAL_VALUE** p_telestep_value;
    IN_VALUE* p_telestep_value_old;
    Uint16 telestep_valid_num;
    Uint16 *p_telestep_valid_index;
    Uint16 *p_telestep_gin_value;
    Uint8 *p_telestep_ctrl_value;
    Uint8 *p_telestep_fun_value;
    Uint8 *p_telestep_inf_value;

    // 动作元件
    DESCRIPTION** trip_description;
    REFPARAMETER* trip_refer_table;
    Uint16 trip_ctrl_num;
    Uint8 *p_trip_ctrl_value;
    Uint8 *p_trip_fun_value;
    Uint8 *p_trip_inf_value;
    Uint8 *p_trip_item_attribute;
    Uint16 *p_trip_gin_value;
    Uint16 *p_protect_trip_gin_value;
    SIGNAL_VALUE** p_trip_value;
    Uint8 history_wave_report;      // 历史报告
    Uint16 history_report_gin;      // 跳闸引用表里“历史报告”的gin号
    
    // 装置自检
    DESCRIPTION** selfsuperv_description;
    REFPARAMETER* selfsuperv_refer_table;
    Uint16 selfsuperv_ctrl_num;
    Uint8 *p_selfsuperv_ctrl_value;
    Uint8 *p_selfsuperv_fun_value;
    Uint8 *p_selfsuperv_inf_value;
    Uint8 *p_selfsuperv_type_value;
    Uint16 *p_selfsuperv_gin_value;
    SIGNAL_VALUE** p_selfsuperv_value;

    // 变位信息
    DESCRIPTION** binchg_description;
    REFPARAMETER* binchg_refer_table;
    Uint16 binchg_ctrl_num;                  // 有效变位个数，包含有效硬压板个数
    Uint8 *p_binchg_ctrl_value;
    Uint8 *p_binchg_fun_value;
    Uint8 *p_binchg_inf_value;
    Uint16 *p_binchg_gin_value;
    Uint16 *p_pickup_binchg_gin_value;
    SIGNAL_VALUE** p_binchg_value;
    Uint8 *p_binchg_yx_ctrl_value;           // 是否为遥信，（非硬压板）
    Uint8 binchg_yx_ctrl_num;                // 遥信个数（不含隐含位）
    Uint8 *p_binchg_bi_ctrl_value;           // 是否为硬压板
    Uint8 binchg_bi_ctrl_num;                // 硬压板个数（不含隐含位），不大于254个  
    Uint8 *p_binchg_com_ctrl_value;          // 是否为通用开入
    Uint8 binchg_com_ctrl_num;               // 通用开入个数（不含隐含位），不大于254个

    // 运行报告
    DESCRIPTION** run_description;
    REFPARAMETER* run_refer_table;
    Uint16 *p_run_gin_value;
    SIGNAL_VALUE** p_run_value;
    Uint8 *p_run_ctrl_value;

    // 带值报告
    DESCRIPTION** ewd_description;
    REFPARAMETER* ewd_refer_table;
    Uint16 ewd_ctrl_num;
    Uint16 ewd_ctrl_num_0;
    Uint16 ewd_ctrl_num_1;
    Uint16 ewd_ctrl_num_2;
    Uint16 ewd_ctrl_num_3;
    Uint8 *p_ewd_ctrl_value;
    Uint8 *p_ewd_fun_value;
    Uint8 *p_ewd_inf_value;
    Uint8 *p_ewd_type_value;
    Uint16 *p_ewd_gin_value;
    SIGNAL_VALUE** p_ewd_value;

    DESCRIPTION **p_ewd_data_desc;
    REFPARAMETER *ewd_data_refer_table;
    Uint16 ewd_data_ctrl_num;
    Uint8 *p_ewd_data_ctrl_value;
    Uint16 *p_ewd_data_gin_value;
    Uint16 *p_ewd_data_gs_data_103_index;

    // 模拟量录波
    REFPARAMETER* wave_inst_user_refer_table;
    REFPARAMETER* wave_inst_debug_refer_table;
    Uint32 wave_analog_num;
    Uint16 wave_inst_user_ctrl_num;
    Uint16 wave_inst_debug_ctrl_num;
    DESCRIPTION** wave_analog_description;
    Uint8 *p_wave_analog_ctrl_value;
    Uint8 *acc_number;

    // 开关量录波
    REFPARAMETER* wave_bin_user_refer_table;
    REFPARAMETER* wave_bin_debug_refer_table;
    Uint32 wave_user_bin_int16_num;
    Uint32 wave_debug_bin_int16_num;
    Uint32 wave_bin_bit_num;
    Uint16 wave_bin_user_ctrl_num;
    Uint16 wave_bin_debug_ctrl_num;
    DESCRIPTION** wave_bin_description;
    Uint8 *p_wave_bin_ctrl_value;
    Uint8 *p_wave_bin_fun_value;
    Uint8 *p_wave_bin_inf_value;
    Uint16 *p_wave_bin_gin_value;

    REFPARAMETER* wave_pulse_refer_table;
    REFPARAMETER* matrix_name_refer_table;                           // 跳闸矩阵描述引用表，用于调试工具将跳闸矩阵定值按位展开
    Uint16 *p_matrix_gin_value;

    // 波形打印分页 (浙江103规约)
    REFPARAMETER* wave_title_refer_table;                            // 分页页标题 最大支持32页
    Uint32 *p_wave_page_value;
    Uint16 each_page_analog_num[PRINT_WAVE_PAGE_MAX];                // 每页包含的波形通道个数(经过ctrl处理)
    Uint16 each_page_pulse_num[PRINT_WAVE_PAGE_MAX];                 // 每页包含的脉冲个数(经过ctrl处理)
    Uint16 *p_each_page_analog_offset[PRINT_WAVE_PAGE_MAX];          // 每页包含的波形通道在wave_inst_user_refer_table中的偏移(经过ctrl处理)
    Uint16 *p_each_page_pulse_offset[PRINT_WAVE_PAGE_MAX];           // 每页包含的波形通道在wave_bin_user_refer_table中的偏移(经过ctrl处理)
    Uint16 *p_wave_pulse_page_value;
    Uint16 *p_print_page_gin_value;
    
    // 故障信息
    REFPARAMETER* fault_info_refer_table;
    DESCRIPTION** fault_info_description;
    Uint16 fault_info_ctrl_num;
    Uint8 *p_fault_info_ctrl_value;
    //HDR_FAULTINFO *p_hdr_fault_info;
    Uint16 fault_info_nof_fan_gin;
    Uint16 *p_fault_info_gin_value;

    // 扩展输出
    DESCRIPTION** extended_output_description;
    Uint8 *p_extended_output_ctrl_value;
    Uint16 *p_extended_output_gin_value;

    // 稳控装置断面运行方式
    REFPARAMETER* section_mode_refer_table;                           // 稳控装置断面运行方式状态值引用表
    REFPARAMETER* section_desc_refer_table;                           // 稳控装置断面运行方式描述引用表
    DESCRIPTION** section_mode_description;
    Uint8 *p_section_mode_ctrl_value;
    Uint8 *p_section_mode_num_value;
    Uint16 *p_section_mode_gin_value;
    Uint8 *p_section_desc_gin_h_value;
    SIGNAL_VALUE** p_section_mode_value;
    Uint16 section_mode_valid_num;

    // 通用引用表
    REFPARAMETER* common_title_refer_table;          // 中英文以':' 分隔,不同组标题以';'相隔
    int *p_common_each_group_num_value;
    DESCRIPTION** common_description;
    Uint8 *p_common_ctrl_value;
    Uint16 *p_common_gin_value;
    REFPARAMETER* common_refer_table;
    Uint32 all_common_content_num;
    SIGNAL_VALUE** p_common_value;

    // 各个报文SRAM文件指针
    EVENT_FILE *sram_trip_file;
    EVENT_FILE *sram_selfsuperv_file;
    EVENT_FILE *sram_binchg_file;
    EVENT_WITH_DATA_FILE *sram_ewd_file;
    WAVE_FILE *sram_wave_file;
    WAVE_FILE *sram_wave_lock_file;
    DYNAREC_FILE *sram_dynarec_file;
    EVENT_FILE *sram_run_file;

//    // 打印命令 89H
//    Uint16 print_rpt_gin_num;                         // 打印报告总数
//    Uint16 print_rpt_gin_cnt;                         // 打印报告本帧个数
//    Uint8  print_wave_no;                             // 打印动作报告的波形组号
//    Uint16 print_rpt_gin_no[256];                     // 打印动作报告的各个报告序号或通用分类服务各组GIN

    // 公用信息
    GS_DATA_STR gs_data_103[GS_DATA_SIZE_MAX];
    Uint32 gs_group_start[GS_DATA_GROUP_MAX];
    Uint32 all_gs_data_num;
    
    // 通用分类数据组的相关属性
    Uint8 comm_xml_str_array_num;
    GS_ATTR_STR gs_data_attr[GIN_NUM_MAX];
    GS_GROUP_STR gs_group_info[GS_DATA_GROUP_MAX];

    // 各语言版本的组标题
    GS_DATA_STR gs_title_chs[GS_DATA_GROUP_MAX];		// 固定中文组标题
    GS_DATA_STR gs_title_eng[GS_DATA_GROUP_MAX];		// 固定英文组标题
    
    // 各语言版本的组标题
	GS_DATA_STR gs_title_uart[GS_DATA_GROUP_MAX];		// 串口组标题

    // 电网故障序号的组标题描述
    GS_DATA_STR gs_nof_chs;								// 固定中文nof描述
    GS_DATA_STR gs_nof_eng;								// 固定英文nof描述
    
    
    Uint8 disable_timeout;                        // 某个TCP连接进行大量数据传输时暂停所有TCP超时判断，防止其它TCP等待过久导致中断连接  

    Uint8 set_grp_old;                            // 泰国103用来暂存当前定值区号，在timetask中更新

//    Uint8 *p_gs103_group_desc[2][52];             // 用于给打印
    
//    PRINT_FIFO_CMD print_fifo_cmd;
    MEM_SYS_TO_APP_STR sys_to_app;

    // 元件公用缓存
    char component_buf[COMPONENT_BUF_SIZE];
    
} IEC103;

extern IEC103 *pIec103;

// Iec103.c
extern IEC103 *newIec103(Component *Parent,const char *Name);
extern int initIec103(IEC103 *dp);

extern int initIec103Desc(IEC103 *dp);
extern int languageTypeChangedProcess(IEC103 *dp);
extern int getEventSramFile(IEC103 *dp);

extern void linkProcess(IEC103 *dp);
extern void appProcess(IEC103 *dp);
extern void timerTask(IEC103 *dp);

extern void setValCopy(IEC103 *dp);
extern int getEditedSettingGroup(IEC103 *dp);

extern int commMoniblkProcess0to1(IEC103 *dp);
extern int commMoniblkProcess1to0(IEC103 *dp);

extern int ioeventRptUpdateProcess(IEC103 *dp);
extern int tripRptUpdateProcess(IEC103 *dp);
extern int selfsupervRptUpdateProcess(IEC103 *dp);
extern int binchgRptUpdateProcess(IEC103 *dp);
extern int ewdRptUpdateProcess(IEC103 *dp);
extern int waveNofUpdateProcess(IEC103 *dp);

extern void teleStepUpdateOldValue(IEC103 *dp);
extern int teleStepUpdateProcess(IEC103 *dp);

//extern int funInf103WriteOneRow(IEC103 *dp,FILE *fp,int gsdata_index,int *p_no,int block_inf);
//extern int acc103WriteOneRow(IEC103 *dp,FILE *fp,int gsdata_index,int *p_no,int *acc_no);
//extern int funGs103WriteOneRow(IEC103 *dp,FILE *fp,int gsdata_index,int *p_no);
extern int formPCSXXXFile(IEC103 *dp);
extern int form103ProtocolFile(IEC103 *dp);
extern int formCommInfoFile(IEC103 *dp);

extern int getIfindex(char *net_name,int *p_ifindex);
extern int sendArpReply(char *p_mac,char *p_ip,int ifindex);

extern int telectrlRecvFromLogic(LOGIC2COMM *logic2comm);
extern int teleregulateRecvFromLogic(LOGIC2COMM *logic2comm);
extern int telectrlAsdu64RecvFromLogic(LOGIC2COMM *logic2comm);
extern int telectrlAsdu67RecvFromLogic(LOGIC2COMM *logic2comm);

// 
extern int getTripReferTableNum(IEC103 *dp, int index);
extern int getSelfsupervReferTableNum(IEC103 *dp, int index);
extern int getEnableBiNum(IEC103 *dp, int index);
extern int getOtherBiNum(IEC103 *dp, int index);
extern int getBinchgReferTableNum(IEC103 *dp, int index);
extern int getTelemeterReferTableNum(IEC103 *dp, int index);
extern int getTelectrlReferTableNum(IEC103 *dp, int index);
extern int getTeleregulateReferTableNum(IEC103 *dp, int index);
extern int getTelepulseReferTableNum(IEC103 *dp, int index);
extern int getTestOpReferTableNum(IEC103 *dp, int index);
extern int getTestZpgReferTableNum(IEC103 *dp, int index);
extern int addSetGrp(IEC103 *dp, int index);
extern int addMeasGrp(IEC103 *dp, int index);
extern int getFaultInfoReferTableNum(IEC103 *dp, int index);


// Iec103Const.c
extern LANGUAGE_NODE *write_err_inf0;
extern LANGUAGE_NODE *write_err_inf1;
extern LANGUAGE_NODE *write_err_inf2;
extern LANGUAGE_NODE *write_err_inf3;
extern LANGUAGE_NODE *write_err_inf4;
extern LANGUAGE_NODE *write_err_inf5;
extern LANGUAGE_NODE *write_err_inf6;

extern LANGUAGE_NODE *bin_close_str;  
extern LANGUAGE_NODE *bin_open_str;
extern LANGUAGE_NODE *trip_act_str;
extern LANGUAGE_NODE *trip_rec_str;
extern LANGUAGE_NODE *bi_close_str;
extern LANGUAGE_NODE *bi_open_str;
extern LANGUAGE_NODE *supv_alm_str;
extern LANGUAGE_NODE *supv_inalm_str;
extern LANGUAGE_NODE *vbi_close_str;
extern LANGUAGE_NODE *vbi_open_str;
extern LANGUAGE_NODE *ctrl_close_str;
extern LANGUAGE_NODE *ctrl_trip_str;
extern LANGUAGE_NODE *net_stat_str;
extern LANGUAGE_NODE *net_close_str;
extern LANGUAGE_NODE *net_open_str;
extern LANGUAGE_NODE *device_type_str;
extern LANGUAGE_NODE *event_with_data_str;
extern LANGUAGE_NODE *event_with_data_trp_str;
extern LANGUAGE_NODE *event_with_data_alm_str;
extern LANGUAGE_NODE *event_with_data_chg_str;
extern LANGUAGE_NODE *ewd_data_str;
extern LANGUAGE_NODE *ewd_close_str;
extern LANGUAGE_NODE *ewd_open_str;


#endif /* _Iec103_H */

