#include <stdio.h>
#include <string.h>

#include "HMISub.h"
#include "securityEx_information_object.h"


/**
 * @brief   安全扩展asdu信息体对象定义
 */
struct sSecurityExInformationObject {
    enum eSecurityEx_TypeID typeID;
    struct sSecurityEx_InformationObjectVFT informationObjectVFT;
};


int SecurityEx_InformationObject_encode(SecurityExInformationObject self, Frame frame, struct sSecurityApplicationParameter *applicationParameter)
{
    return self->informationObjectVFT.encodeFunction(self, frame, applicationParameter);
}


void SecurityEx_informationObject_destory(SecurityExInformationObject self)
{
    self->informationObjectVFT.destoryFunction(self);
}

enum eSecurityEx_TypeID SecurityEx_informationObject_getTypeID(SecurityExInformationObject self)
{
    return self->typeID;
}


static void pushUINT32ToUINT8Buff(UINT32 val,UINT8 *buff,INT32 len)
{
    int i;
    for(i=0; i<len; i++)
    {
        buff[i] = (val >> (i << 3)) & 0xff;
    }
}

static UINT32 getUINT32FromUINT8Buff(UINT8 *buff,INT32 len)
{
    int i;
    UINT32 val=0;

    for(i=0; i<len; i++)
    {
        val += (buff[i] << (i<<3));   
    }
    return val;
}

/*******************    类型标识 81：S_CH_NA_1 认证挑战    ********************/
struct sS_CH_NA_1_informationObject {
    enum eSecurityEx_TypeID typeID;
    struct sSecurityEx_InformationObjectVFT *informationObjectVFT;

    UINT8   asduSegment;            /**< asud分片 */
    UINT32  CSQ;                    /**< 挑战序列号 */
    UINT16  USR;                    /**< 用户编号 */
    UINT8   MAL;                    /**< MAC算法 */
    UINT16  RSC;                    /**< 挑战原因 */
    UINT16  CLN;                    /**< 挑战数据长度 */
    UINT8   * data;                  /**< 伪随机挑战数据 */
};

/**
 * @brief   认证挑战信息体对象编码
 */
int SecutiryEx_S_CH_NA_1_informationObject_encode(struct sS_CH_NA_1_informationObject *self, Frame frame, struct sSecurityApplicationParameter *applicationParameter)
{
    if(Frame_getSpaceLeft(frame) < 11)
    {
        TRACE_EXCEPTION_PRINT("Out of space, space: %d", Frame_getSpaceLeft(frame));
        return -1;
    }

    Frame_appendBytes(frame, (char*)&self->asduSegment, 1);
    Frame_appendBytes(frame, (char *)&self->CSQ, 4);
    Frame_appendBytes(frame, (char*)&self->USR, 2);
    Frame_appendBytes(frame, (char*)&self->MAL, 1);
    Frame_appendBytes(frame, (char*)&self->RSC, 2);
    Frame_appendBytes(frame, (char*)&self->CLN, 2);

    if((self->CLN > 0) && (self->data != NULL))
    {
        Frame_appendBytes(frame, self->data, self->CLN);
    }
    return 0;
}

/**
 * @brief   挑战应答信息体对象销毁
 */
void SecutiryEx_S_CH_NA_1_informationObject_destory(struct sS_CH_NA_1_informationObject *self)
{
    if(self)
    {
        if(self->data)
            free(self->data);
        
        free(self);
    }
} 

/**
 * 认证挑战信息体对象虚函数表
 */
static struct sSecurityEx_InformationObjectVFT S_CH_NA_1_informationObjectVFT = {
    .encodeFunction = SecutiryEx_S_CH_NA_1_informationObject_encode,
    .destoryFunction = SecutiryEx_S_CH_NA_1_informationObject_destory
};

/**
 * @brief   认证挑战信息体对象初始化
 */
static void SecutiryEx_S_CH_NA_1_informationObject_init(struct sS_CH_NA_1_informationObject *self)
{
    self->informationObjectVFT = &(S_CH_NA_1_informationObjectVFT);
    self->typeID = S_CH_NA_1;
}

/**
 * @brief   创建认证挑战信息体对象
 */
struct sS_CH_NA_1_informationObject* SecutiryEx_S_CH_NA_1_informationObject_create(struct sS_CH_NA_1_informationObject *self, UINT8 segment,UINT16 cln)
{   
    if(self == NULL)
        self = (struct sS_CH_NA_1_informationObject*)calloc(1, sizeof(struct sS_CH_NA_1_informationObject));

