/*
 * @Author: clay
 * @Date: 2026-02-13 16:25:59
 * @LastEditors: clay
 * @LastEditTime: 2026-02-16 10:52:44
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\app_101S\inc\security_ex_asdu.h
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef _SECURITY_EX_ASDU_H
#define _SECURITY_EX_ASDU_H


#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <unistd.h>

#include "TypeDefine.h"

/**
 * @brief   安全扩展asdu应用层属性定义
 */
struct sSecurityApplicationParameter {
    UINT8   sizeOfTypeID;               /**< 类型标识长度 */
    UINT8   sizeOfVSQ;                  /**< 可变结构限定词长度 */
    UINT8   sizeOfCOT;                  /**< 传送原因长度 */
    UINT8   originatorAddress;          /**< 源地址 */
    UINT8   sizeOfCA;                   /**< 公共地址长度 */
    UINT8   sizeOfIOA;                  /**< 信息体地址长度 */
    UINT16  maxSizeOfASDU;              /**< 最大asdu长度 */
};

/**
 * @brief   安全扩展asdu定义
 */
struct sSecurityExASDU {
    struct sSecurityApplicationParameter *appliationParameter;    
    Uint8 *asdu;
    Uint8 asduHeaderLength;
    Uint8 *payload;
    Uint16 payLoadSize;
};

/**
 * @brief   安全扩展静态asdu定义
 */
struct sSecurityExASDUStatic {
    struct sSecurityApplicationParameter *appliationParameter;    
    Uint8 *asdu;
    Uint8 asduHeaderLength;
    Uint8 *payload;
    Uint16 payLoadSize;
    Uint8 encodeData[256];
};

/**
 * @brief   安全扩展asdu传送原因定义
 */
enum sSecurityExASDU_COT {
    EX_ASDU_COT_AUTH = 14,          /**< 认证 */
    EX_ASDU_COT_UNKNOW_TYPE_ID,     /**< 未知类型标识符 */
    EX_ASDU_COT_UNKNOW_COT,         /**< 未知传送原因 */
    EX_ASDU_COT_UNKNOW_CAA          /**< 未知公共地址 */
};  






#ifdef __cplusplus
}
#endif
#endif
