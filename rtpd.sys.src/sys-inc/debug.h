

#ifndef __INCDEBUGH
#define __INCDEBUGH

#ifdef __cplusplus
extern "C" {
#endif

extern int   dbgInit(void);
extern int   dbgDestroy(void);
extern void  debugProcess(unsigned char source,unsigned char len,char *data);
#ifdef __cplusplus
}
#endif

#endif  //__INCDEBUGH