    if(self)
    {
        SecutiryEx_S_CH_NA_1_informationObject_init(self);
        self->asduSegment = segment;
        if(cln > 0)
        {
            self->data = (char *)malloc(cln);
        }
    }
    return self;
}


struct sS_CH_NA_1_informationObject* SecutiryEx_S_CH_NA_1_informationObject_getFromBuffer(struct sS_CH_NA_1_informationObject *self, UINT8 *msg, Uint16 msgSize, UINT8 startIdx)
{
    UINT8 minSize = startIdx + 11;

    if(minSize > msgSize)
    {
        TRACE_EXCEPTION_PRINT("invalid ASDU , msg too small");
        return NULL;
    }

    if(self == NULL)
        self = (struct sS_CH_NA_1_informationObject *)calloc(1, sizeof(struct sS_CH_NA_1_informationObject));

    if(self)
    {
        SecutiryEx_S_CH_NA_1_informationObject_init(self);

        self->asduSegment = msg[startIdx++];
        self->CSQ = getUINT32FromUINT8Buff(&msg[startIdx], 4);
        startIdx += 4;
        
        self->USR = getUINT32FromUINT8Buff(&msg[startIdx], 2);
        startIdx += 2;

        self->MAL = getUINT32FromUINT8Buff(&msg[startIdx], 1);
        startIdx += 1;

        self->RSC = getUINT32FromUINT8Buff(&msg[startIdx], 2);
        startIdx += 2;

        self->CLN = getUINT32FromUINT8Buff(&msg[startIdx], 2);
        startIdx += 2;

        if(self->CLN > 0)
            self->data = (char*)malloc(self->CLN);
        memcpy(self->data, &msg[startIdx], self->CLN);
    }
    return self;
}

/**
 * @brief   设置asdu分片
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDUSegment(struct sS_CH_NA_1_informationObject *self, UINT8 segment)
{   
    if(self)
    {
        self->asduSegment = segment;
    }
}

/**
 * @brief   获取asdu分片
 */
UINT8 SecutiryEx_S_CH_NA_1_informationObject_getASDUSegment(struct sS_CH_NA_1_informationObject *self)
{
    return self->asduSegment;
}

/**
 * @brief   设置asdu CSQ
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDU_CSQ(struct sS_CH_NA_1_informationObject *self, Uint32 csq)
{   
    if(self)
    {
        self->CSQ = csq;
    }
}

/**
 * @brief   获取asdu CSQ
 */
UINT8 SecutiryEx_S_CH_NA_1_informationObject_getASDU_CSQ(struct sS_CH_NA_1_informationObject *self)
{
    return self->CSQ;
}

/**
 * @brief   设置asdu USR
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDU_USR(struct sS_CH_NA_1_informationObject *self, Uint16 usr)
{   
    if(self)
    {
        self->USR = usr;
    }
}

/**
 * @brief   获取asdu CSQ
 */
UINT8 SecutiryEx_S_CH_NA_1_informationObject_getASDU_USR(struct sS_CH_NA_1_informationObject *self)
{
    return self->USR;
}

/**
 * @brief   设置asdu MAL
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDU_MAL(struct sS_CH_NA_1_informationObject *self, Uint8 mal)
{   
    if(self)
    {
        self->MAL = mal;
    }
}

/**
 * @brief   获取asdu MAL
 */
UINT8 SecutiryEx_S_CH_NA_1_informationObject_getASDU_MAL(struct sS_CH_NA_1_informationObject *self)
{
    return self->MAL;
}

/**
 * @brief   设置asdu RSC
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDU_RSC(struct sS_CH_NA_1_informationObject *self, Uint16 rsc)
{   
    if(self)
    {
        self->RSC = rsc;
    }
}

/**
 * @brief   获取asdu RSC
 */
UINT8 SecutiryEx_S_CH_NA_1_informationObject_getASDU_RSC(struct sS_CH_NA_1_informationObject *self)
{
    return self->RSC;
}

/**
 * @brief   设置asdu CLN
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDU_CLN(struct sS_CH_NA_1_informationObject *self, Uint16 cln)
{   
    if(self)
    {
        self->CLN = cln;
    }
}

/**
 * @brief   获取asdu CLN
 */
UINT8 SecutiryEx_S_CH_NA_1_informationObject_getASDU_CLN(struct sS_CH_NA_1_informationObject *self)
{
    return self->CLN;
}


/**
 * @brief   设置asdu 伪随机挑战数据
 */
