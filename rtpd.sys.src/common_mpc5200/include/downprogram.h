#ifndef __INC_DOWNPROGRAM_H
#define __INC_DOWNPROGRAM_H

#ifdef __cplusplus
extern "C" {
#endif


extern void downConfigMsgProcess(unsigned char source,int len,char *data);
extern void downDataMsgProcess(unsigned char source,int len,char *data);
#ifdef __cplusplus
}
#endif
#endif
