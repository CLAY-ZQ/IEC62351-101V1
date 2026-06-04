/***************************************************************************
                          sock.h  -  description
 ***************************************************************************/
#ifndef _sock_h
#define _sock_h

#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include "Print.h"

#define MAX_TCP_RESEND_TIMES  5				                // TCP报文重发次数
#define LIST_BUF_FRAME_NUM_MAX  2048                        // LISTBUF 最大个数
#define PRINT_SOCKET_FIFO       "/dev/print_socket_fifo"    // FIFO

extern int sendTcpFrame(PRINT *dp, char *asdu, int length);
extern int initNetPts(PRINT *dp);
extern int sendPrintStartCmd(PRINT *dp);
extern int sendPrintEndCmd(PRINT *dp);
extern int sendNetData(PRINT *dp, char *data, int length);
extern int addL1ListBufWithCheck(PRINT *dp,char* buf,int size);

#endif


