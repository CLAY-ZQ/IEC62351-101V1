/********************************************************************************
版权所有：Copyright (c) 
文 件 名：	Glb.h
版    本：	1.0
概    述： salason
作    者：      
日    期：	2019.4.24
修改记录：
            2019.4.24 create
*********************************************************************************/
#ifndef _GLB_H_
#define _GLB_H_
#include <stdint.h>
#include <stdlib.h>
#include <string.h>




typedef struct
{
	uint16_t millisecond;
	uint8_t minute;
	uint8_t hour;
	uint8_t date;
	uint8_t month;
	uint8_t year;
	uint8_t reserved;
}SYS_CP56Time2a;



#endif