void SecutiryEx_S_CH_NA_1_informationObject_setASDU_data(struct sS_CH_NA_1_informationObject *self, UINT8 *data, UINT16 dataSize)
{   
    if((data == NULL) && (dataSize == 0))
    {
        TRACE_EXCEPTION_PRINT("fail param");
        return;
    }

    if(dataSize > self->CLN)
    {
        TRACE_EXCEPTION_PRINT("data too length");
        return;
    }

    int i;
    for ( i = 0; i < self->CLN; i++)
    {
        self->data[i] = data[i];
    }
}

/**
 * @brief   获取伪随机挑战数据首地址
 */
UINT8 *SecutiryEx_S_CH_NA_1_informationObject_getASDU_data(struct sS_CH_NA_1_informationObject *self)
{
    return self->data;
}



/*******************    类型标识 82：S_RP_NA_1 认证回复    ********************/
struct sS_RP_NA_1_informationObject {
    enum eSecurityEx_TypeID typeID;
    struct sSecurityEx_InformationObjectVFT *informationObjectVFT;

    UINT8   asduSegment;            /**< asud分片 */
    UINT32  CSQ;                    /**< 挑战序列号 */
    UINT16  USR;                    /**< 用户编号 */
    UINT16  HLN;                    /**< MAC长度 */
    UINT8   *macBuffer;             /**< MAC值 */
};

/**
 * @brief   认证应答信息体对象编码
 */
int SecutiryEx_S_RP_NA_1_informationObject_encode(struct sS_RP_NA_1_informationObject *self, Frame frame, struct sSecurityApplicationParameter *applicationParameter)
{
    if(Frame_getSpaceLeft(frame) < 9)
    {
        TRACE_EXCEPTION_PRINT("Out of space, space: %d", Frame_getSpaceLeft(frame));
        return -1;
    }

    Frame_appendBytes(frame, (char*)&self->asduSegment, 1);
    Frame_appendBytes(frame, (char *)&self->CSQ, 4);
    Frame_appendBytes(frame, (char*)&self->USR, 2);
    Frame_appendBytes(frame, (char*)&self->HLN, 2);

    if((self->HLN > 0) && (self->macBuffer != NULL))
    {
        Frame_appendBytes(frame, self->macBuffer, self->HLN);
    }
    return 0;
}

/**
 * @brief   认证应答信息体对象销毁
 */
void SecutiryEx_S_RP_NA_1_informationObject_destory(struct sS_RP_NA_1_informationObject *self)
{
    if(self)
    {
        if(self->macBuffer)
            free(self->macBuffer);
        
        free(self);
    }
} 

/**
 * 认证应答信息体对象虚函数表
 */
static struct sSecurityEx_InformationObjectVFT sS_RP_NA_1_informationObjectVFT = {
    .encodeFunction = SecutiryEx_S_RP_NA_1_informationObject_encode,
    .destoryFunction = SecutiryEx_S_RP_NA_1_informationObject_destory
};

/**
 * @brief   认证挑战信息体对象初始化
 */
static void SecutiryEx_S_RP_NA_1_informationObject_init(struct sS_RP_NA_1_informationObject *self)
{
    self->informationObjectVFT = &(sS_RP_NA_1_informationObjectVFT);
    self->typeID = S_RP_NA_1;
}

/**
 * @brief   创建认证应答信息体对象
 */
struct sS_RP_NA_1_informationObject* SecutiryEx_S_RP_NA_1_informationObject_create(struct sS_RP_NA_1_informationObject *self, UINT8 segment,UINT16 hln)
{   
    if(self == NULL)
        self = (struct sS_RP_NA_1_informationObject*)calloc(1, sizeof(struct sS_RP_NA_1_informationObject));

    if(self)
    {
        SecutiryEx_S_RP_NA_1_informationObject_init(self);
        self->asduSegment = segment;
        if(hln > 0)
        {
            self->macBuffer = (char *)malloc(hln);
        }
    }
    return self;
}

/**
 * @brief   从缓冲区创建认证应答信息体
 */
struct sS_RP_NA_1_informationObject* SecutiryEx_S_RP_NA_1_informationObject_getFromBuffer(struct sS_RP_NA_1_informationObject *self, UINT8 *msg, Uint16 msgSize, UINT8 startIdx)
{
    UINT8 minSize = startIdx + 9;

    if(minSize > msgSize)
    {
        TRACE_EXCEPTION_PRINT("invalid ASDU , msg too small");
        return NULL;
    }

    if(self == NULL)
        self = (struct sS_RP_NA_1_informationObject *)calloc(1, sizeof(struct sS_RP_NA_1_informationObject));

