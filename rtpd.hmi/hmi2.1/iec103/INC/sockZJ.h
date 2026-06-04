
#ifndef _sockZJ_h
#define _sockZJ_h

#include "fd.h"

#define SOCK_T0_TIME              30000                  // T0 建立连接的超时 30s
#define SOCK_T1_TIME              15000                  // T1 发送或测试APDU的超时 15s
#define SOCK_T2_TIME              10000                  // T2 无数据报文时确认的超时，T2<T1 10s
#define SOCK_T3_TIME              20000                  // T3 长期空闲状态下发送测试帧的超时 20s
#define TIMER_SOCK_T0_NUM        (SOCK_T0_TIME/TIMER_MS)
#define TIMER_SOCK_T1_NUM        (SOCK_T1_TIME/TIMER_MS)
#define TIMER_SOCK_T2_NUM        (SOCK_T2_TIME/TIMER_MS)
#define TIMER_SOCK_T3_NUM        (SOCK_T3_TIME/TIMER_MS)

struct ZJ_TCPMSG                
{
    Uint8 head;                          // 0x68
    Uint8 length[2];                     // 数据长度     
    Uint8 addr[2];                         // 源设备地址
    Uint8 ctrl_low[2];                     // 控制域
    Uint8 ctrl_high[2];
    unsigned char data[8192];
} __attribute__((packed));

// 帧格式定义
#define I_FRAME_TYPE                0
#define S_FRAME_TYPE                1
#define U_FRAME_TYPE                3
#define U_FRAME_STATDT_EFFECT_TYPE  ((1<<2)|3)
#define U_FRAME_STATDT_CONFIRM_TYPE ((1<<3)|3)
#define U_FRAME_STOPDT_EFFECT_TYPE  ((1<<4)|3)
#define U_FRAME_STOPDT_CONFIRM_TYPE ((1<<5)|3)
#define U_FRAME_TESTFR_EFFECT_TYPE  ((1<<6)|3)
#define U_FRAME_TESTFR_CONFIRM_TYPE ((1<<7)|3)

#define PROTOCOL_104_GET_STARTDT(ctrl) ((ctrl>>2)&0x03)
#define PROTOCOL_104_GET_STOPDT(ctrl)  ((ctrl>>4)&0x03)
#define PROTOCOL_104_GET_TESTFR(ctrl)  ((ctrl>>6)&0x03)

#define PROTOCOL_104_CTRL_EFFECT   0x01
#define PROTOCOL_104_CTRL_CONFIRM  0x02

#define I_FRAME_K_VALUE              12          // 当未确认I格式APDU达到k个时，发送方停止传送
#define I_FRAME_W_VALUE              8           // 接收方收到w个I格式APDU后确认 (推荐：w不应超过2/3的k)

extern void zjCloseAllConn(void);
extern void zjCheckSockActivity(void);
extern void zjTcpReadMessage(FD103 *dp);
extern void zjCheckMsgToSend(void);
extern int zjSendTcpFrame(struct CONSOLE *p_console, Uint8 frame_type, char *asdu, int length);
extern struct CONSOLE * zjAddClientToConsole(struct CLIENT *client);

#endif


