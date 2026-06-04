
#ifndef	_SubLcdComponent_H
#define _SubLcdComponent_H

#include "uapcslave.h"

#define MAX_HMI_BYTE		16
#define MAX_TX_BUF_LEN		4095

#define LCD_CMD_FIXFRESH    'F'
#define LCD_CMD_RSTFRESH    'R'

typedef struct
{
	#include "BaseComponent.h"
	
	int           dst_pid;						// 通讯LCD的pid
	
	REFPARAMETER *cmd_refer_table;				// 子站来的命令
	Uint8		**cmd_input;
	
	Uint8		  show_data[MAX_HMI_BYTE];		// 输出给子站的数据
	
	Uint16		  tx_buf_wr_ptr;
	Uint16		  tx_buf_rd_ptr;
	Uint8		  tx_buf[MAX_TX_BUF_LEN+1];		// 转发缓存
	
	Uint32		  tx_frequency_control;			// 中断发送频率控制

} SubLcdComponent;

extern SubLcdComponent *pSubLcd;
extern SubLcdComponent *newSubLcdComponent(Component *Parent,const char *Name);
extern int initSubLcdComponent(SubLcdComponent *dp);
extern int openFifo(int pid,int rw);
extern void (*hmiMsgCallback)(char pid,char *data,int length);
extern void writeFifo(int pid,char cmd,char *data,int len);

#endif
