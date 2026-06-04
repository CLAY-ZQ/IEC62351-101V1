#if defined(OMAP_CPU_TYPE) && defined(DRA62X_CPU_TYPE)
#include "SyncTimeDra62x.h"
#else
#ifndef __INCSYNCTIMEH
#define __INCSYNCTIMEH

#include <time.h>
#include "uapcslave.h"
#include "Component.h"



#define RUN_CNT_1S          1200
#define INIT_WAITING_TIME   3600
/*
//ioctl of HTM driver
#define GET_PPS_LOCAL_TIMER     4
#define GET_IRIGB_TIME          7
#define GET_IRIGB_STATUS        8
#define SET_FAKE_PPS_PERIOD     9
#define SET_FAKE_PPS_START      10
#define FAKE_PPS_ENABLE         11
#define GET_CURR_PERIOD_TIME    12
#define SET_EXT_TIME_SRC        13
#define GET_FAKE_PPS_LOCAL_TIMER 14

#define SET_TIME_THR            18      //---新增ioctl
#define SYNC_BY_HTM_DRV         19      //---新增ioctl
#define FAKE_PPS_WORK           20      //---新增ioctl
#define GET_IRIGB_INFO          21      //---新增ioctl
#define WRITE_DRY_CONTACT       22
#define WRITE_EXT_UTC_SEC       24
#define STOP_EXT_BOARD_PPS      25
#define GET_SATE_NUM            30

*/

#define EXT_PPS_SRC         1
#define FAKE_PPS_SRC        0

#define TICK_1US            20UL
#define TICK_10US           (TICK_1US*10)
#define TICK_100US          (TICK_1US*100)
#define TICK_200US          (TICK_1US*200)
#define TICK_1MS            (TICK_1US*1000)
#define TICK_1S             (TICK_1MS*1000)
#define TICK_3S             (TICK_1S*3)

#define FAKE_PPS_MODIFY_DELAY_CNT  700

typedef struct
{
    unsigned char  year;
    unsigned char  hour;
    unsigned char  min;
    unsigned char  sec;
    unsigned short day;
    unsigned char  active;
    unsigned short rx_all_cnt;
    unsigned short rx_ok_cnt;
    unsigned short rx_fail_cnt;
}IRIGB_INFO;


#define SNTP_LI_MASK        0xC0
#define SNTP_LI_0           0x00           /* no warning  */
#define SNTP_LI_1           0x40           /* last minute has 61 seconds */
#define SNTP_LI_2           0x80           /* last minute has 59 seconds */
#define SNTP_LI_3           0xC0           /* alarm condition */

#define SNTP_VN_MASK        0x38
#define SNTP_VN_0           0x00           /* not supported */
#define SNTP_VN_1           0x08           /* the earliest version */
#define SNTP_VN_2           0x10
#define SNTP_VN_3           0x18           /* VxWorks implements this version */
#define SNTP_VN_4           0x20           /* the latest version, not yet  solidified */
#define SNTP_VN_5           0x28           /* reserved */
#define SNTP_VN_6           0x30           /* reserved */
#define SNTP_VN_7           0x38           /* reserved */

#define SNTP_MODE_MASK      0x07
#define SNTP_MODE_0         0x00           /* reserve */
#define SNTP_MODE_1         0x01           /* symmetric active */
#define SNTP_MODE_2         0x02           /* symmetric passive */
#define SNTP_MODE_3         0x03           /* client */
#define SNTP_MODE_4         0x04           /* server */
#define SNTP_MODE_5         0x05           /* broadcast */
#define SNTP_MODE_6         0x06           /* reserve for NTP control message */
#define SNTP_MODE_7         0x07           /* reserve for private use */

#define SNTP_STRATUM_0      0x00           /* unspecified or unavailable */
#define SNTP_STRATUM_1      0x01           /* primary source */
#define SNTP_UNIX_OFFSET    0x83aa7e80
#define TIMEVAL_USEC_MAX    1000000

typedef struct sntpPacket
{
    u_char  leapVerMode;
    u_char  stratum;
    char    poll;
    char    precision;
    u_long  rootDelay;
    u_long  rootDispersion;
    u_long  referenceIdentifier;

    /* latest available time, in 64-bit NTP timestamp format */
    u_long  referenceTimestampSec;
    u_long  referenceTimestampFrac;

    /* client transmission time, in 64-bit NTP timestamp format */
    u_long  originateTimestampSec;
    u_long  originateTimestampFrac;

    /* server reception time, in 64-bit NTP timestamp format */
    u_long  receiveTimestampSec;
    u_long  receiveTimestampFrac;

    /* server transmission time, in 64-bit NTP timestamp format */
    u_long  transmitTimestampSec;
    u_long  transmitTimestampFrac;
}SNTP_PACKET;

