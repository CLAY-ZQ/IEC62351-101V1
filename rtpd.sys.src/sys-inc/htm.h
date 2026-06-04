#ifndef __INC_HTM_H
#define __INC_HTM_H

#ifdef __cplusplus
extern "C" {
#endif

#if CPU_TYPE == MPC5200
#if defined(OMAP_CPU_TYPE) && defined(DRA62X_CPU_TYPE)
#define INITHTM                 (_IO(1,  'h'))
#define STARTHTM                (_IO(2,  'h'))
#define GETBOARDNUM             (_IO(3,  'h'))
#define GET_PPS_LOCAL_TIMER     (_IO(4,  'h'))
#define GETCURRENTFRAMEPTR      (_IO(5,  'h'))
#define GET_IRIGB_TIME          (_IO(7,  'h'))
#define GET_IRIGB_STATUS        (_IO(8,  'h'))
#define SET_FAKE_PPS_PERIOD     (_IO(9,  'h'))
#define SET_FAKE_PPS_START      (_IO(10,  'h'))
#define FAKE_PPS_ENABLE         (_IO(11,  'h'))
#define GET_CURR_PERIOD_TIME    (_IO(12, 'h'))
#define SET_EXT_TIME_SRC        (_IO(13, 'h'))
#define GET_FAKE_PPS_LOCAL_TIMER    (_IO(14, 'h'))
#define GET_CURR_PPS_TICK	    (_IO(15, 'h'))
#define SET_TIME_THR            (_IO(18, 'h'))
#define SYNC_BY_HTM_DRV         (_IO(19, 'h'))
#define FAKE_PPS_WORK           (_IO(20, 'h'))
#define GET_IRIGB_INFO          (_IO(21, 'h'))
#define WRITE_DRY_CONTACT       (_IO(22, 'h'))
#define WRITE_EXT_UTC_SEC       (_IO(24, 'h'))
#define STOP_EXT_BOARD_PPS      (_IO(25, 'h'))
#define GET_SATE_NUM            (_IO(30, 'h'))
#define SET_TZ_OFFSET           (_IO(37, 'h'))
#define WRITE_EXT_FLAG          (_IO(38, 'h'))
#define SET_TIME_SIGNAL_TYPE    (_IO(39, 'h'))
#define GET_LCD_SHOW_SYN_INFO   (_IO(32, 'h'))
#else
#define INITHTM                 1
#define STARTHTM                2
#define GETBOARDNUM             3
#define GET_PPS_LOCAL_TIMER     4
#define GETCURRENTFRAMEPTR      5
#define GET_IRIGB_TIME          7
#define GET_IRIGB_STATUS        8
#define SET_FAKE_PPS_PERIOD     9
#define SET_FAKE_PPS_START      10
#define FAKE_PPS_ENABLE         11
#define GET_CURR_PERIOD_TIME    12
#define SET_EXT_TIME_SRC        13
#define GET_FAKE_PPS_LOCAL_TIMER    14
#define SET_TIME_THR            18
#define SYNC_BY_HTM_DRV         19
#define FAKE_PPS_WORK           20
#define GET_IRIGB_INFO          21
#define WRITE_DRY_CONTACT       22
#define WRITE_EXT_UTC_SEC       24
#define STOP_EXT_BOARD_PPS      25
#define GET_SATE_NUM            30
#define SET_TZ_OFFSET           37
#define WRITE_EXT_FLAG          38
#define SET_TIME_SIGNAL_TYPE    39
#define GET_LCD_SHOW_SYN_INFO   32
#endif

#define HTM_A_RAM_SIZE      0x00000080*4    // 128*4=512 bytes (HTM_A ADDRWIDTH=7)
#define HTM_B_RAM_SIZE      0x00000200*4    // 512*4 =2k bytes (HTM_B ADDRWIDTH=9)

#define HTM0_MAX_WORD_NUM   512
#define HTM1_MAX_WORD_NUM   1024

/*define htm config struct*/
struct HTM_Reg_Setting
{
    unsigned int set_swn_val_a;     // 本板HTM0发送起始地址
    unsigned int set_length_val_a;  // 本板HTM0发送长度
    unsigned int set_no_val_a;      // 本板HTM0发送起始节点号,节点号从1开始,单插件发送超过64个WORD节点号加1,插件变了节点加1,选择性传输不影响节点号
    unsigned int set_node_num_val_a;// HTM0总线节点数个数(仅MDSP有效)
    unsigned int set_irq_val_a;     // HTM0中断类型
    unsigned int period_fifo_val_a; // 没用到
    unsigned int interval_a;        // HTM0中断周期
    unsigned int word_num_a;        // 本板HTM0接收长度
    
    unsigned int set_swn_val_b;     // 本板HTM1发送起始地址
    unsigned int set_length_val_b;  // 本板HTM1发送长度
    unsigned int set_no_val_b;      // 本板HTM1发送起始节点号,从1开始,64个WORD一个节点
    unsigned int set_node_num_val_b;// HTM1总线节点数个数
    unsigned int set_irq_val_b;     // HTM1中断类型
    unsigned int period_fifo_val_b; // 没用到
    unsigned int interval_b;        // HTM1中断周期
    unsigned int word_num_b;        // 本板HTM1接收长度
};

struct HtmBufInfo
{
    unsigned short htm0_frame_size;
    unsigned short htm1_frame_size;
    Uint32 htm0_buffer_size;
    Uint32 htm1_buffer_size;
};

struct HtmCurrentPtr
{
    Uint32 htm0_current_read_ptr;
    Uint32 htm1_current_read_ptr;
    struct timeval tv;
    Uint32 status;
	Uint32 msecs;
};

extern Uint8  htm0_addr_used[];     // 镜像前的HTM0地址是否占用的标志
extern Uint8  htm1_addr_used[];     // 镜像前的HTM1地址是否占用的标志
extern Uint16 htm0_addr_new[];      // 镜像后的HTM0地址
extern Uint16 htm1_addr_new[];      // 镜像后的HTM1地址

extern int htm0_fd;
extern int htm1_fd;
extern Uint32 current_htm_tics;
extern int  getUsFromHtmTime(Uint32 htm_time);
extern int  getDataFramePtrWithTime(struct HtmBuf *buf,int us);
extern int  insertHtmIvtCallback(SIGNAL_VALUE *in,void (*func)(SIGNAL_VALUE *,void *,int),void *arg,int ref_index);
extern int  insertCanIvtCallback(SIGNAL_VALUE *in,void (*func)(SIGNAL_VALUE *,void *,int),void *arg,int ref_index);
extern int  insertLocalOvtCallback(SIGNAL_VALUE *in,void (*func)(SIGNAL_VALUE *,void *,int),void *arg,int ref_index);
#endif

extern Uint8 htm0_node_num,htm1_node_num,htm0_start_no,htm1_start_no;
extern Uint16 htm0_swn,htm1_swn,htm0_len,htm1_len,htm0_total_len,htm1_total_len;

extern  void initHtm(void);
extern  void startHtm(void);
extern  void recvHtmInfo(unsigned char source, int len,char *data);
extern  void setHtmInterruptMode(char htm0_interrupt,char htm1_interrupt);
extern  void setHtmInterruptDelayTime(unsigned short htm0_delay_time, unsigned short htm1_delay_time);

#ifdef __cplusplus
}
#endif
#endif //__INCDEFINETABLETYPEH
