#ifndef _UAPC_NR1190_H
#define _UAPC_NR1190_H

#ifdef __cplusplus
extern "C" {
#endif

#include "enums.h"


#define     CPU_TYPE 	    MPC5200


#ifndef SUPPORT_HTM
#define SUPPORT_HTM
#endif

#define	FPGA_SRAM0_START 	0
#define	FPGA_SRAM1_START 	0

#define INIT_CODE
#define RTM_CODE

#define HTM0_MAX_RD_WORD_NUM    1024    // 直流1024，交流512
#define HTM1_MAX_RD_WORD_NUM    2048    // 直流2048，交流1024

#define INITHTM             (_IO(1,  'h'))
#define STARTHTM            (_IO(2,  'h'))
#define GETBOARDNUM         (_IO(3,  'h'))
//#define GETPPSTIMER         (_IO(4,  'h'))
#define GETCURRENTFRAMEPTR  (_IO(5,  'h'))
#define GETHTMINFO		    (_IO(6,  'h'))
//#define GETHTMTICKS         (_IO(12, 'h'))
#define SET_EXT_TIME_SRC    (_IO(13, 'h'))
#define GET_CURR_PPS_TICK	(_IO(15, 'h'))
#define HTM0_REMAP          (_IO(16, 'h'))
#define HTM1_REMAP          (_IO(17, 'h'))
#define SET_TIME_THR        (_IO(18, 'h'))
//#define SYNC_BY_HTM_DRV     (_IO(19, 'h'))
//#define FAKE_PPS_WORK       (_IO(20, 'h'))
#define GET_IRIGB_INFO      (_IO(21, 'h'))
#define WRITE_DRY_CONTACT   (_IO(22, 'h'))
#define WRITE_EXT_UTC_SEC   (_IO(24, 'h'))
#define STOP_EXT_BOARD_PPS  (_IO(25, 'h'))
#define GET_SATE_NUM        (_IO(30, 'h'))
#define GET_LEAP_SEC_FLAG	(_IO(31, 'h'))
#define SET_TZ_OFFSET       (_IO(37, 'h'))
#define WRITE_EXT_FLAG      (_IO(38, 'h'))
#define SET_TIME_SIGNAL_TYPE    (_IO(39, 'h'))

extern Uint8 char_bits;
extern Uint8 char_size;
extern Uint8 int16_size;
extern Uint8 int32_size;
extern Uint8 long_size;
extern Uint8 longlong_size;
extern Uint8 point_size;
extern Uint8 float_size;
extern Uint8 double_size;
extern Uint8 alignment_size;
extern Uint8 comm_way;
extern Uint32 board_type;
extern Uint32 version;
extern Uint32 lib_version;
extern Uint32 current_htm0_read_ptr;
extern Uint32 current_htm1_read_ptr;

extern int mcpu_type;

extern Uint8 getChar(char *data, int *offset);
extern void  putChar(char *data, int *offset, Uint8 value);
extern Uint16 getInt16(char *data, int *offset);
extern void  putInt16(char *data, int *offset, Uint16 value);
extern Uint32 getInt32(char *data, int *offset);
extern void  putInt32(char *data, int *offset, Uint32 value);
extern Uint64  getInt64(char *data, int *offset);
extern void  putInt64(char *data, int *offset, Uint64 value);
extern void  getString(char *src, int *offset, char *dst, int len);
extern void  putString(char *src, int len, char *dst, int *offset);
extern void  putValue(char *data, int *offset, char *value, int size);
extern void  putMemory(char *dest, int *offset, char *value, int size);
extern Uint32 getProgramTime();
extern Uint32 getProgramCrc();
extern void  typeSizeCheck();
extern void  calLoadRate();
extern int	 getViewDataLen();
extern void  resetCpu();
extern void  delayUs(int delay_time);
extern void  resetCommInit();
extern void  registerSystemStatus();
extern void  registerCommonStatus();

#ifdef __cplusplus
}
#endif
#endif //_UAPC_NR1190_H
