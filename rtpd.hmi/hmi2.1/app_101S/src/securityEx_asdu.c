/*
 * @Author: clay
 * @Date: 2026-02-13 16:25:59
 * @LastEditors: clay
 * @LastEditTime: 2026-02-14 11:24:40
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\app_101S\src\security_ex_asdu.c
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#include <stdlib.h>

#include "security_ex_asdu.h"
#include "Iframe.h"
#include "HMISub.h"


struct sASDUFrame {
    FrameVFT virtualFunctionTable;
    struct sSecurityExASDU *asdu;
};

void exASDUFrame_setNextByte(Frame self, Uint8 byte)
{
    struct sASDUFrame *frame = (struct sASDUFrame *)self;

    if(frame->asdu->payLoadSize > (frame->asdu->appliationParameter->maxSizeOfASDU - frame->asdu->asduHeaderLength))
    {
        TRACE_EXCEPTION_PRINT("payload oversize, size: %d", frame->asdu->payLoadSize);
        return;
    }

    frame->asdu->payload[frame->asdu->payLoadSize++] = byte;
}

void exASDUFrame_appendBytes(Frame self, const uint8_t* bytes, int numberOfBytes)
{
    struct sASDUFrame *frame = (struct sASDUFrame *)self;

    if((frame->asdu->payLoadSize + numberOfBytes) > (frame->asdu->appliationParameter->maxSizeOfASDU - frame->asdu->asduHeaderLength))
    {
        TRACE_EXCEPTION_PRINT("payload oversize, size: %d numberOfBytes: %d", frame->asdu->payLoadSize, numberOfBytes);
        return;
    }

    int i;
    for ( i = 0; i < numberOfBytes; i++)
    {
        frame->asdu->payload[frame->asdu->payLoadSize++] = bytes[i];
    }
}

void exASDUFrame_getSpace(Frame self)
{
    struct sASDUFrame *frame = (struct sASDUFrame *)self;

    return frame->asdu->appliationParameter->maxSizeOfASDU - frame->asdu->asduHeaderLength - frame->asdu->payLoadSize;
}

/**
 * @brief   实例化安全扩展asdu帧虚函数表
 */
static struct sFrameVFT exASDUFrame = {
    .destroy = NULL,
    .resetFrame = NULL,
    .setNextByte = exASDUFrame_setNextByte,
    .appendBytes = exASDUFrame_appendBytes,
    .getMsgSize = NULL,
    .getBuffer = NULL,
    .getSpaceLeft = exASDUFrame_getSpace
};


struct sSecurityExASDU * SecurityExASDU_Create(struct sSecurityApplicationParameter *applicationParameter, enum sSecurityExASDU_COT cot, UINT8 OA, UINT16 CA)
{
    struct sSecurityExASDUStatic *self = (struct sSecurityExASDUStatic *)calloc(1, sizeof(struct sSecurityExASDUStatic));
    UINT8 pos = 0;
    UINT8 caPos;
    UINT8 exSecurityASDUHeaderLength = 2 + applicationParameter->sizeOfCOT + applicationParameter->sizeOfCA;

    if(self)
    {
        self->encodeData[pos++] = 0;            
        self->encodeData[pos++] = 0;
        self->encodeData[pos++] = (Uint8)(cot & 0x3f);

        if(applicationParameter->sizeOfCOT > 1)
        {
            self->encodeData[pos++] = OA;
            caPos = 4;
        }
        else
            caPos = 3;
        
        self->encodeData[pos++] = (UINT8)(CA % 0x100);  /*公共地址低字节*/
        if (applicationParameter->sizeOfCA > 1)
        {
            self->encodeData[pos++] = (UINT8)(CA / 0x100);  /*公共地址高字节*/
        }

        self->asdu = self->encodeData;
        self->asduHeaderLength = exSecurityASDUHeaderLength;
        self->payload = self->encodeData + exSecurityASDUHeaderLength;
        self->payLoadSize = 0;
        self->appliationParameter = applicationParameter;
    }

    return (struct sSecurityExASDU *)self;
}

void SecurityExASDU_destory(struct sSecurityExASDU *self)
{
    if(self)
    {
        free(self);
    }
}

void SecurityExASDU_encode(struct sSecurityExASDU *self, Frame frame)
{
    Frame_appendBytes(frame, self->asdu, self->asduHeaderLength + self->payLoadSize);
}


struct sSecurityExASDU * SecurityExASDU_createFromBuffer(struct sSecurityExASDU *self, struct sSecurityApplicationParameter *applicationParameter, Uint8 *msg, Uint16 msgLength)
{
    UINT8 securityExASDUHeaderLength = 2 + applicationParameter->sizeOfCOT + applicationParameter->sizeOfCA;

    if(msgLength < securityExASDUHeaderLength)
        return NULL;

    if(self == NULL)
        self = (struct sSecurityExASDU *)calloc(1, sizeof(struct sSecurityExASDU));

    if(self)
    {
        self->asdu = msg;
        self->appliationParameter = applicationParameter;
        self->asduHeaderLength = securityExASDUHeaderLength;
        self->payload = msg + securityExASDUHeaderLength;
        self->payLoadSize = msgLength - securityExASDUHeaderLength;
    }
    return self;
}

// int SecirityExASDU_addInformationObject(struct sSecurityExASDU *self, )

















