typedef struct sntpsTimeData
{
    u_long  seconds;
    u_long  fraction;
}SNTP_TIMESTAMP;

typedef struct str_NtpAuthenticationInfo
{
    unsigned long KeyID;
    u_char MessageDigest[16];
}NtpAuthenticationInfo;

typedef struct str_SntpFullPacket
{
    SNTP_PACKET Basic;
    NtpAuthenticationInfo Auth;
}SntpFullPacket;

typedef struct
{
#include "BaseComponent.h"

    //in
//    char *iec103_comm_alive;
//    char *iec61850_comm_alive;
    char *ppm;                          //空接点输入 来自智能开入板 可能是秒脉冲，也可能是分脉冲 为保持程序接口不变 继续沿用ppm名称
    long *utc_sec_in;                   //utc秒输入 一般来自光纤IRIG-B或IEC1588
    char *leap_sec_flag_in;             // 闰秒标志输入，一般来自光纤IRIG-B或IEC1588
    char *ext_board_pps_err;            //扩展板对时出错标志
    char *ext_board_pps_valid;
    char *setting_modified;             //有定值更新
    Uint16 *p_iec103_sync_cnt;          //103进程修改时间计数器
    Uint16 *p_dnp_sync_cnt;             //DNP进程修改时间计数器

    //out
    unsigned long utc_time;
    char pps_error;
    char pps_exist;                     //goose_9_1
    char signal_err;
    char service_err;
    char time_jump;
    Uint16 sync_state;
    Uint16 pps_hold_time;

//    char fake_pps_exist;
    char extern_set_time_enable;        //bit0/IEC103 DNP bit1/IEC61850
    char ext_board_sync_enable;         //允许扩展板向背板发PPS
    char irigb_485_err;

    //parameter
    long std_time_src;                  //0/硬对时  1/软对时  2/扩展板对时 3/无对时
    char app_set_time_enable;           //bit0/IEC103 bit1/IEC61850
    Uint8 time_zone_hour;
    Uint8 time_zone_minute;
    float time_zone;                    // 根据时区数值调整正确的时间
    unsigned long  sntp_srv_ip[2];      // SNTP服务器IP地址
    unsigned long  sntp_srv_ip_mask;    // SNTP服务器IP地址,不包括子网的部分
    char sntp_srv_enable;               // 装置作为SNTP服务器
    char sntp_as_bak;                   // 硬对时、扩展板对时模式下SNTP做为后备对时方式
    Uint32 time_thr;                    // 该定值不为0且对时源时间与本地时间差距超过该定值（单位s）时不修改本地时间

    //private
    unsigned long zero_start;           //私有变量开始
    unsigned long last_pps_tics;        //最近的PPS时刻
    unsigned long fake_pps_period;      //伪PPS周期
    unsigned long fake_pps_start;       //伪PPS起始时刻
    unsigned long last_fake_pps_tics;   //最近的伪PPS时刻
    long          last_extern_utc_sec;
    char          last_ext_board_pps_err;
    Uint32        last_time_jump_cnt;
    Uint32        time_jump_time;
    Uint32        last_time_thr;

    char last_pps_exist;
//    char fake_pps_work;
    char irigb_ok_flg;                  //外部IRIGB码卫星标志，预留
//    char fake_pps_enable;               //伪PPS使能标志
    char first_pps;
    int exist_pps_cnt;
//    char last_ppm;
    char last_dry_contact;
//    char ppm_coming;
//    char ppm_ok;
//    char start_check_ppm;
//    unsigned long last_ppm_tics;
    unsigned long one_sec_avg_task_cnt;
    unsigned long one_min_avg_task_cnt;
//    unsigned long ppm_delay_cnt;

    unsigned long read_fake_pps_delay_cnt;
    unsigned long without_pps_limit;
    unsigned long without_pps_cnt;
    unsigned long pps_delay_cnt;
//    unsigned long dbg_modify_fake_pps_setting_cnt;
//    unsigned long dbg_sys_time_sync_pps_ok_cnt;

    struct timeval current_tv;
    struct timeval set_tv;
//    IRIGB_INFO irigb_now;

    char last_pps;
    unsigned long last_pps_task_cnt;
    Uint16        last_103_sync_cnt;
    Uint32        last_103_sync_delay_cnt;
    Uint16        last_dnp_sync_cnt;
    Uint32        last_dnp_sync_delay_cnt;

    // SNTP相关变量
    int sntp_sock;                      // SNTP UDP socket
    int cur_sntp_srv;                   // 初始值为-2
                                        // -1表示SNTP服务器ip地址无效
                                        // 0表示使用主服务器
                                        // 1表示使用备用服务器
    Uint32 last_sntp_srv_ip;
    SNTP_TIMESTAMP sntp_send_time;      // 最近一次向SNTP服务器发出请求的UTC时刻
    unsigned long sntp_send_cnt;
    int sntp_p2p_res;
    unsigned long sntp_bc_no_sync_cnt;  // SNTP广播对时超时计数
    char sntp_sync;                     // SNTP对时成功
    char sntp_err;                      // SNTP错误标识

    char last_setting_modified;
    Uint32 last_ip_addr;
    unsigned long task_run_cnt;         // 任务周期计数

    unsigned long zero_end;             //私有变量结束
    
    //htm驱动对时信息返回给应用程序在液晶上显示
    char    lcdshow_sync_mode;                     //sync_mode*/synctime_mode                                                       
    char    lcdshow_time_signal_type;              //time_signal_type*                                                                                                  
    char    lcdshow_sync_ok;                      //sync_ok                                                         
    Uint32  lcdshow_time_thr;                      //time_thr                                                        
    int32   lcdshow_timezone_offset;               //tz_offset*                                                        
    Uint32  lcdshow_pps_tics_avg;                  //pps_tics_avg                                                    
    Uint32  lcdshow_pps_tics_sub;                  //pps_tics_sub                                                    
    Uint32  lcdshow_time_signal_state;             //*pTIME_SIGNAL_STATE_REG
    int     lcdshow_fpga_pps_src;                 //fpga_pps_src*                                                    
    Uint32  lcdshow_pps_tic;                       //current_pps_tics                                                
    Uint32  lcdshow_real_pps_tic_oks;              //dbg_real_pps_tic_oks*                                                                
    Uint32  lcdshow_real_pps_tic_diff_errs;        //dbg_real_pps_tic_diff_errs                                 
    Uint32  lcdshow_real_pps_err_tic_diff;         //dbg_real_pps_err_tic_diff                                  
    Uint32  lcdshow_irigb_rxcnt_all;               //readHtm(IRIGB_RXCNT_ALL)                  
    Uint32  lcdshow_irigb_rxcnt_ok;                //readHtm(IRIGB_RXCNT_OK)                   
    Uint32  lcdshow_irigb_rxcnt_fail;              //readHtm(IRIGB_RXCNT_FAIL)
    Uint32  lcdshow_irigbi_link_err_cnt;           //readHtm(0x1E18)  
    Uint32  lcdshow_irigbi_wave_err_cnt;           //readHtm(0x1E19)      
    int     lcdshow_irigb_ok;                     //irigb_ok*                                                   
    Uint32  lcdshow_irigb_sync_oks;                //dbg_irigb_sync_oks                                         
    char    lcdshow_ext_board_pps_err;             //ext_board_pps_err                                          
    char    lcdshow_ieee1588_pps_err;              //ext_board_pps_err                                          
    int     lcdshow_ext_board_signal_ok;           //ext_board_signal_ok*                                          
    Uint32  lcdshow_ext_board_pps_sync_oks;        //dbg_ext_board_pps_sync_oks*                                 
    Uint32  lcdshow_ext_board_sec_sync_oks;        //dbg_ext_board_sec_sync_oks*               
    int     lcdshow_ieee1588_ok;                   //ieee1588_ok*                              
    Uint32  lcdshow_ieee1588_pps_sync_oks;         //dbg_ieee1588_pps_sync_oks*                
    Uint32  lcdshow_ieee1588_sec_sync_oks;         //dbg_ieee1588_sec_sync_oks*               
    Uint32  lcdshow_mcpu_pps_sync_oks;             //dbg_mcpu_pps_sync_oks*                   
    Uint32  lcdshow_dry_contact_coming_cnt;        //dry_contact_coming_cnt                   
    Uint32  lcdshow_dry_contact_interval_tics;     //dry_contact_interval_tics*               
    Uint32  lcdshow_dry_contact_pps_cnt;           //dry_contact_pps_cnt*                     
    Uint32  lcdshow_dry_contact_ppm_cnt;           //dry_contact_ppm_cnt*                     
    Uint32  lcdshow_adjust_systime_cnt;            //dbg_adjust_systime_cnts                   
    Uint32  lcdshow_sync_sec_jump_cnt;             //sync_sec_jump_cnt*/jump_irigb_sec_int_cnt                     
    Uint32  lcdshow_signal_sec;                    //signal_sec                              
    Uint32  lcdshow_signal_sate_num;               //signal_sate_num                        
    Uint8   lcdshow_signal_leap;                   //signal_leap                             
    Uint8   lcdshow_signal_q;                      //signal_q                                
    Uint8   lcdshow_signal_parity;                 //signal_parity
	char    lcdshow_irigb_err;                      //irigb_err 
	char    lcdshow_time_src_select;                //time_src_select      
        
} SyncTime;

extern SyncTime *newSyncTime(Component *Parent, const char *Name);
extern void initSyncTime(SyncTime * dp);

#endif
#endif /* defined(OMAP_CPU_TYPE) && defined(DRA62X_CPU_TYPE) */
