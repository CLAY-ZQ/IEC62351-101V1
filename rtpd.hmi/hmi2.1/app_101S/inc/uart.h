/*
 * @Author: clay
 * @Date: 2025-07-01 17:14:56
 * @LastEditors: clay
 * @LastEditTime: 2026-02-10 20:17:04
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\app_101S\inc\uart.h
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef _uart_h
#define _uart_h

#define NUM_UART       2
#define E_UART_01      0
#define E_UART_02      1

typedef struct
{
#include "BaseComponent.h"
} UART_DEV;

typedef struct
{
    int         no;              //编号
    int         fd;              //句柄
    UINT32      baud;            //波特率
    UINT8       chk;             //校验位
    QUEUE_BYTE  queue_recv;      //接收队列
} UART;

extern UART_DEV g_UART_DEV;
extern UART uart[];
extern pthread_mutex_t uart_lock;

extern UART_DEV * newUart(UART_DEV * dp,Component *Parent,const char *Name);
extern int initUart(UART_DEV* dp);

extern int send_Uart(int fd, char *send_buf,int data_len);

#endif


