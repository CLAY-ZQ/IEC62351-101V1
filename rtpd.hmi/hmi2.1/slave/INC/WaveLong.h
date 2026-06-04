
#ifndef _Wave_Long_H
#define _Wave_Long_H

#include <semaphore.h>

#define WAVE_LONG_DIR      "/home/wave/long/"
#define MAX_LONG_WAVE_FILE_NUM 300

#define WAVE_LONG_BUFF_LEN   32768
#define WAVE_LONG_BUFF_MASK  0x7fff

typedef struct
{
    char              name[64];
    Uint8             type;//只支持float和int16 int32 int8                             取自SIGNAL_VALUE的 IN_COMM.type
    Uint8             level;//只支持htm0（对应level1）和htm1(对应level2）          取自SIGNAL_VALUE的 IN_COMM.comm_way
    Uint16            addr;//数据在数据包中的位置 利用SIGNAL_VALUE的IN_COMM.addr.u_htm的htm_addr和offset来计算  不同的type的不同level，计算方式不同
    char              unit[8];
    float32           coef_a;//ax+b中的a  short型为1，float型为 模的最大值/32767，因此float型必须配置模的最大值
    float32           coef_a_rev;//coef_a的倒数
    float32           coef_b;//ax+b中的b  一般恒设置为0
    float32           coef_prm;//一次侧系数 一二次变比
    float32           coef_sec;//二次侧系数 一般恒设置为1
    int16             buff[WAVE_LONG_BUFF_LEN]; //32768 > 12.8k
} WAVE_LONG_MX;

typedef struct
{
    char              name[64];
    Uint8             type;//实际用不到该变量                                      取自SIGNAL_VALUE的 IN_COMM.type
    Uint8             level;//只支持htm0（对应level1）和htm1(对应level2）          取自SIGNAL_VALUE的 IN_COMM.comm_way
    Uint16            addr;//数据在数据包中的位置 利用SIGNAL_VALUE的IN_COMM.addr.u_htm的htm_addr和offset来计算  htm_addr表示第几个字（4字节），offset表示在某个字中的偏移 0~31
    Uint16            offset;
    Uint8             reserved[2];
    int8              buff[WAVE_LONG_BUFF_LEN]; //32768 > 12.8k
} WAVE_LONG_ST;

typedef struct
{
    #include "BaseComponent.h"

    // 信号量
    sem_t write_nandflash_sem;

    // 用户级录波瞬时值
    REFPARAMETER* wave_inst_user_refer_table;
    DESCRIPTION **p_wave_inst_desc;
    SIGNAL_VALUE **p_wave_inst_value;

    // 用户级录波开关量值
    REFPARAMETER* wave_bin_user_refer_table;
    DESCRIPTION **p_wave_bin_desc;
    SIGNAL_VALUE **p_wave_bin_value;

    //parameter
    Uint32 set_freq_smp;   //录波采样频率（level1或level2频率）
    Uint32 set_freq_run;   //任务运行频率（level2频率）  set_freq_smp应为set_freq_run的整数倍

    Uint8  set_enable;     //使能
    Uint8  set_period;     //写文件周期 （5~120s）

    char                  set_dev_name[64];
    char                  set_station_name[64];

    float32 set_freq_sys;

    Uint16 rec_num_per_run;//每次读取应缓存的点数  = set_freq_smp / set_freq_run

    Uint32 local_sec_gs;
    Uint32 local_delta_cnt;
    Uint32 wave_start_sec_tmp;
    Uint32 wave_start_sec;
    Uint32 wave_end_sec;

    Uint8  flag_write_all_file;
    Uint8  flag_write_dat_file;
    Uint8  flag_init;
    Uint8  reserved[1];
    Uint32 cnt_data_num;//data文件总点数
    Uint32 cnt_data_num_rec;

    Uint32                num_mx;
    Uint32                num_st;
    WAVE_LONG_MX          *chn_mx;//遥测通道
    WAVE_LONG_ST          *chn_st;//遥信通道
    int32                 cnt_buff;//遥测遥信缓存区使用计数 从0增加到WAVE_LONG_BUFF_LEN
    int32                 cnt_buff_gs;
    int32                 pt_buff;//遥测遥信缓冲区下一个待写入位置的下标。
//    int32                 pt_buff_rec;//用于写文件用的参照指针
    int32                 pt_buff_gs;

    Uint32                htm0_read_ptr;
    Uint32                htm1_read_ptr;

    char                  file_name[64];
    int32                 wave_no;//录波序号
    FILE                  *fp_dat;
    int32                 cnt_dat_no;
    float32               smp_interval;//采样间隔
    int32                 cnt_inner;
} WAVE_LONG;

//================================================================================
// WAVE_LONG外部接口函数
//================================================================================
extern WAVE_LONG *newWaveLong(Component *Parent,const char *Name);
extern int initWaveLong(WAVE_LONG * dp);
extern int runWaveLong(WAVE_LONG *dp);
extern void runWaveLongThread(WAVE_LONG *dp);
#endif /* _Wave_Long_H */

