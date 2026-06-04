#ifndef _SECURITY_EX_H
#define _SECURITY_EX_H


#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <unistd.h>

#include "TypeDefine.h"


typedef struct sSecurityEx *SecurityEx;


int SecurityEx_init(SecurityEx self);
int SecurityEx_handler(SecurityEx self, UINT8 msg, Uint16 msgSize);



















#ifdef __cplusplus
}
#endif

#endif
