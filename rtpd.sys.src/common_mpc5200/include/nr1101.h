#ifndef _UAPC_NR1101_H
#define _UAPC_NR1101_H
#ifdef __cplusplus
extern "C" {
#endif

#define     CPU_TYPE 	    MPC5200
#define		SUPPORT_HTM

#define		FPGA_SRAM0_START 	0
#define		FPGA_SRAM1_START 	0

#define     INIT_CODE
#define     RTM_CODE

extern unsigned char char_bits;
extern unsigned char char_size;
extern unsigned char int16_size;
extern unsigned char int32_size;
extern unsigned char alignment_size;
extern unsigned char comm_way;
extern unsigned long board_type;
extern unsigned long version;
extern unsigned long lib_version;

extern unsigned char getChar(char *data, int *offset);
extern void  putChar(char *data, int *offset, unsigned char value);
extern unsigned short getInt16(char *data, int *offset);
extern void  putInt16(char *data, int *offset, unsigned short value);
extern unsigned long getInt32(char *data, int *offset);
extern void  putInt32(char *data, int *offset, unsigned long value);
extern unsigned long long  getInt64(char *data, int *offset);
extern void  putInt64(char *data, int *offset, unsigned long long value);
extern void  getString(char *src, int *offset, char *dst, int len);
extern void  putString(char *src, int len, char *dst, int *offset);
extern void  putValue(char *data, int *offset, char *value, int size);
extern void  putMemory(char *dest, int *offset, char *value, int size);
extern unsigned long getProgramTime();
extern unsigned long getProgramCrc();
extern void  typeSizeCheck();
extern void  calLoadRate();
extern int	 getViewDataLen();
extern void  resetCpu();
extern void  delayUs(int delay_time);
extern void  resetCommInit();
extern void  registerSystemStatus();

#ifdef __cplusplus
}
#endif
#endif //_UAPC_NR1101_H
