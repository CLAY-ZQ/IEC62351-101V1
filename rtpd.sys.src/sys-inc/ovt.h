
#ifndef	__INC_OVT_H
#define __INC_OVT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lv4_signal_list
{
    struct lv4_signal_list *next;
    void  *out_addr;
}LV4_SIGNAL_LIST;

extern LV4_SIGNAL_LIST *lv4_signal_list_head;

extern int  makeLocalOvt(void);
extern int  makeLocalBuf(void);
extern int  canOvtProcess(int len,int *offset,char *data);
extern int  htmOvtProcess(int len,int *offset,char *data);
extern int  localOvtProcess(int len,int *offset,char *data);
extern void recvOVTTbl(unsigned char source,int len,char *data);

extern void htm0Write(void);
extern void htm1Write(void);
extern void canVarWrite(void);
extern void localVarWrite(void);
extern void localBufRead(void);
extern int  htmNrtOvtPorcess(int len,int *offset,char *data);

#ifdef __cplusplus
}
#endif

#endif