    if(self)
    {
        SecutiryEx_S_RP_NA_1_informationObject_init(self);

        self->asduSegment = msg[startIdx++];
        self->CSQ = getUINT32FromUINT8Buff(&msg[startIdx], 4);
        startIdx += 4;
        
        self->USR = getUINT32FromUINT8Buff(&msg[startIdx], 2);
        startIdx += 2;

        self->HLN = getUINT32FromUINT8Buff(&msg[startIdx], 2);
        startIdx += 2;

        if(self->HLN > 0)
            self->macBuffer = (char*)malloc(self->HLN);
        memcpy(self->macBuffer, &msg[startIdx], self->HLN);
    }
    return self;
}

/**
 * @brief   设置asdu分片
 */
void SecutiryEx_S_RP_NA_1_informationObject_setSegment(struct sS_RP_NA_1_informationObject *self, UINT8 segment)
{
    self->asduSegment = segment;
}

/**
 * @brief   获取asdu分片
 */
void SecutiryEx_S_RP_NA_1_informationObject_getSegment(struct sS_RP_NA_1_informationObject *self, UINT8 segment)
{
    return self->asduSegment;
}

/**
 * @brief   设置asdu CSQ
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_CSQ(struct sS_RP_NA_1_informationObject *self, UINT32 csq)
{
    self->CSQ = csq;
}

/**
 * @brief   获取asdu分片
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_CSQ(struct sS_RP_NA_1_informationObject *self)
{
    return self->CSQ;
}

/**
 * @brief   设置asdu USR
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_USR(struct sS_RP_NA_1_informationObject *self, UINT16 usr)
{
    self->USR = usr;
}

/**
 * @brief   获取asdu USR
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_USR(struct sS_RP_NA_1_informationObject *self)
{
    return self->USR;
}

/**
 * @brief   设置asdu HLN
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_HLN(struct sS_RP_NA_1_informationObject *self, UINT16 hln)
{
    self->HLN = hln;
}

/**
 * @brief   获取asdu HLN
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_USR(struct sS_RP_NA_1_informationObject *self)
{
    return self->HLN;
}

/**
 * @brief   设置asdu mac
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_MAC(struct sS_RP_NA_1_informationObject *self, UINT8 *data, UINT16 *dataSize)
{
    if((data == NULL) || (dataSize == 0))
        return;

    if(dataSize > self->HLN)
        return;
    
    int i;
    for ( i = 0; i < self->HLN; i++)
    {
        self->macBuffer[i] = data[i];
    }
}

/**
 * @brief   获取asdu macBuffer首地址
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_USR(struct sS_RP_NA_1_informationObject *self)
{
    return self->macBuffer;
}


/*******************    类型标识 83：S_AR_NA_1 主动认证    ********************/
struct sS_AR_NA_1_informationObject {
    enum eSecurityEx_TypeID typeID;
    struct sSecurityEx_InformationObjectVFT *informationObjectVFT;

    UINT8   asduSegment;            /**< asud分片 */
    UINT8   *Data60870_asdu;        /**< 封装的60870标准asdu */
    UINT8   Data60870_asdu_len;     /**< 封装的60870标准ASDU长度 */
    UINT32  CSQ;                    /**< 挑战序列号 */
    UINT16  USR;                    /**< 用户编号 */
    UINT8   *macBuffer;             /**< MAC值 */
};

/**
 * @brief   主送认证信息体对象编码
 */
int SecutiryEx_S_AR_NA_1_informationObject_encode(struct sS_AR_NA_1_informationObject *self, Frame frame, struct sSecurityApplicationParameter *applicationParameter)
{
    if(Frame_getSpaceLeft(frame) < 9)
    {
        TRACE_EXCEPTION_PRINT("Out of space, space: %d", Frame_getSpaceLeft(frame));
        return -1;
    }

    Frame_appendBytes(frame, (char*)&self->asduSegment, 1);
    Frame_appendBytes(frame, (char *)&self->CSQ, 4);
    Frame_appendBytes(frame, (char*)&self->USR, 2);
    Frame_appendBytes(frame, (char*)&self->HLN, 2);

    if((self->HLN > 0) && (self->macBuffer != NULL))
    {
        Frame_appendBytes(frame, self->macBuffer, self->HLN);
    }
    return 0;
}

/**
 * @brief   主动认证信息体对象销毁
 */
void SecutiryEx_S_AR_NA_1_informationObject_destory(struct sS_AR_NA_1_informationObject *self)
{
    if(self)
    {
        if(self->Data60870_asdu)
        {
            free(self->Data60870_asdu);
        }

        if(self->macBuffer)
        {
            free(self->macBuffer);
        }
        
        free(self);
    }
} 

/**
 *      主动认证信息体对象虚函数表
 */
