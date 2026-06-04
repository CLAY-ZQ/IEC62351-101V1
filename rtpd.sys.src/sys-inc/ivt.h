
#ifndef	__INC_IVT_H
#define __INC_IVT_H

#ifdef __cplusplus
extern "C" {
#endif

#if CPU_TYPE == MPC5200
#include    "uapcslave.h"

extern void htmRead(void);
extern int  htmIvtInit(void);
extern int  htmIvtDestroy(void);
extern int  makeCanIvt(void);
extern int  makeHtmIvt(void);
extern int  selectHtmIvt(void);
extern IN_VALUE *getHtmInVarValue(SIGNAL_VALUE *in);

#else
extern void htm0Read(void);
extern void htm1Read(void);
#endif

extern void readCanVar(unsigned char app_type,unsigned char source,int len,char *data);
extern int  htmIvtProcess(int len,int *offset,char *data);
extern int  htmNrtIvtProcess(int len, int *offset, char *data);
extern int  canIvtProcess(int len,int *offset,char *data);
extern void recvIVTTbl(unsigned char source,int len,char *data);

#ifdef __cplusplus
}
#endif
#endif
