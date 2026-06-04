
#ifndef __INCCANMSGH
#define __INCCANMSGH

#ifdef __cplusplus
extern "C" {
#endif


/*define max can packet len*/
#define  MAX_PACKET_LEN		160
#include "msgtypes.h"

typedef struct
{
    unsigned char   app_type;
    unsigned char   addr;
    int             len;
    char            data[MAX_PACKET_LEN];
}CAN_MSG;

typedef struct
{
    unsigned char   app_type;
    unsigned char   addr;
    int             len;
    char            data[64];
}CAN_MINI_MSG;

typedef struct
{
    unsigned char   app_type;
    unsigned char   addr;
    int             len;
    char            data[8];
}CAN_LITE_MSG;

#if CPU_TYPE == MPC5200
extern int canInit();
extern int waitCanMsg(CAN_MSG *recv_msg);
#endif

extern int canTx(CAN_MSG *msg);
extern int canDrvTx(unsigned char app_type,unsigned char dst,int len,char *data);
extern void check_timeout_handler(void *dp);
extern void signalMsgProcess(unsigned char source,int len,char *data);

#ifdef DSP_MASTER
extern int initCanAppBuf(void);
extern int syncCanAppBuf(void);
extern CAN_MSG *sendCanMsgWithReply(CAN_MSG *send_msg);
extern CAN_MSG *waitingCanMsg(int check_timeout_flag);
#endif

#ifdef __cplusplus
}
#endif
#endif