static struct sSecurityEx_InformationObjectVFT sS_AR_NA_1_informationObjectVFT = {
    .encodeFunction = SecutiryEx_S_AR_NA_1_informationObject_encode,
    .destoryFunction = SecutiryEx_S_AR_NA_1_informationObject_destory
};

/**
 * @brief   主动认证信息体对象初始化
 */
static void SecutiryEx_S_AR_NA_1_informationObject_init(struct sS_AR_NA_1_informationObject *self)
{
    self->informationObjectVFT = &(sS_AR_NA_1_informationObjectVFT);
    self->typeID = S_AR_NA_1;
}

/**
 * @brief   主动认证应答信息体对象
 */
struct sS_RP_NA_1_informationObject* SecutiryEx_S_AR_NA_1_informationObject_create(struct sS_AR_NA_1_informationObject *self, UINT8 segment,UINT16 hln)
{   
    if(self == NULL)
        self = (struct sS_RP_NA_1_informationObject*)calloc(1, sizeof(struct sS_RP_NA_1_informationObject));

    if(self)
    {
        SecutiryEx_S_AR_NA_1_informationObject_init(self);
        self->asduSegment = segment;
    }
    return self;
}

/**
 * @brief   从缓冲区创建主动认证信息体
 */
struct sS_AR_NA_1_informationObject* SecutiryEx_S_AR_NA_1_informationObject_getFromBuffer(struct sS_AR_NA_1_informationObject *self, UINT8 *msg, Uint16 msgSize, UINT8 startIdx)
{
    if(self == NULL)
        self = (struct sS_AR_NA_1_informationObject *)calloc(1, sizeof(struct sS_AR_NA_1_informationObject));

    if(self)
    {
        SecutiryEx_S_AR_NA_1_informationObject_init(self);

        self->asduSegment = msg[startIdx++];

        UINT8 Data60870_asdu_typeID = getUINT32FromUINT8Buff(*msg[startIdx], 1);    /*获取标准asud类型标识符*/
        TRACE_EXCEPTION_PRINT("Data60870_asdu_typeID: %d", Data60870_asdu_typeID);


        self->CSQ = getUINT32FromUINT8Buff(&msg[startIdx], 4);
        startIdx += 4;
        
        self->USR = getUINT32FromUINT8Buff(&msg[startIdx], 2);
        startIdx += 2;

        if(self->HLN > 0)
            self->macBuffer = (char*)malloc(self->HLN);
        memcpy(self->macBuffer, &msg[startIdx], self->HLN);
    }
    return self;
}

/**
 * @brief   设置asdu分片
 */
void SecutiryEx_S_RP_NA_1_informationObject_setSegment(struct sS_RP_NA_1_informationObject *self, UINT8 segment)
{
    self->asduSegment = segment;
}

/**
 * @brief   获取asdu分片
 */
void SecutiryEx_S_RP_NA_1_informationObject_getSegment(struct sS_RP_NA_1_informationObject *self, UINT8 segment)
{
    return self->asduSegment;
}

/**
 * @brief   设置asdu CSQ
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_CSQ(struct sS_RP_NA_1_informationObject *self, UINT32 csq)
{
    self->CSQ = csq;
}

/**
 * @brief   获取asdu分片
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_CSQ(struct sS_RP_NA_1_informationObject *self)
{
    return self->CSQ;
}

/**
 * @brief   设置asdu USR
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_USR(struct sS_RP_NA_1_informationObject *self, UINT16 usr)
{
    self->USR = usr;
}

/**
 * @brief   获取asdu USR
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_USR(struct sS_RP_NA_1_informationObject *self)
{
    return self->USR;
}

/**
 * @brief   设置asdu HLN
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_HLN(struct sS_RP_NA_1_informationObject *self, UINT16 hln)
{
    self->HLN = hln;
}

/**
 * @brief   获取asdu HLN
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_USR(struct sS_RP_NA_1_informationObject *self)
{
    return self->HLN;
}

/**
 * @brief   设置asdu mac
 */
void SecutiryEx_S_RP_NA_1_informationObject_setASDU_MAC(struct sS_RP_NA_1_informationObject *self, UINT8 *data, UINT16 *dataSize)
{
    if((data == NULL) || (dataSize == 0))
        return;

    if(dataSize > self->HLN)
        return;
    
    int i;
    for ( i = 0; i < self->HLN; i++)
    {
        self->macBuffer[i] = data[i];
    }
}

/**
 * @brief   获取asdu macBuffer首地址
 */
void SecutiryEx_S_RP_NA_1_informationObject_getASDU_USR(struct sS_RP_NA_1_informationObject *self)
{
    return self->macBuffer;
}








































