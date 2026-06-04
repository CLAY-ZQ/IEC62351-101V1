#ifndef _uart_h
#define _uart_h

#include "enums.h"
#include "app103.h"

// PSC1--/dev/ttyS0 PRT
// PSC3--/dev/ttyS1 485B
// PSC4--/dev/ttyS2 DBG
// PSC5--/dev/ttyS3 485A
// PSC6--/dev/ttyS4 LCD
#define RS485A                     0                        // 后台通信A口
#define RS485B                     1                        // 后台通信B口
#define RSDBG                      2                        // 调试串口

#define RS485_103                  0
#define RS485_MODBUS               1						// old is RS485_LFP
#define RS485_DNP30                2                        // 单独进程
#define RS485_DLT645               3                        // 单独进程
#define RS485_MODBUS_DOWNWARD      9                        // 单独进程，原来是3，改为9


//MASTER STATION TO SUBSTAION'S FUNCTION CODE
#define RESTART     0X00
#define SENDDATA    0X03
#define SENDDATA_NACK   0X04
#define RESETLINK   0X07
#define CALLLINKSTA 0X09
#define CALLDATA1   0X0A
#define CALLDATA2   0X0B


//SUBSTATION TO MASTER STATION'S FUNCTION CODE
#define  M_CON_CONF    0X00
#define  M_CON_BUSY    0X01
#define  M_REP_DATA    0X08
#define  M_REP_NODA    0X09
#define  M_REP_LSTA    0X0B


#define PRM            0x40  // PRM
#define FCB            0x20  // FCB
#define FCV            0x10  // FCV

#define ACD            0x20  // ACD
#define DFC            0x10  // DFC

#define  GETFUN(C) (C & 0X0F)
#define  SETACD(C) (C | 0X20)

#define PL1_DATA                           1
#define PL2_DATA                           2

#define UART_BREAK_TIME            300000                    // 300s 串口断开超时时间
#define TIMER_UART_BREAK_NUM      (UART_BREAK_TIME/TIMER_MS)


#define GI_ASDU1   1
#define GI_ASDU10  2

#define IEC103_FIFO       "/dev/iec103_fifo"

#include "asdu.h"

typedef struct
{
    Uint32 baud_rate;
    Uint32 parity;   	  // 0:no parity, 1:odd parity, 2:even parity
}RS485_SET_ARG;

typedef union 
{
    unsigned char str[6];
    struct 
    {
        unsigned char head;
        unsigned char length;
        unsigned char relength;
        unsigned char rehead;
        unsigned char cntr;
        unsigned char addr;
    } strct;
} LINKHEAD;

// link layer end_report for unfixed length frame
typedef union 
{
    unsigned char str[2];
    struct 
    {
        unsigned char pt;
        unsigned char end;
    } strct;
} LINKEND;

typedef struct 
{
    unsigned char head;             // link layer head
    unsigned char ctrl;             // control field
    unsigned char addr;             // address field
    unsigned char parity;           // parity checking
    unsigned char end;              // link layer end
} FIX_FRAME;

struct UART
{
    APP103* app103;
    int     com_fd;              // 打开通讯串口返回的文件描述符,读入
    int     wr_fd;               // 打开通讯串口返回的文件描述符,写出
    Uint32  timeout;
    Uint8   com_addr;
    Uint32  baudrate;
    Uint32  last_baudrate;
    Uint32  delay_time;         // 485口读写转换延时时间，单位us
    Uint32  protocol;
    Uint32  last_protocol;
    Uint16  recv_data,recv_frame_num,send_frame_num,recv_addr_num;  //通讯口通讯状态

    // 串口链路层
    Uint8  send_buf[400];
    int    send_length;
    Uint8  fcb;
};

extern struct UART uart[3];

extern void newUart(Component* dp);
extern void initUart(Component* dp);

extern void uartTimeoutCheck();
extern void uartSetTimeTask();

#endif


