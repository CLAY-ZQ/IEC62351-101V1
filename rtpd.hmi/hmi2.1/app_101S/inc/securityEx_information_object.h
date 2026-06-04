/*
 * @Author: clay
 * @Date: 2026-02-14 09:37:26
 * @LastEditors: clay
 * @LastEditTime: 2026-02-14 09:59:27
 * @FilePath: \IEC101_IEC62351-2025年10月20日174656\rtpd.hmi\hmi2.1\app_101S\inc\securityEx_information_object.h
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef _SECURITY_INFORMATION_OBJECT_H
#define _SECURITY_INFORMATION_OBJECT_H

#include "security_ex_asdu.h"
#include "Iframe.h"

#define     PROTOCOL_TYPE_IEC101        1
#define     PROTOCOL_TYPE_IEC104        2



typedef struct sSecurityExInformationObject *SecurityExInformationObject;

/**
 * @brief   安全扩展asdu类型标识符定义
 */
enum eSecurityEx_TypeID {
    S_CH_NA_1 = 81,         /**< 认证挑战 */
    S_RP_NA_1 = 82,         /**< 认证回复 */
    S_AR_NA_1 = 83,         /**< 主动模式认证请求 */        
    S_KR_NA_1 = 84,         /**< 会话密钥状态请求 */
    S_KS_NA_1 = 85,         /**< 会话密钥状态 */
    S_KC_NA_1 = 86,         /**< 会话密钥变更 */
    S_ER_NA_1  = 87,        /**< 认证错误 */
    S_UC_NA_1 = 88,         /**< 用户证书 */
    S_US_NA_1 = 90,         /**< 用户状态变更 */
    S_IT_TC_1 = 41,         /**< 包含时间标记安全统计的集成总计 */
};

/**
 * @brief   安全扩展asdu信息体对象虚函数表
 */
typedef int (*EncodeFunction)(SecurityExInformationObject self, Frame frame, struct sSecurityApplicationParameter *applicationParameter);
typedef void (*destoryFunction)(SecurityExInformationObject self);

struct sSecurityEx_InformationObjectVFT {
    EncodeFunction encodeFunction;
    destoryFunction destoryFunction;
};

/**
 * @brief   安全扩展asdu信息体对象编码
 */
int SecurityEx_InformationObject_encode(SecurityExInformationObject self, Frame frame, struct sSecurityApplicationParameter *applicationParameter);

/**
 * @brief   安全扩展asdu信息体独享销毁
 */
void SecurityEx_informationObject_destory(SecurityExInformationObject self);

/**
 * @brief   获取安全扩展asdu信息体类型标识符
 */
enum eSecurityEx_TypeID SecurityEx_informationObject_getTypeID(SecurityExInformationObject self);






















#endif