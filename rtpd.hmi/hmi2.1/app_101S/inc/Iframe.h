/*
 * @Author: clay
 * @Date: 2026-02-13 16:51:20
 * @LastEditors: clay
 * @LastEditTime: 2026-02-14 11:23:20
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\app_101S\inc\Iframe.h
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef SRC_INC_FRAME_H_
#define SRC_INC_FRAME_H_

#include <stdint.h>

typedef struct sFrameVFT* FrameVFT;

typedef struct sFrame* Frame;

struct sFrameVFT {
    void (*destroy)(Frame self);
    void (*resetFrame)(Frame self);
    void (*setNextByte)(Frame self, uint8_t byte);
    void (*appendBytes)(Frame self, const uint8_t* bytes, int numberOfBytes);
    int (*getMsgSize)(Frame self);
    uint8_t* (*getBuffer)(Frame self);
    int (*getSpaceLeft)(Frame self);
};



struct sFrame {
    FrameVFT virtualFunctionTable;
};


void
Frame_destroy(Frame self);

void
Frame_resetFrame(Frame self);

void
Frame_setNextByte(Frame self, uint8_t byte);

void
Frame_appendBytes(Frame self, uint8_t* bytes, int numberOfBytes);

int
Frame_getMsgSize(Frame self);

uint8_t*
Frame_getBuffer(Frame self);

int
Frame_getSpaceLeft(Frame self);


#endif /* SRC_INC_FRAME_H_ */
