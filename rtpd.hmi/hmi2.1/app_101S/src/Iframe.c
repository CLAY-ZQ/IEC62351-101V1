/*
 * @Author: clay
 * @Date: 2026-02-13 16:51:44
 * @LastEditors: clay
 * @LastEditTime: 2026-02-13 16:53:31
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\app_101S\src\frame.c
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#include "Iframe.h"

void
Frame_destroy(Frame self)
{
    self->virtualFunctionTable->destroy(self);
}

void
Frame_resetFrame(Frame self)
{
    self->virtualFunctionTable->resetFrame(self);
}

void
Frame_setNextByte(Frame self, uint8_t byte)
{
    self->virtualFunctionTable->setNextByte(self, byte);
}

void
Frame_appendBytes(Frame self, uint8_t* bytes, int numberOfBytes)
{
    self->virtualFunctionTable->appendBytes(self, bytes, numberOfBytes);
}

int
Frame_getMsgSize(Frame self)
{
    return self->virtualFunctionTable->getMsgSize(self);
}

uint8_t*
Frame_getBuffer(Frame self)
{
    return self->virtualFunctionTable->getBuffer(self);
}


int
Frame_getSpaceLeft(Frame self)
{
    return self->virtualFunctionTable->getSpaceLeft(self);
}
