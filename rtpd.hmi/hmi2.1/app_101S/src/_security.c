/*
 * @Author: clay
 * @Date: 2025-07-28 14:31:50
 * @LastEditors: clay
 * @LastEditTime: 2026-06-23 17:37:45
 * @FilePath: \IEC101_IEC62351-2026年6月4日121934\rtpd.hmi\hmi2.1\app_101S\src\_security.c
 * @Description: 
 * 
 * Copyright (c) 2025 by ${git_name_email}, All Rights Reserved. 
 */
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>  // 包含atoi函数（字符串转整数）
#include <assert.h>
#include <termios.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <net/if.h>
#include <math.h>
#include <stdarg.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <string.h>

#include "TypeDefine.h"
#include "FuncNorm.h"
#include "FuncClock.h"
#include "FuncTcp.h"
#include "HMISub.h"
#include "WaveExtern.h"
#include "EventExtern.h"
#include "SRAMManager.h"
#include "ModDataManage_60870.h"
#include "ModProtocal_101S.h"
#include "log.h"
#include "timer.h"

#include <openssl/ssl.h>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/aes.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <openssl/sha.h>
#include <openssl/dsa.h>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <openssl/bn.h>  // 需包含BIGNUM头文件
#include "_security.h"

Uint32  CSQ = 0;    /*挑战序列号，全站唯一*/
Uint32  switch_csq = 0;

/*挑战消息默认属性*/
struct challenge_msg_attr  CHALLENGE_MSG_DEF_ATTR = {
    .CSQ_sizeof = 4,
    .USR_sizeof = 2,
    .HAL_sizeof = 1,
    .RSC_sizeof = 1,
    .CLN_sizeof = 2
};

/*应答消息默认属性*/
struct reply_msg_attr REPLY_MSG_DEF_ATTR = {
    .CSQ_sizeof = 4,
    .USR_sizeof = 2,
    .HLN_sizeof = 2
};

/*侵略模式消息属性*/
struct amr_msg_attr AR_MSG_ATTR = {
    .CSQ_sizeof = 4,
    .USR_sizeof = 2
};


/*密钥状态消息默认属性*/
struct ks_msg_attr KEY_STATUS_MSG_DEF_ATTR = {
    .KSQ_sizeof = 4,
    .USR_sizeof = 2,
    .KWA_sizeof = 1,
    .KST_sizeof = 1,
    .MAL_sizeof = 1,
    .KCL_sizeof = 2
};

/*密钥变更消息默认属性*/
struct kc_msg_attr KEY_CHANGE_MSG_DEF_ATTR = {
    .KSQ_sizeof = 4,
    .USR_sizeof = 2,
    .WKL_sizeof = 2
};

/*扩展ASDU字段属性*/
struct asdu_ex_attr ASDU_EX_DEF_ATTR = {
    /* data */
    .TI_sizeof = 1,
    .VSQ_sizeof = 1,
    .COT_sizeof = 2,
    .CA_sizeof = 2,
    .ASC_sizeof = 1
};

/*错误消息默认属性*/
struct error_msg_attr ERR_MSG_ATTR = {
    .KSQ_sizeof = 4,
    .USR_sizeof = 2,
    .AID_sizeof = 2,
    .ERR_sizeof = 1,
    .EMT_sizeof = 7,
    .ELN_sizeof = 2
};

struct error_msg ERR_MSG_DEF[] = {
    {.errcode = 0, .errtext = "NOT USED"},
    {.errcode = 1, .errtext = "AUTHENTICATION FAILED"},                                                 /**< 认证失败 */
    {.errcode = 2, .errtext = "UNEXPECTED RESPONSE"},                                                   /**< 预期之外的回复 */
    {.errcode = 3, .errtext = "NO RESPONSE"},                                                           /**< 无回复 */
    {.errcode = 4, .errtext = "AGGRESSIVE MODE IS NOT ALLOWED"},                                        /**< 不允许使用侵略模式 */
    {.errcode = 5, .errtext = "THE MAC ALGORITHM IS NOT ALLOWED"},                                      /**< 不允许使用MAC算法 */
    {.errcode = 6, .errtext = "THE KEY ENCAPSULATION ALGORITHM IS NOT ALLOWED"},                        /**< 密钥封装算法不被允许 */
    {.errcode = 7, .errtext = "AUTHORIZATION FAILED"},                                                  /**< 授权失败 */
    {.errcode = 8, .errtext = "THE METHOD FOR UPDATING KEY CHANGES IS NOT ALLOWED"},                    /**< 更新密钥变更方法不被允许 */
    {.errcode = 9, .errtext = "INVALID SIGNATURE"},                                                     /**< 无效签名 */
    {.errcode = 10, .errtext = "INVALID AUTHENTICATION DATA"},                                          /**< 无效认证数据 */
    {.errcode = 11, .errtext = "UNKNOWN USER"}                                                          /**< 未知用户 */ 
};

/*ASDU分段控制状态机状态*/
enum {IDLE, ASSEMBLY};


typedef int (*senderHook_fn)(void *CTX, OBJ_ASDU_60870 *asdu);



#if 0
/************************* 会话密钥更新状态机  *******************/
static struct state idleState, updateWaitState;

static struct state idleState = {  /*空闲状态*/
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition[]) {
        {.eventType = EV_SESSION_KEY_STATUS_REQ, .condition = NULL, .guard = NULL, .action = NULL, .nextState = &updateWaitState}  
    },
    .numTransitions = 1,
    .data = NULL,
    .entryAction = NULL,
    .exitAction = NULL
};

static struct state updateWaitState = {  /*等待更新状态*/
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition[]) {
        {.eventType = EV_SESSION_KEY_UPDATE, .condition = NULL, .guard = NULL, .action = NULL, .nextState = &idleState},    
        {.eventType = EV_SESSION_UPDATE_TIMEOUT, .condition = NULL, .guard = NULL, .action = NULL, .nextState = &idleState}      
    },
    .numTransitions = 2,
    .data = NULL,
    .entryAction = NULL,
    .exitAction = NULL
};

static void sessionKeyUpdateStateMachine_schedule(void *ctx);        //会话密钥更新状态机调度函数

#endif

struct security {           
    Uint8                     is_active;                                                              /**< 安全组件激活状态 */
    Uint8                     flag_init;                                                              /**< 初始化标志，=0x55(初始化未完成) =0xaa(初始化完成) */
    Uint16                    caa_rxed;                                                               /** 主站公共地址 */
    Uint8                     origi_addr;                                                             /**< 源地址 */
    Uint8                     session_key_valid;                                                      /**< 会话密钥是否有效 */
    time_t                    session_updated_timestamp;                                             /**< 会话密钥更新时间戳 */
    Uint8                     session_updateing;                                                      /**< 会话密钥更新中标志 */                
    Uint32                    peer_csq;                                                               /**< 控制站挑战序列号 */
    Uint32                    perr_usr;                                                               /**< 控制站用户号*/
    Uint32                    ar_csq;                                                                 /**< 侵略认证CSQ */
    Uint32                    reply_cnt;                                                              /**< 回复消息计数器 */
    Uint8                     perr_hmac_algo;                                                         /**< 控制站HMAC算法 */
    Uint16                    key_status;                                                             /**< 会话密钥状态 */
    Uint16                    snd_err_cnt;                                                            /**< 发送错误消息计数器 */
    Uint16                    rcv_err_cnt;                                                            /**< 接收错误消息计数器 */
    struct error_msg          err_msg;                                                                /**< 错误消息 */
    Uint16                    aid;                                                                    /**< 关联AID */
    Uint8                     work_state;                                                             /**< 安全组件工作状态 */
    Uint16                    usr;                                                                    /**< 用户号 */
    Uint16                    kr_usr;                                                                 /**< 会话密钥状态请求的用户 */
    Uint16                    rsc;                                                                    /**< 挑战原因码*/                                                   /**< 更新密钥长度 */
    Uint8                     C_session_key[PRIVATE_KEY_LEN];                                         /**< 控制方向会话密钥 */
    Uint8                     M_session_key[PRIVATE_KEY_LEN];                                         /**< 监视方向会话密钥 */
    Uint16                    session_Key_len;                                                        /**< 会话密钥长度 */
    Uint8                     update_key_aes[256];                                                     /**< AES更新密钥 */
    Uint16                    update_key_len;                                                         /**< 更新密钥长度,bit位 */
    Uint32                    snd_cnt_amr;                                                            /**< 主动认证请求发送计数器 */
    Uint32                    ks_ksq;                                                                 /**< 密钥改变序列号 */
    struct asdu_ex            last_kc_msg;                                                            /**< 上一次收到的密钥变更消息 */
    // struct asdu_ex            rxed_ex_asdu;                                                           /**< 接收到的扩展ASDU */
    APP_60870                 *app;                                                                   
    Uint8                     cur_status;                                                             /**< ASDU分段控制状态机状态 */
    Uint8                     asn;                                                                    /**< 分段控制序号 */
    Uint8                     rx_asdu_valid;                                                          /**< 接收到的ASDU有效标志 */
    struct ASDU_BUFF          asduBuff;                                                             /**< ASDU缓冲区 */
    OBJ_ASDU_60870            recvOneASDU;                                                          /**< 接收到一个asdu */
    Uint8                     criticalAsduNum;                                                      /**< 配置的关键ASDU数量 */
    OBJ_ASDU_60870            rx_key_asdu;                                                          /**< 控制器发送的关键ASDU */
    OBJ_ASDU_60870            tx_key_asdu;                                                          /**< 响应器发送的关键asdu */
    Uint8                     key_asdu_valid;                                                        /**< 待认证关键ASDU有效标志 */
    Uint8                     sendKeyasduWaitReply;                                                  /**< 发送了关键asdu,等待应答标志 */
    OBJ_ASDU_60870            non_key_asdu;                                                           /**< 非关键建ASDU */
    Uint8                     non_key_asdu_valid;                                                     /**< 非关键ASDU有效标志 */
    Uint8                     tx_challenge_msg[256];                                                  /**< 完整的挑战消息 */
    Uint16                    tx_challenge_msg_len;                                                   /**< 被挑战ASDU长度 */
    Uint8                     rx_challenge_msg[256];                                                  /**< 接受到的挑战消息 */
    Uint16                    rx_challenge_msg_len;                                                   /**< 接收到的挑战消息长度 */
    Uint8                     rx_aggression_msg[256];                                                 /**< 收到侵略请求消息 */
    Uint16                    rx_aggression_msg_len;                                                  
    Uint32                    AR_req_cnt;                                                           /**< 侵略模式请求消息计数器 */
    Uint8                     AR_mode_activete;                                                       /**< 侵略模式激活 */
    Uint8                     challengeSM_status;                                                     /**< 挑战者状态机状态 */
    Uint8                     reply_timer_startup;                                                    /**< 回复定时器启动 */
    Uint32                    reply_timer_interval;                                                   /**< 回复超时间隔,=回复超时时间/TIMER_TICK */
    UINT8                     reply_timerout_flag;                                                    /**< 回复超时标志 */
    Uint32                    session_key_update_interval;                                            /**< 会话密钥超时更新间隔 */
    time_t                    next_time_session_key_expri;                                            /**< 会话密钥过期时间戳 */
    Uint8                     session_key_update_startup;                                             /**< 会话密钥更改计数器启动标志 */
    Uint8                     session_key_expried;                                                    /**< 会话密钥过期标志 */
    Uint8                     session_key_overflow_changer;                                           /**< 超出USR预期会话密钥更改计数 */
    DSA                       *dsa_priv_key;
    DSA                       *dsa_pub_key;
    char                      pub_key_name[128];                                                     /**< DSA公钥文件名称 */
    char                      priv_key_name[128 ];                                                    /**< DSA私钥文件名称 */
    // Uint8                     mutualAuthBusy;                                                         /**< 互认证忙标志*/
    
    //状态机
    Uint8                     session_key_manage_FSMstatus;                                           /**< 会话密钥维护状态机状态 */
    Uint8                     challenge_reply_FSMstatus;                                              /**< 挑战应答状态机状态 */
    Uint8                     aggressive_mode_FSMstatus;                                              /**< 激进模式认证状态机状态 */
    
    // struct stateMachine       startM_session_key_manage;                                             /**< 会话密钥维护状态机 */
    // struct QueueTag           sessionKeyUpdateEventQueue;                                            /**< 会话密钥更新事件队列 */

    // struct stateMachine       startM_challenge_reply;                                                /**< 挑战应答状态机 */
    // struct stateMachine       startM_aggressive;                                                     /**< 主动认证状态机 */
    
    //安全统计

    /* 意外消息统计 */
    Uint32                    unexpectedMsgCnt;                                                       /**< 意外消息计数器 */
    Uint32                    lastUnexpectedMsgCnt;                                                   /**< 上一次意外消息计数器 */
    Uint8                     unexpectedMsgCntOver;

    // Uint32                    authorFailCnt;                                                          /**< 授权失败计数器 */
    
    /* 认证失败统计 */
    Uint32                    authenFailCnt;                                                          /**< 认证失败计数器 */
    Uint32                    lastAuthenFailCnt;                                                      /**< 上一次认证失败计数器 */
    Uint8                     authenFailCntOver;
    Uint32                    authenFailHis;                                                          /**< 认证失败历史计数 */

    /* 响应超时统计 */
    Uint32                    replyTimeoutCnt;                                                        /**< 响应超时计数器 */
    Uint32                    lastReplyTimeoutCnt;                                                    /**< 上一次响应超时计数器 */
    Uint8                     replyTimeoutCntOver;

    /* 因认证失败而更新密钥统计 */
    Uint32                    rekeyDueToAuthenFailCnt;                                                /**< 因认证失败而更新密钥计数器 */
    Uint32                    lastRekeyDueToAuthenFailCnt;                                            /**< 上一次因认证失败而更新密钥计数器 */
    UINT8                     rekeyDueToAuthenFailCntOver;
    Uint32                    rekeyDueToAuthenFailHis;                                                /**< 因认证失败而更新密钥历史计数 */
    
    /* 总消息发送统计 */
    Uint32                    totalMsgSendCnt;                                                        /**< 总消息发送计数器 */
    Uint32                    lastTotalMsgSendCnt;                                                    /**< 上一次总消息发送计数器 */
    Uint32                    lastTotalMsgSendCntOver;
    Uint32                    totalMsgSendHis;                                                        /**< 总消息发送历史计数 */

    /* 总消息接受统计 */
    Uint32                    totalMsgRecvCnt;                                                        /**< 总消息接受计数器 */
    Uint32                    lastTotalMsgRecvCnt;                                                    /**< 上一次总消息接受计数器 */
    Uint32                    lastTotalMsgRecvCntOver;
    Uint32                    totalMsgRecvHis;                                                        /**< 总消息接收历史计数 */

    /* 关键消息发送统计 */
    Uint32                    criticalMsgSendCnt;                                                     /**< 关键消息发送计数器 */
    Uint32                    lastCriticalMsgSendCnt;                                                /**< 上一次关键消息发送计数器 */
    Uint32                    lastCriticalMsgSendCntOver;
    Uint32                    criticalMsgSendHis;                                                     /**< 关键消息发送历史计数 */

    /* 关键消息接受统计 */
    Uint32                    criticalMsgRecvCnt;                                                     /**< 关键消息接受计数器 */
    Uint32                    lastCriticalMsgRecvCnt;                                                /**< 上一次关键消息接受计数器 */
    Uint32                    lastCriticalMsgRecvCntOver;
    Uint32                    criticalMsgRecvHis;                                                     /**< 关键消息接收历史计数 */

    /* 被丢弃消息统计 */
    Uint32                    discardedMsgCnt;                                                        /**< 被丢弃消息计数器 */
    Uint32                    lastDiscardedMsgCnt;                                                    /**< 上一次被丢弃消息计数器 */
    Uint8                     discardedMsgCntOver;
    Uint32                    discardedMsgHis;                                                        /**< 被丢弃消息历史计数 */

    /* 错误消息发送统计 */
    Uint32                    errorMsgSendCnt;                                                        /**< 错误消息发送计数器 */
    Uint32                    lastErrorMsgSendCnt;                                                    /**< 上一次错误消息发送计数器 */
    UINT8                     errorMsgSendCntOver;

    /* 错误消息接受统计 */
    Uint32                    errorMsgRecvCnt;                                                        /**< 错误消息接受计数器 */
    Uint32                    lastErrorMsgRecvCnt;                                                    /**< 上一次错误消息接受计数器 */
    Uint8                     errorMsgRecvCntOver;

    /* 认证通过统计 */
    Uint32                    authenMsgPassCnt;                                                       /**< 认证通过计数器 */
    Uint32                    lastAuthenMsgPassCnt;                                                    /**< 上一次认证通过计数器 */
    Uint8                     authenMsgPassCntOver;
    Uint32                    authenMsgPassHis;                                                       /**< 认证通过历史计数 */

    /* 会话密钥变更统计 */
    Uint32                    sessionKeyChangesCnt;                                                   /**< 会话密钥时候用计数器，仅在asdu83 */
    Uint32                    lastSessionKeyChangesCnt;                                                /**< 上一次会话密钥变更计数器 */
    Uint8                     sessionKeyChangesCntOver;
    Uint32                    sessionKeyChangesHis;                                                   /**< 会话密钥变更历史计数 */

    /* 会话密钥变更失败统计 */
    Uint32                    failSessionKeyChangesCnt;                                               /**< 会话密钥变更失败计数器 */
    Uint32                    lastFailSessionKeyChangesCnt;                                            /**< 上一次会话密钥变更失败计数器 */
    Uint8                     failSessionKeyChangesCntOver;


    UINT8                     sessionKeyUpdateCnt;                                                     /**< 会话密钥变更计数器 */

    Uint32                    updateKeyChangesCnt;                                                    /**< 更新密钥变更计数器 */
    Uint32                    failUpdateKeyChangesCnt;                                                /**< 更新密钥变更失败计数器 */
    Uint32                    rekeyDueToRestartCnt;                                                   /**< 因重启而重置更新密钥计数器 */

    Uint8                     session_key_update_cnt;                                                /**< 会话密钥状态变更计数器 */

    slid_time_window_t        *slid_time_win;                                                         /** 时间滑动窗口 */
    time_t                    timestamp_resend;                                                    /**< 重发时间戳 */
    // time_t                    segment_frame_startTimestamp;                                        /**< 段开始时间戳 */
    // UINT8                     segment_frame_timeout;                                                 /**< 段超时时间 */
};

//哈希消息认证码算法
const char *HMAC_algorithm[] = {
    "HMAC-SHA-256_8BYTE",
    "HMAC-SHA-256_16BYTE",
    "AES-GMAC"
};

//密钥加密算法
const char *KWA_algorithm[] = {
    "AES-128",
    "AES-256"
};

//密钥变更算法
const char *KCM_algorithm[] = {
    "AES-128",
    "AES-256"
};

/*关键ASDU*/
// const Uint8 KEY_ASDU[] = {        
//     45,                     /**< 单点遥控命令 */
//     46,                     /**< 双点遥控命令 */ 
//     48,                     /**< 设定值命令-标度化值 */
//     50,                     /**< 设定值命令-短浮点数 */
//     103,                    /**< 时钟同步命令 */
//     104,                    /**< 测试命令 */
//     105,                    /**< 复位进程命令 */
//     107                     /**< 带时标的测试命令 */
// };

static Uint8 KEY_ASDU[64];

/*安全扩展ASDU*/
const Uint8 EX_ASDU[] = {
    81,                     /**<认证挑战  */
    82,                     /**<认证应答 */
    83,                     /**<侵略模式认证请求 */
    84,                     /**<会话密钥状态请求 */
    85,                     /**<会话密钥状态 */
    86,                     /**<会话密钥变更 */
    87                      /**<认证错误 */
};


/**
 * @brief   检查是否是关键ASDU
 */
static int SecurityEX_is_key_asdu(security_t *dp, Uint8 type);

/**
 * @brief   检查是否是安全扩展ASDU
 */
static int SecurityEX_is_ex_asdu(Uint8 type);

/**
 * @brief   标准协议中ASDU类型映射出单个信息体对象长度
 */
static int SecurityEX_asduType_map_len(Uint8 type);

// /**
//  * @brief   错误码处理
//  */
// static void SecurityEX_err_action(security_t *dp, enum ASDU_PROC_ERR errcode);

/**
 * @brief   安全组件复位
 */
static int SecurityEX_reset(security_t *dp);

/**
 * @brief   解析CP56Time2a
 */
static int parse_cp56time2a(const Uint8 *data, CP56Time *time);

/**
 * @brief   添加安全统计信息
 */
static void SecurityEX_stati_info_add(security_t *dp, Uint16 IOA, Uint16 AID, Uint32 counter);

/**
 * @brief   获取安全统计信息
 */
static SecurityStatInfo SecurityEX_stati_info_get(security_t *dp);

/**
 * @brief   分段发送asdu
 * @param   安全组件
 * @param   扩展asdu
 * @param   设备地址
 */
static void SecurityEX_send_asdu(security_t *dp, struct asdu_ex *asdu);   
/**
 * @brief   分段接收asdu
 * @param   安全组件
 * @param   收到的asdu
 * @param   分段asdu接收状态机状态
 */
static int SecurityEX_recv_asdu(security_t *dp, OBJ_ASDU_60870 *asdu, Uint8 status);         

/**
 * @brief 组装asdu
 */
static void SecurityEX_assembly_asdu(security_t *dp, struct asdu_ex *asdu);

/**
 * @brief 比较两个asdu是不是完全相同，如果相同返回1，不是返回0
 */
static int SecurityEX_asdu_same(OBJ_ASDU_60870 *asdu1, OBJ_ASDU_60870 *asdu2);

/**
 * @brief   检查seq是否有序
 */
static int SecurityEX_asdu_seq_is_order(Uint8 last_seq, Uint8 cur_seq);

/**
 * @brief 检查asdu的DUI字段是否和第一个段匹配，如果匹配则返回1，否则返回0
 */
static int SecurityEX_DUI_match(security_t *dp, OBJ_ASDU_60870 *asdu);

/**
 * @brief   解析定值关键asdu 【45,45,100, ...】
 */
static Uint8 SecurityEX_parseCriticalASDU(char *criticalAsdu, Uint8 *output);

/**
 * @brief   报告安全统计
 */
static void SecurityEX_reportSecuriryStatistics(security_t *dp, Uint8 sq, Uint16 devaddr);

/**
 * @brief   认证统计处理器
 */
static void SecurityEX_AuthStataHandler(security_t *dp);


/**
 * @brief   会话密钥状态请求超阈值告警处理器
 */
static void SecurityEX_sessionkeyReqAlarmHandler(security_t *dp);


/**
 * @brief   定时器超时回调
 */
void SecurityEX_TimerHandle(security_t *dp);

/**
 * @brief   运行状态机
 */
void SecurityEX_smRun(void *args);


/**
 * @brief   构造认证挑战消息
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 * @param   扩展ASDU
 */
static int makeASDU81_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);

/**
 * @brief   构造认证应答消息
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 * @param   扩展ASDU
 * @param   HMAC算法
 */
static int makeASDU82_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu, Uint8 hmacAlgo);

/**
 * @brief   侵略模式认证
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 * @param   扩展ASDU
 */
static int makeASDU83_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asduEX, OBJ_ASDU_60870 *asdu);

/**
 * @brief   构造会话密钥状态请求
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 * @param   扩展ASDU
 */
static int makeASDU84_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);

/**
 * @brief   构造密钥状态应答
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 * @param   扩展ASDU
 */
static int makeASDU85_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);


/*构造认证错误*/
static int makeASDU87_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);

/**
 * @brief   构造安全统计报告
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 */
static int makeASDU41_security_ex(security_t *dp, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);

/**
 * @brief   构造安全统计报告
 * @param   安全组件对象实例
 * @param   可变结构限定词
 * @param   传送原因
 * @param   公共地址
 */
static int makeASDU41_security_ex_2(security_t *dp, uint8_t vsq, Uint8 cot, OBJ_ASDU_60870 *asdu, SecurityStatInfo *info);


/**
 * @brief   处理认证挑战请求
 * @param   安全组件对象实例
 * @param   扩展ASDU
 * @return  认证挑战消息处理完成返回0，失败返回-1
 */
static int procAsdu81_62351(security_t *dp, struct asdu_ex *asdu);

/**
 * @brief   处理认证应答消息
 * @param   安全组件对象实例
 * @param   扩展ASDU
 * @return  应答消息验证成功返回1，验证失败0，其他返回-1
 */
static int procAsdu82_62351(security_t *dp, struct asdu_ex *asdu);
/**
 * @brief   处理侵略模式认证请求
 * 
 */
static int procAsdu83_62351(security_t *dp, struct asdu_ex *asdu);
/**
 * @brief   处理会话密钥状态请求
 */
static int procAsdu84_62351(security_t *dp, struct asdu_ex *asdu);
/**
 
 * @brief   处理会话密钥变更请求
 */
static int procAsdu86_62351(security_t *dp, struct asdu_ex *asdu);
/**
 * @brief   处理认证错误
 */
static void procAsdu87_62351(security_t *dp, struct asdu_ex *asdu);

/**
 * @brief   会话密钥维护有限状态机
 */

static void sessionKeyFSM(security_t *dp, OBJ_ASDU_60870 *recvAsdu, Event ev);

/**
 * @brief   挑战-应答有限状态机
 */
static void challengeReplyFSM(security_t *dp, Event ev);

/**
 * @brief   激进模式认证有限状态机
 */
static void aggressiveModeAuthFSM(security_t *dp, OBJ_ASDU_60870 *recvAsdu, Event ev);

/**
 * @brief   生成DSA
 */
static DSA* generate_dsa_keys(void);

/**
 * @brief   写入DSA密钥对到本地文件中
 */
static void dsa_write_pem(DSA *dsa, char *pubkeyName, char *privkeyName, Uint8 sq);

static void handle_errors();

/**
 * @brief   加载dsa公钥
 */
DSA* load_dsa_public_key(const char* filename);

/**
 * @brief   加载dsa私钥
 */
DSA* load_dsa_private_key(const char* filename);

/**
 * @brief   AES-GMAC算法初始化向量计算
 */
int aes_gmac_IV(uint8_t addr, uint16_t usr, uint32_t ksq, uint32_t csq, uint8_t *iv);

// int securityEX_setReplyTimoutCallback(void *self)
// {
//     security_t *dp = (security_t *)self;
//     log_trace("auth_reply_timeout [%d]", dp->app->p_data->auth_reply_timeout);
//     // SETTING *pset = getSettingInfoByName("B01.Data60870_101.auth_reply_timeout");
//     // if (pset)
//     // {
//     //     /* code */
//     //     VALUE *val = getDeviceSettingValue(pset->grp, pset->section, pset->inf);
//     //     if(val)
//     //     {
//     //         dp->app->p_data->auth_reply_timeout = (UINT16)val->value.f_value;
//     //         log_trace("new set [%d]", dp->app->p_data->auth_reply_timeout);
//     //     }
//     // }
// }

static sq = 0;
security_t* security_new(APP_60870 *app)
{   
    MOD_PROTOCAL_101S *mod_101s = (MOD_PROTOCAL_101S *)((char *)app - offsetof(MOD_PROTOCAL_101S, layer_app));
    log_trace("mod_101s startAddress: 0x%x, layer_app startAddress: 0x%x", mod_101s, &mod_101s->layer_app);

    security_t *dp = (security_t *)calloc(1, sizeof(security_t));
    int i;
    sq ++;
    if (NULL != dp)
    {
        /*定义阈值统计计数器输出信号*/
        defineSignalOut((Component*)mod_101s, (void*)&(dp->unexpectedMsgCnt),"UnexpectedMessages type=lu ");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->authenFailCnt),"AuthenticationFailures type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->replyTimeoutCnt),"ReplyTimeouts type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->rekeyDueToAuthenFailCnt),"RekeysDuetoAuthenticationFailure type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->totalMsgSendCnt),"TotalMessagesSent type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->totalMsgRecvCnt),"TotalMessagesReceived type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->criticalMsgSendCnt),"CriticalMessagesSent type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->criticalMsgRecvCnt),"CriticalMessagesReceived type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->discardedMsgCnt),"DiscardedMessages type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->errorMsgSendCnt),"ErrorMessagesSent type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->errorMsgRecvCnt),"ErrorMessagesRxed type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->authenMsgPassCnt),"SuccessfulAuthentications type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->sessionKeyChangesCnt),"SessionKeyChanges type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->failSessionKeyChangesCnt),"FailedSessionKeyChanges type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->sessionKeyUpdateCnt),"sessionKeyUpdate type=lu");
        defineSignalOut((Component*)mod_101s, (void*)&(dp->session_key_update_cnt),"SessionKeyStatusCnt type=lu");
    }
    return (void *)dp;
}

uint16_t TMR_callback ( TMR_handle_t handle, void* pvCtx )
{
    security_t *dp = (security_t *)pvCtx;
    SecurityEX_TimerHandle(dp);
    return 0;
}


/**
 * @brief   重发送定时器回调函数
 */
// uint16_t TMR_resend_callback ( TMR_handle_t handle, void* pvCtx )
// {
//     security_t *dp = (security_t *)pvCtx;

//     /* 处理回复超时事件 */
//     if(dp->replyTimeoutCnt <= dp->app->p_data->reply_timeout_threshold)   //回复超时计数器不超过阈值
//     {
//         dp->replyTimeoutCnt++;
//         writeOutVarVal((void*)&dp->replyTimeoutCnt);

//         if(dp->sendKeyasduWaitReply == 1)
//         {
//             log_trace("resend critical asdu");
//             pushAsduToSendQueue_60870(&dp->tx_key_asdu, &dp->app->queue_asdu);    /*重发关键asdu*/
//         }
//     }
//     else
//     {
//         log_trace("The number of response timeouts exceeds the threshold.");

//         dp->timestamp_resend = 0;

//         dp->sendKeyasduWaitReply = 0;
//         dp->key_asdu_valid = 0;
        
//         dp->reply_timer_startup = 0;    //停止回复超时定时器
//         dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔

//         dp->replyTimeoutCnt = 0;
//         writeOutVarVal((void*)&dp->replyTimeoutCnt);

//         dp->session_key_valid = 0;  //设置会话密钥无效
//         dp->key_status = KS_KST_COMM_FAIL;
//     }
// }


extern int security_init(APP_60870 *app)
{
    security_t *dp = (security_t *)app->security_ex;
    assert(NULL != dp);

    dp->usr = app->p_data->userID;
    security_reset(dp);
    memcpy(dp->priv_key_name, "TMWTestAuthorityDsa2048PrvKey.pem", sizeof("TMWTestAuthorityDsa2048PrvKey.pem"));
    memcpy(dp->pub_key_name, "TMWTestAuthorityDsa2048PubKey.pem", sizeof("TMWTestAuthorityDsa2048PubKey.pem"));

    dp->dsa_priv_key = load_dsa_private_key("TMWTestAuthorityDsa2048PrvKey.pem");
    dp->dsa_pub_key = load_dsa_public_key("TMWTestAuthorityDsa2048PubKey.pem");
    if (dp->dsa_priv_key && dp->dsa_pub_key ) {
        printf("成功加载DSA1024密钥对\n");
    }
    else
    {
        log_trace("load DSA1024 fail");
    }
    dp->app = app;    //应用层对象句柄
    dp->session_key_update_interval = (dp->app->p_data->session_key_validity_period * 1000) / TIMER_TICK;
    dp->criticalAsduNum = SecurityEX_parseCriticalASDU(dp->app->p_data->Critical_ASDU, KEY_ASDU);   //解析关键asdu配置

    //定时器
    TMR_Init();

    dp->session_key_expried = 1;    //初始化设置会话密钥过期
    dp->slid_time_win = slid_tw_create(32);

    int i;
    for ( i = 0; i < dp->criticalAsduNum; i++)
    {
        printf("%02d ", KEY_ASDU[i]);
    }
    printf("\t\n");

    log_trace("KWA_algo = %d", app->p_data->KWA_algo);
    SecurityEX_readUpdatekey(app->security_ex, "./updatekey", app->p_data->KWA_algo);
    SecurityEX_set_asdu_header_parameter(app->str_asdu.len_cot, app->str_asdu.len_com_addr); 


    TMR_SetTimer(100, 1, TMR_callback, dp);
    // newThread(0,99, SecurityEX_TimerHandle, dp);
}

void SecurityEX_set_asdu_header_parameter(Uint8 cotSizeof, Uint8 caaSizeof)
{   
    ASDU_EX_DEF_ATTR.COT_sizeof = cotSizeof;
    ASDU_EX_DEF_ATTR.CA_sizeof = caaSizeof;
}

void SecurityEX_set_session_Key_invalid(void *self, enum eSessionKeyInvalidCondition condition)
{
    security_t *dp = (security_t *)self;

    switch (condition)
    {
    case SESSION_KEY_INVALID_STATION_REINIT: dp->key_status = KS_KST_NOT_INIT;  break;
    case SESSION_KEY_INVALID_STATION_DISCONN: dp->key_status = KS_KST_COMM_FAIL; break;
    case SESSION_KEY_INVALID_SESSION_KEY_CHANGE_TIMEOUT: dp->key_status = KS_KST_NOT_INIT; break;
    case SESSION_KEY_INVALID_SESSION_KEY_CHANGE_EXCEED: dp->key_status = KS_KST_NOT_INIT; break;
    default:
        break;
    }
}

void security_reset(security_t *dp)
{
    dp->flag_init = 0x55;
    SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_STATION_REINIT);
    dp->ks_ksq = 0;                                                         /**< 密钥改变序列号 */       
    dp->AR_req_cnt = 0;                                                   /**< 侵略模式应答计数器 */     
    dp->criticalAsduNum = 0;
    dp->session_key_manage_FSMstatus = SESSION_KEY_IDLE;
    dp->challenge_reply_FSMstatus = CN_RP_IDLE;
    dp->aggressive_mode_FSMstatus = AGGRESSIVE_MODE_IDLE;
}

static void print_hex(const char* prefix, const char *buffer, const Uint16 len)
{
    if((prefix == NULL) || (buffer == NULL) || (len == 0)) return;

    printf("%s ", prefix);
    int i;
    for ( i = 0; i < len; i++)
    {
        if((i % 16) == 0) printf("\t\n");
        printf("%02x ", buffer[i]);
        if(((i+1) % 4) == 0) printf(" ");
    }
    printf("\t\n");
}

static Uint32 getUINT32FromUINT8Buff(Uint8 *buff,int len)
{
    int i;
    Uint32 val=0;

    for(i=0; i<len; i++)
    {
        val += (buff[i] << (i<<3));
    }
    return val;
}

 
int Security_handle(security_t *dp, OBJ_ASDU_60870 *recvAsdu, QUEUE_ASDU_60870 *sendAsdu, Uint8 flag_init)
{
    struct asdu_ex asduEX;      //扩展ASDU
    Uint8 pos = 0;
    int i;
    int RET = RET_SELF_PROCESS;

    log_trace("[ +++ RX ] typeID: %d  vsq: %d", recvAsdu->type, recvAsdu->vsq);
    print_hex("",&recvAsdu->val[0], recvAsdu->len - 2);  

    //增加接收ASDU计数器
    SecurityEX_incTotalRecvedAsdu(dp);

    // Uint8 offset = ASDU_EX_DEF_ATTR.COT_sizeof;
    // Uint32 devaddr = getUINT32FromUINT8Buff(&recvAsdu->val[offset], ASDU_EX_DEF_ATTR.CA_sizeof);    

    dp->recvOneASDU = *recvAsdu;
    dp->origi_addr = 0;
    
    //检查是否是关键ASDU
    if (SecurityEX_is_key_asdu(dp, recvAsdu->type) == 1)
    {
        //检查是否是ASDU104,因为只有asdu104才能发起挑战
        if(recvAsdu->type != ASDU_TYPE_60870_TEST)
        {   
            dp->discardedMsgCnt ++;         //丢弃消息
            writeOutVarVal((void *)&dp->discardedMsgCnt);
            RET = RET_SELF_PROCESS; goto __EXIT;
        }

        UINT16 len = dp->app->str_asdu.len_com_addr;
        UINT16 pt = dp->app->str_asdu.pt_com_addr;
        UINT16 caa = getUINT32FromUINT8Buff(&(recvAsdu->val[pt]), len);
        
        if (caa != dp->app->addr_device)
        {
            RET = RET_BASE_PROTO_PROCESS; goto __EXIT;
        }

        len = dp->app->str_asdu.len_msg_addr;
        pt = dp->app->str_asdu.pt_msg;
        UINT16 infomationAddr = getUINT32FromUINT8Buff(&(recvAsdu->val[pt]), len);
        
        if(((recvAsdu->type == ASDU_TYPE_60870_TIME_SYNC) || (recvAsdu->type == ASDU_TYPE_60870_TEST)) && (infomationAddr != 0x00))
        {
            RET = RET_BASE_PROTO_PROCESS; goto __EXIT;
        }

        len = dp->app->str_asdu.len_cot;
        pt = dp->app->str_asdu.pt_cot;
        dp->origi_addr = (getUINT32FromUINT8Buff(&(recvAsdu->val[pt]), len) >> 8) & 0xff;
        
        Event ev;
        ev.type = EV_RECV_KEY_ASDU;
        if ((dp->AR_mode_activete == 1) || (dp->recvOneASDU.type == S_AR_NA_1))
        {
            aggressiveModeAuthFSM(dp, recvAsdu, ev);
        }
        else
        {
            if(dp->key_status == KS_KST_OK)
            {
                challengeReplyFSM(dp, ev);  //必须会话密钥状态是OK,才可以发送挑战
            }  
            else
            {
                log_trace("key_status is not OK");
                dp->discardedMsgCnt ++;         //丢弃消息
                writeOutVarVal((void *)&dp->discardedMsgCnt);   
                RET = RET_SELF_PROCESS; goto __EXIT;
            }  
        }
    }
    else
    {
        /*不是关键asdu,在检查是否是扩展asdu*/
        if (SecurityEX_is_ex_asdu(recvAsdu->type) == 1)
        {   
            /*是扩展asdu*/
            switch (recvAsdu->type)
            {
            case S_CH_NA_1:     /*挑战消息*/
            case S_RP_NA_1:     /*应答消息*/
            {
                // if(recvAsdu->type == S_CH_NA_1)
                // {
                //     /*保存挑战消息*/
                //     log_trace("save challenge msg");
                //     dp->rx_challenge_msg_len = 0;
                //     memcpy(dp->rx_challenge_msg, &recvAsdu->type, recvAsdu->len);
                //     dp->rx_challenge_msg_len = recvAsdu->len;
                // }
                Event ev;
                if (recvAsdu->type == S_RP_NA_1)
                {
                    /* 收到应答 */
                    ev.type = EV_RECV_RP_REPORT;
                }
                if (recvAsdu->type == S_CH_NA_1)
                {
                    /* 收到挑战 */
                    ev.type = EV_RECV_CH_REPORT;
                }
                challengeReplyFSM(dp, ev);
                log_trace("dp->key_asdu_valid[%d]", dp->key_asdu_valid);
                if ((dp->key_asdu_valid == 1) && (dp->rx_asdu_valid == 1) && (recvAsdu->type == S_RP_NA_1))
                {   
                    /*发送关键ASDU*/
                    dp->reply_timer_startup = 1;    //启动回复定时器，发送关键asdu，等待挑战
                    dp->reply_timer_interval = 0;  
                    // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔 

                    // dp->key_asdu_valid = 0;
                    dp->sendKeyasduWaitReply = 1;   //等待控制站发送挑战消息
                    // TMR_SetTimer(dp->app->p_data->auth_reply_timeout, 0, TMR_resend_callback, dp);      //单次定时器
                    RET = RET_CHALLENGE_AUTU_PASS;
                }
                break;
            }
            case S_AR_NA_1: //侵略认证请求
            {
                log_trace("process S_AR_NA_1 (83). AR_mode_activete[%d]", dp->AR_mode_activete);
                if ((dp->AR_mode_activete != 1) || (dp->app->p_data->AR_mode_enable != 1) || (dp->session_key_expried == 1))
                {
                    /* 如果侵略模式没有激活，不处理侵略请求 */
                    log_trace("Aggression request not activated  OR Expected session key expiration");

                    dp->unexpectedMsgCnt ++;
                    writeOutVarVal((void*)&dp->unexpectedMsgCnt);

                    dp->discardedMsgCnt ++;
                    writeOutVarVal((void*)&dp->discardedMsgCnt);

                    RET = RET_DO_NOT_PROCESS;
                    break;
                }

                Event ev;
                ev.type = EV_RECV_AR_REPORT;
                dp->key_asdu_valid = 0;
                aggressiveModeAuthFSM(dp, recvAsdu, ev);

                if (dp->key_asdu_valid == 1)
                {
                    RET = RET_AR_AUTH_PASS;
                }
                else
                {
                    RET = RET_BASE_PROTO_PROCESS;
                }
                break;
            }
            case S_KR_NA_1:     //会话密钥状态请求
            case S_KC_NA_1:     //会话密钥状态更改
            {
                Event ev;
                if (recvAsdu->type == S_KR_NA_1)
                {
                    /* 会话密钥状态请求 */
                    ev.type = EV_SESSION_KEY_STATUS_REQ;
                }
                else
                {
                    /* 会话密钥更改 */
                    if((dp->session_key_valid != 0) && (dp->session_key_expried != 1))
                    {
                        SecurityEX_sessionkeyReqAlarmHandler(dp);       //会话密钥变更告警检查
                    }
                    ev.type = EV_SESSION_KEY_UPDATE;
                }
                sessionKeyFSM(dp, recvAsdu, ev);
                break;
            }
            case S_ER_NA_1: //ASDU87错误消息
            {
                Event ev;
                ev.type = EV_RECV_ER_REPORT;
                challengeReplyFSM(dp, ev);
                if(SecurityEX_recv_asdu(dp, &dp->recvOneASDU, dp->cur_status) == 1)   //分段接收
                {
                    SecurityEX_assembly_asdu(dp, &asduEX);  //组装
                    procAsdu87_62351(dp, &asduEX);
                }
                break;
            }
            default:
            {
                Uint16 pt_cot = dp->app->str_asdu.pt_cot;
                recvAsdu->val[pt_cot] = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_TYPE);       /*未知类型*/
                pushAsduToSendQueue_60870(recvAsdu, &dp->app->queue_asdu);
                break;
            }
            }
        }
        else
        {
            /*不是扩展asdu,交给标准规约处理*/
            log_trace("Non-critical ASDU");

            Event ev;
            ev.type = EV_RECV_NON_KEY_ASDU;
            dp->non_key_asdu = *recvAsdu;    //非关键asdu
            challengeReplyFSM(dp, ev);
            RET = (dp->non_key_asdu_valid == 1) ? RET_NON_CRITICAL_ASDU : RET_DO_NOT_PROCESS;
        }
    }

    SecurityEX_AuthStataHandler(dp);        //检查下统计量

__EXIT:
    log_trace("RET[%d]", RET);
    return RET;
}


OBJ_ASDU_60870* Security_GetChallengeASDU(void *self)
{
    security_t *dp = (security_t *)self;
    if (dp->key_asdu_valid == 1)
    {
        dp->criticalMsgSendCnt ++;          /*如果收到关键asdu，应该也是用关键asdu响应*/
        writeOutVarVal((void*)&dp->criticalMsgSendCnt);
        log_trace("criticalMsgSendCnt[%d]", dp->criticalMsgSendCnt);
        dp->key_asdu_valid = 0;

        return &dp->rx_key_asdu;
    }
    return NULL;
}

extern OBJ_ASDU_60870* Security_GetNonKeyASDU(void *self)
{
    security_t *dp = (security_t *)self;
    if (dp->non_key_asdu_valid == 1)
    {
        dp->non_key_asdu_valid = 0;
        return &dp->non_key_asdu;
    }
    return NULL;

}

void Security_SetUpdataKey(void *self, Uint8 *newkey, Uint8 type)
{
    security_t *dp = (security_t *)self;
    if (dp)
    {
        log_trace("newUpdataKey [%s]", newkey);
        switch (type)
        {
        case KWA_AES_128:
        {
            memcpy(dp->update_key_aes, newkey, 16 * 2); //密钥16字节
            dp->update_key_len = 16;   //字节数
            break;
        }
        case KWA_AES_256:
        {
            memcpy(dp->update_key_aes, newkey, 20 * 2); //密钥20字节
            dp->update_key_len = 32;   
            break;
        }
        default:
            log_trace("Unsupported algorithm");
            break;
        }
    }
}

int SecurityEX_readUpdatekey(void *self, const char *filename, uint8_t algo)
{
    if (filename == NULL)
    {
        /* code */
        log_trace("filename is null");
        return -1;
    }

    security_t *dp = (security_t *)self;

    // 打开文件
    log_trace("filename[%s]", filename);
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        perror("无法打开文件");
        return 1;
    }

    char buffer[512];
    char result[1024] = {0};  // 存储结果的缓冲区
    uint16_t len = 0;

    // 读取文件内容
    int i;
    while (fgets(buffer, 512, file) != NULL) {
        for (i = 0; buffer[i] != '\0'; i++) {
            if (buffer[i] != 0x20) {        /*仅处理空格*/
                printf("%c ", buffer[i]);
                result[len++] = buffer[i];
            }
        }
    }    
    log_trace("result[%s] len[%d]", result, len);

    memset(dp->update_key_aes, 0, 256);
    dp->update_key_len = 0;
    uint8_t _H, _L;
    switch (algo)
    {
    case KWA_AES_128:
    {
        if((len/2) != 16)
        {
            log_trace("key len fail");
            break;
        }
        for ( i = 0; i < (len/2); i++)
        {
            char temp[3] = {0};
            // 提取两个字符作为临时字符串
            strncpy(temp, result + i * 2, 2);
            // 转换为十六进制数值（strtol支持大小写字母）
            dp->update_key_aes[i] = (unsigned char)strtol(temp, NULL, 16);
        }
        dp->update_key_len = 16; 
        break;
    }
    case KWA_AES_256:
    {
        if((len/2) != 32)
        {
            log_trace("key len fail");
            break;
        }
        for ( i = 0; i < (len/2); i++)
        {
            char temp[3] = {0};
            // 提取两个字符作为临时字符串
            strncpy(temp, result + i * 2, 2);
            // 转换为十六进制数值（strtol支持大小写字母）
            dp->update_key_aes[i] = (unsigned char)strtol(temp, NULL, 16);
        }
        dp->update_key_len = 32;  
        break;
    }
    default:
        log_trace("unknow algo");
        break;
    }
    print_hex("updateKey", dp->update_key_aes, dp->update_key_len);
    // 关闭文件
    fclose(file);
    return 0;
}


int SecurityEX_getLastSndAasu(void *self, OBJ_ASDU_60870 *asdu)
{
    if((self == NULL) || (asdu == NULL))
        return -1;

    security_t *dp = (security_t *)self; 
    if ((SecurityEX_is_key_asdu(dp, asdu->type) == 1) && (asdu->type == dp->rx_key_asdu.type))
    {
        dp->tx_key_asdu = *asdu;
    }
    return 0;
}   

void SecurityEX_increaseSessionKeyChangesCnt(void *self)
{
    security_t *dp = (security_t *)self;

    dp->sessionKeyChangesCnt++;
    writeOutVarVal((void*)&dp->sessionKeyChangesCnt);

    if(dp->sessionKeyChangesCnt >= dp->app->p_data->update_session_key_threshold)
    {
        // dp->AR_mode_activete = 0;
        dp->session_key_valid = 0;  //设置会话密钥无效   
        SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_STATION_REINIT); 
    }
}

int SecurityEx_responseAsduSimple(void *self, Uint8 cot, Uint16 ca, OBJ_ASDU_60870 *asdu)
{
    security_t *dp = (security_t *)self;
    struct asdu_ex exASDU;
    asdu->val[0] = cot;

    if (dp->sessionKeyChangesCnt <= dp->app->p_data->update_session_key_threshold)
    {
        log_trace("send ASDU83 response COT[%d] CAA[%d]", cot, ca);
        makeASDU83_security_ex(dp, 1, ASDU_COT_60870_AUTH, ca, &exASDU, asdu);
        SecurityEX_send_asdu(dp, &exASDU);
    }
}

int SecurityEx_getARModeStatus(void *self)
{
    security_t *dp = (security_t *)self;
    return dp->AR_mode_activete;
}

void SecurityEX_connEvent(void *self)
{
    // return; //TEST
    
    security_t *dp = (security_t *)self;     
    // log_trace("reset session status, key_status[%d], flag_init[%d]", dp->key_status, dp->flag_init);

    if((dp->key_status != KS_KST_NOT_INIT))          // (dp->flag_init == 0xAA)
    {
        SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_STATION_DISCONN);
    }
    dp->session_key_valid = 0;
}

void SecurityEX_incTotalSendAsdu(void *self)
{
    if(self == NULL)
        return;

    security_t *dp = (security_t *)self;
    dp->totalMsgSendCnt++;
    writeOutVarVal((void*)&dp->totalMsgSendCnt);
}

void SecurityEX_incTotalRecvedAsdu(void *self)
{
    if(self == NULL)
        return;

    security_t *dp = (security_t *)self;
    dp->totalMsgRecvCnt++;
    writeOutVarVal((void*)&dp->totalMsgRecvCnt);
}


void SecurityEX_setTimestampResend(void *self, time_t ms)
{
    security_t *dp = (security_t *)self;

    if(dp->sendKeyasduWaitReply == 1)
    {
        log_trace("timestamp_resend = %ld", dp->timestamp_resend);

        // if(dp->timestamp_resend > 0)
        // {
            struct timeval tv;
            gettimeofday(&tv, NULL);
            time_t now = tv.tv_sec * 1000 + tv.tv_usec / 1000;
            time_t diff_time = now - dp->timestamp_resend;
            log_trace("diff_time = %ld", diff_time);
            
            // dp->reply_timer_startup = 1;    //回复超时统计没有超过阈值，再次重启定时器
            // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔

            if(dp->reply_timer_startup == 1)  //回复超时统计没有超过阈值，再次重启定时器
            {
                dp->reply_timerout_flag = 0;
                dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔
            }
        // }

        dp->timestamp_resend = ms;
        log_trace("timestamp_resend = %ld", dp->timestamp_resend);
    }
}


extern void SecurityEX_startChangerReplyTimer(void *self)
{
    security_t *dp = (security_t *)self;

    if(dp->reply_timer_startup == 1)  //回复超时统计没有超过阈值，再次重启定时器
    {
         dp->reply_timerout_flag = 0;
        dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔
    }
}


slid_time_window_t *slid_tw_create(UINT8 capacity)
{
    if (capacity == 0) return NULL;

    // 分配内存：结构体 + 柔性数组空间
    slid_time_window_t *win = (slid_time_window_t *)malloc(
        sizeof(slid_time_window_t) + sizeof(time_t) * capacity
    );
    if (win == NULL) return NULL;

    // 初始化队列
    win->alloc = capacity;
    win->free  = capacity;  // 初始全空闲
    win->head  = 0;
    win->tail  = 0;

    return win;
}

void slid_tw_destroy(slid_time_window_t *win)
{
    if (win != NULL)
    {
        free(win);
    }
}

void slid_tw_clear_expired(slid_time_window_t *win, time_t now, time_t window_s)
{
    if (win == NULL || win->free == win->alloc) return;

    // 循环移除队头【过期】的时间戳
    while (win->free < win->alloc)
    {
        // 队头时间戳 < 当前时间 - 窗口时长 → 过期
        if (win->Tbuf[win->head] < now - window_s)
        {
            // 队头出队
            win->head = (win->head + 1) % win->alloc;
            win->free++;
        }
        else
        {
            // 队头未过期，后续都未过期，直接退出
            break;
        }
    }
}

UINT8 slid_tw_add(slid_time_window_t *win, time_t now, time_t window_s)
{
    if (win == NULL) return 1;

    // 第一步：先滑动窗口，清理过期数据
    slid_tw_clear_expired(win, now, window_s);

    // 第二步：队列无空闲，添加失败
    if (win->free == 0) 
    {
        log_trace("free = 0");
        return 1;
    }

    // 第三步：写入新时间戳
    win->Tbuf[win->tail] = now;
    win->tail = (win->tail + 1) % win->alloc;
    win->free--;

    return 0;
}

UINT8 slid_tw_get_count(slid_time_window_t *win)
{
    if (win == NULL) return 0;
    // 有效数量 = 总容量 - 空闲数量
    return win->alloc - win->free;
}

void slid_tw_reset(slid_time_window_t *win)
{
    if (win == NULL) return;
    win->free = win->alloc;
    win->head = 0;
    win->tail = 0;
}

/**
 * @brief 检查窗口内最早时间和最新时间的差值 是否小于 指定时间间隔
 * @param win: 滑动时间窗口句柄
 * @param interval_ms: 目标时间间隔(ms)
 * @return UINT8: 1=小于(满足), 0=不满足/空队列
 */
UINT8 slid_tw_check_span_less(slid_time_window_t *win, time_t interval_s)
{
    // 空队列：无最早/最新时间，直接返回不满足
    if (win == NULL || win->free == win->alloc)
    {
        return 0;
    }

    // 1. 获取【最早时间戳】(环形队头)
    time_t earliest = win->Tbuf[win->head];

    // 2. 计算【最新时间戳】索引：环形队列 tail-1 (模运算防止负数，保证环形回绕)
    UINT8 latest_idx = (win->tail - 1 + win->alloc) % win->alloc;
    time_t latest = win->Tbuf[latest_idx];

    // 3. 计算时间差，判断是否小于指定间隔
    log_trace("latest: %ld  earliest: %ld  interval_s: %d", latest, earliest, interval_s);
    return (latest - earliest) < interval_s ? 1 : 0;
}

// /**
//  * @brief   生成哈希消息认证码
//  * @param   密钥
//  * @param   密钥长度
//  * @param   数据
//  * @param   数据长度
//  * @param   算法类型
//  */
// static int gene_hmac(const char *key, int keylen, const char *data, int datalen, char *result, Uint8  algorithm)
// {
//     HMAC_CTX *self = HMAC_CTX_new();
//     if (!self)
//     {
//         /* code */
//         log_trace("new HMAC CTX error");
//         return -1;
//     }
//     int err = 0;
//     int resultlen = 0;

//     switch (algorithm)
//     {
//     case HMAC_SHA1:
//     {
//         HMAC_Init_ex(self, key, keylen, EVP_sha1(), NULL);
//         break;
//     }
//     case HMAC_SHA256:
//     {
//         HMAC_Init_ex(self, key, keylen, EVP_sha256(), NULL);
//         break;
//     }
//     case HMAC_SHA512:
//     {
//         HMAC_Init_ex(self, key, keylen, EVP_sha512(), NULL);
//         break;
//     }
//     default:
//         log_trace("unknow algorithm"); return -1;
//     }
    
//     HMAC_Update(self, data, datalen);
//     HMAC_Final(self, result, &resultlen);
//     return resultlen;
// }

// 错误处理函数
void handleErrors(void) {
    ERR_print_errors_fp(stderr);
    log_trace("handleErrors");
    abort();
}

// 生成RSA密钥对（FIPS 186-2要求最小1024位）
int generateRSAKeys(const char *privKeyFile, const char *pubKeyFile) {
    RSA *rsa = RSA_new();
    BIGNUM *e = BN_new();
    
    // 设置公钥指数e为65537（FIPS 186-2推荐）
    if (!BN_set_word(e, 65537)) {
        handleErrors();
    }
    
    // 生成1024位RSA密钥对（FIPS 186-2规定的最小长度）
    if (!RSA_generate_key_ex(rsa, 1024, e, NULL)) {
        handleErrors();
    }
    
    // 保存私钥
    FILE *privFile = fopen(privKeyFile, "w");
    if (!privFile) {
        perror("无法打开私钥文件");
        RSA_free(rsa);
        BN_free(e);
        return 0;
    }
    if (!PEM_write_RSAPrivateKey(privFile, rsa, NULL, NULL, 0, NULL, NULL)) {
        handleErrors();
    }
    fclose(privFile);
    
    // 保存公钥
    FILE *pubFile = fopen(pubKeyFile, "w");
    if (!pubFile) {
        perror("无法打开公钥文件");
        RSA_free(rsa);
        BN_free(e);
        return 0;
    }
    if (!PEM_write_RSAPublicKey(pubFile, rsa)) {
        handleErrors();
    }
    fclose(pubFile);
    
    // 清理资源
    RSA_free(rsa);
    BN_free(e);
    return 1;
}

// 使用私钥对数据进行签名（FIPS 186-2要求使用SHA-1）
unsigned char *signData(const char *data, int dataLen, const char *privKeyFile, unsigned int *sigLen) {
    RSA *rsa = NULL;
    FILE *privFile = fopen(privKeyFile, "r");
    if (!privFile) {
        perror("无法打开私钥文件");
        return NULL;
    }
    
    // 读取私钥
    if (!(rsa = PEM_read_RSAPrivateKey(privFile, &rsa, NULL, NULL))) {
        handleErrors();
    }
    fclose(privFile);
    
    // 分配签名缓冲区
    unsigned char *signature = (unsigned char *)malloc(RSA_size(rsa));
    if (!signature) {
        perror("内存分配失败");
        RSA_free(rsa);
        return NULL;
    }
    
    // 进行签名（FIPS 186-2要求使用SHA-1）
    if (RSA_sign(NID_sha1, (unsigned char *)data, dataLen, signature, sigLen, rsa) != 1) {
        handleErrors();
        free(signature);
        RSA_free(rsa);
        return NULL;
    }
    
    RSA_free(rsa);
    return signature;
}

// 使用公钥验证签名
int verifySignature(const char *data, int dataLen, unsigned char *signature, unsigned int sigLen, const char *pubKeyFile) {
    RSA *rsa = NULL;
    FILE *pubFile = fopen(pubKeyFile, "r");
    if (!pubFile) {
        perror("无法打开公钥文件");
        return 0;
    }
    
    // 读取公钥
    if (!(rsa = PEM_read_RSAPublicKey(pubFile, &rsa, NULL, NULL))) {
        handleErrors();
    }
    fclose(pubFile);
    
    // 验证签名（FIPS 186-2要求使用SHA-1）
    int result = RSA_verify(NID_sha1, (unsigned char *)data, dataLen, signature, sigLen, rsa);
    
    RSA_free(rsa);
    return result == 1;
}

// 生成DSA参数和密钥对
DSA* generate_dsa_keys(void) {

    DSA* dsa = DSA_new();
    if (dsa == NULL) {
        fprintf(stderr, "创建DSA结构失败\n");
        return NULL;
    }
    
    // 生成1024位DSA密钥参数
    if (DSA_generate_parameters_ex(dsa, 1024, NULL, 0, NULL, NULL, NULL) != 1) {
        fprintf(stderr, "生成DSA参数失败\n");
        ERR_print_errors_fp(stderr);
        DSA_free(dsa);
        return NULL;
    }
    
    // 生成密钥对
    if (DSA_generate_key(dsa) != 1) {
        fprintf(stderr, "生成DSA密钥对失败\n");
        ERR_print_errors_fp(stderr);
        DSA_free(dsa);
        return NULL;
    }
    
    // 检查密钥有效性
    // if (DSA_check_key(dsa) != 1) {
    //     fprintf(stderr, "生成的DSA密钥无效\n");
    //     ERR_print_errors_fp(stderr);
    //     DSA_free(dsa);
    //     return NULL;
    // }
    
    return dsa;
}

static void dsa_write_pem(DSA *dsa, char *pubkeyName, char *privkeyName, Uint8 sq)
{
    // 写入私钥 (PEM格式)
    sprintf(pubkeyName, "%s%02d.pem", "cs104_priv_key", sq);

    FILE *priv_fp = fopen(pubkeyName, "w");
    if (!priv_fp) {
        fprintf(stderr, "无法打开私钥文件: %s\n", strerror(errno));
    }
    if (!PEM_write_DSAPrivateKey(priv_fp, dsa, NULL, NULL, 0, NULL, NULL)) {
        fprintf(stderr, "写入私钥失败\n");
        fclose(priv_fp);
    }
    fclose(priv_fp);
    
    // 写入公钥 (PEM格式)
    sprintf(privkeyName, "%s%02d.pem", "cs104_pub_key", sq);
    FILE *pub_fp = fopen(privkeyName, "w");
    if (!pub_fp) {
        fprintf(stderr, "无法打开公钥文件: %s\n", strerror(errno));
    }
    if (!PEM_write_DSA_PUBKEY(pub_fp, dsa)) {
        fprintf(stderr, "写入公钥失败\n");
        fclose(pub_fp);
    }
    fclose(pub_fp);
}

// 辅助函数：获取DSA密钥的p参数位数（2048位验证）
static int get_dsa_p_bits(DSA *dsa) {
    if (!dsa) return 0;
    
    // 使用OpenSSL API获取p、q、g参数（不直接访问结构体成员）
    const BIGNUM *p = NULL, *q = NULL, *g = NULL;
    DSA_get0_pqg(dsa, &p, &q, &g);  // 关键：通过API获取p参数
    
    if (!p) {
        fprintf(stderr, "无法获取DSA密钥的p参数\n");
        return 0;
    }
    
    return BN_num_bits(p);  // 返回p的位数
}

// 从PEM文件加载DSA私钥（支持2048位）
DSA* load_dsa_private_key(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("无法打开私钥文件");
        return NULL;
    }

    DSA* dsa = PEM_read_DSAPrivateKey(file, NULL, NULL, (void*)"triangle");
    fclose(file);

    if (!dsa) {
        fprintf(stderr, "加载DSA私钥失败\n");
        handle_errors();
        return NULL;
    }

    // 验证p参数是否为2048位
    int p_bits = get_dsa_p_bits(dsa);
    log_trace("DSA p位数: %d", p_bits);
    if (p_bits != 2048) {
        fprintf(stderr, "错误：私钥p参数不是2048位\n");
        DSA_free(dsa);
        return NULL;
    }

    return dsa;
}

// 从PEM文件加载DSA公钥（支持2048位）
DSA* load_dsa_public_key(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("无法打开公钥文件");
        return NULL;
    }

    DSA* dsa = PEM_read_DSA_PUBKEY(file, NULL, NULL, (void*)"triangle");
    fclose(file);

    if (!dsa) {
        fprintf(stderr, "加载DSA公钥失败\n");
        handle_errors();
        return NULL;
    }

    // 验证p参数是否为2048位
    int p_bits = get_dsa_p_bits(dsa);
    log_trace("DSA p位数: %d", p_bits);
    if (p_bits != 2048) {
        fprintf(stderr, "错误:  公钥p参数不是2048位\n");
        DSA_free(dsa);
        return NULL;
    }

    return dsa;
}

// 验证DSA签名
int verify_dsa_signature(DSA* dsa, 
                         const unsigned char* data, long data_len,
                         const unsigned char* sig, long sig_len) {
                            
    // DSA验证：1表示验证成功，0表示失败，-1表示错误
    int result = DSA_verify(
        0,                  // 签名类型（通常为0）
        data,               // 原始数据
        data_len,           // 数据长度
        sig,                // 签名数据
        sig_len,            // 签名长度
        dsa                 // DSA公钥结构
    );

    if (result == -1) {
        fprintf(stderr, "验证过程出错\n");
        handle_errors();
    }

    return result;
}



// 对消息进行DSA签名
unsigned char* dsa_sign(DSA *dsa, const unsigned char *msg, int msg_len, unsigned int *sig_len) 
{

    unsigned char *sig;

    if(dsa == NULL)
    {
        log_trace("dsa is null");
        return NULL;
    }

    if(msg == NULL)
    {
        log_trace("msg is null");
        return NULL;
    }

    // 分配签名缓冲区
    log_trace("DSA MALLOC");
    if ((sig = (unsigned char*)malloc(DSA_size(dsa))) == NULL)
        handleErrors();

    // 签名 - 使用FIPS-186-2指定的SHA-1哈希算法
    print_hex("msg", msg, msg_len);
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(msg, msg_len, hash);

    log_trace("begin DSA sign");
    if (DSA_sign(0, hash, SHA_DIGEST_LENGTH, sig, sig_len, dsa) != 1) {
        log_trace("DSA sign fail");
        free(sig);
        handleErrors();
    }
    log_trace("DSA sign succ");
    return sig;
}

// 验证DSA签名
int dsa_verify(DSA *dsa, const unsigned char *msg, int msg_len, 
               const unsigned char *sig, unsigned int sig_len) {
    // 验证签名
    return DSA_verify(0, msg, msg_len, sig, sig_len, dsa);
}

/**
 * 生成消息的 HMAC 值
 * key: 密钥
 * data: 原始数据
 * result: 存储结果的缓冲区（二进制格式）
 * result_len: 返回结果长度
 * 返回值：成功返回1，失败返回0
 */
int generate_hmac(const unsigned char *key, int key_len,const unsigned char *data, int data_len,unsigned char *result, unsigned *result_len, Uint8  algorithm) 
{

    const EVP_MD *engine = NULL;

    switch (algorithm)
    {
    case HMAC_SHA1:     engine = EVP_sha1();    break;
    case HMAC_SHA256:   engine = EVP_sha256();  break;
    case HMAC_SHA512:   engine = EVP_sha512();  break;
    default:
        engine = EVP_sha256();
        break;
    }
    
    // 调用 OpenSSL HMAC 函数
    unsigned char *hmac = HMAC(
        engine,                 // 哈希算法
        key,                    // 密钥
        key_len,                // 密钥长度
        data,                   // 原始数据
        data_len,               // 数据长度
        result,                 // 结果缓冲区
        result_len              // 结果长度
    );
    
    return hmac != NULL; // 返回生成是否成功
}

/**
 * 验证 HMAC 签名
 * key: 密钥
 * key_len: 密钥长度
 * data: 原始数据
 * data_len: 数据长度
 * signature: 待验证的签名（二进制格式）
 * sig_len: 签名长度
 * 返回值：验证成功返回1，失败返回0
 */
int verify_hmac(security_t *dp, const unsigned char *key, int key_len,
                const unsigned char *data, int data_len,
                const unsigned char *signature, unsigned int sig_len, Uint8  algorithm, uint32_t csq) {
    unsigned char calc_signature[EVP_MAX_MD_SIZE];
    unsigned int calc_len = 0;

    print_hex("signature: ", signature, sig_len);
    
    // 重新生成 HMAC
    switch (algorithm)
    {
    case HMAC_SHA_256_8BYTE:
    {        
        if (!generate_hmac(key, key_len, data, data_len, calc_signature, &calc_len, algorithm)) {
            return 0;
        }
        break;
    }
    case HMAC_SHA_256_16BYTE:
    {
        if (!generate_hmac(key, key_len, data, data_len, calc_signature, &calc_len, algorithm)) {
            return 0;
        }
        break;
    }
    case AES_GMAC:
    {
        Uint8 IV[12] = {0};
        Uint8 tag[12] = {0};
        uint8_t iv_len = aes_gmac_IV(dp->app->addr_device, dp->usr, dp->ks_ksq, csq, IV);
        print_hex("IV", IV, iv_len);
        aes_gmac(key, key_len, IV, iv_len, data, data_len, tag, sizeof(tag));
        print_hex("tag", tag, 12);
        memcpy(calc_signature, tag, 12);
        calc_len = 12;
        break;
    }
    default:
        break;
    }
    print_hex("hmac", calc_signature, calc_len);
    return (memcmp(signature, calc_signature, sig_len) == 0);
}

//生成AES-GMAC初始化向量
int aes_gmac_IV(uint8_t addr, uint16_t usr, uint32_t ksq, uint32_t csq, uint8_t *iv)
{
    uint8_t pos = 0;

    pushUINT32ToUINT8Buff(addr, &iv[pos++], 1); //发送方地址信息
    pushUINT32ToUINT8Buff(addr, &iv[pos++], 0); //发送方地址信息

    pushUINT32ToUINT8Buff(usr, &iv[pos], 2); //用户号
    pos += 2;

    pushUINT32ToUINT8Buff(ksq, &iv[pos], 4); //KSQ
    pos += 4;

    pushUINT32ToUINT8Buff(csq, &iv[pos], 4); //CSQ
    pos += 4;
    
    return pos;
}

// AES-GMAC 计算函数
// 参数:
//   key: 密钥 (16字节=128位, 24字节=192位, 32字节=256位)
//   key_len: 密钥长度
//   nonce: 唯一随机数 (建议96位=12字节)
//   nonce_len: nonce长度
//   data: 要认证的数据
//   data_len: 数据长度
//   tag: 输出的认证标签
//   tag_len: 标签长度 (建议16字节=128位)

int aes_gmac(
    const unsigned char *key, int key_len,
    const unsigned char *nonce, int nonce_len,
    const unsigned char *aad, int aad_len,  // 仅认证数据（不加密）
    unsigned char *tag, int tag_len
) {
    EVP_CIPHER_CTX *ctx = NULL;
    int len;
    int ret = 0;

    // 1. 创建上下文
    if (!(ctx = EVP_CIPHER_CTX_new())) {
        fprintf(stderr, "创建上下文失败\n");
        goto cleanup;
    }

    // 2. 选择AES-GCM算法（GMAC基于GCM）
    const EVP_CIPHER *cipher = NULL;
    switch (key_len) {
        case 16:  cipher = EVP_aes_128_gcm(); break;
        case 24:  cipher = EVP_aes_192_gcm(); break;
        case 32:  cipher = EVP_aes_256_gcm(); break;
        default:
            fprintf(stderr, "不支持的密钥长度: %d\n", key_len);
            goto cleanup;
    }

    // 3. 初始化GCM模式（仅用于认证）
    if (1 != EVP_EncryptInit_ex(ctx, cipher, NULL, NULL, NULL)) {
        handle_errors();
        goto cleanup;
    }

    // 4. 设置Nonce长度（默认96位，非默认需显式设置）
    if (1 != EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, nonce_len, NULL)) {
        handle_errors();
        goto cleanup;
    }

    // 5. 传入密钥和Nonce
    if (1 != EVP_EncryptInit_ex(ctx, NULL, NULL, key, nonce)) {
        handle_errors();
        goto cleanup;
    }

    // 6. 处理附加认证数据（AAD）—— GMAC的核心：仅认证此数据
    if (aad_len > 0) {
        if (1 != EVP_EncryptUpdate(ctx, NULL, &len, aad, aad_len)) {  // 无密文输出
            handle_errors();
            goto cleanup;
        }
    }

    // 7. 完成认证（无明文加密，所以Final输入输出均为NULL）
    if (1 != EVP_EncryptFinal_ex(ctx, NULL, &len)) {
        handle_errors();
        goto cleanup;
    }

    // 8. 获取认证标签
    if (1 != EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, tag_len, tag)) {
        handle_errors();
        goto cleanup;
    }

    ret = 1;  // 成功

cleanup:
    if (ctx) EVP_CIPHER_CTX_free(ctx);
    return ret;
}

// PKCS#7填充
static void pkcs7_pad(unsigned char *data, int data_len, int block_size, int *padded_len) 
{
    *padded_len = data_len + (block_size - (data_len % block_size));        //计算block_size整数倍的长度
    unsigned char pad = *padded_len - data_len;
    int i;
    for (i =data_len; i < *padded_len; i++) {
        data[i] = pad;
    }
}

// 生成随机IV
static int generate_iv(unsigned char *iv) 
{
    if (RAND_bytes(iv, AES_BLOCK_SIZE) != 1) {
        fprintf(stderr, "无法生成随机IV\n");
        return 0;
    }
    return 1;
}

// 处理错误
static void handle_errors() {
    ERR_print_errors_fp(stderr);
}

//base64编码
int openssl_base64_encode(char* in, int inlen, char* out, int* outlen, int newline)
{
	BIO* b64 = BIO_new(BIO_f_base64());
	BIO* bmem = BIO_new(BIO_s_mem());
	if (!b64 || !bmem) {
		fprintf(stderr, "fail to BIO_new\n");
		return -1;
	}
	b64 = BIO_push(b64, bmem);
 
	if (!newline)
		BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL); // ignore newlines, write everything in one line
 
	*outlen = BIO_write(b64, in, inlen);
	if (*outlen <= 0 || *outlen != inlen) {
		fprintf(stderr, "fail to BIO_write\n");
		return -1;
	}
	BIO_flush(b64);
 
	BUF_MEM* bufmem = NULL;
	BIO_get_mem_ptr(b64, &bufmem);
	*outlen = bufmem->length - 1;
	memcpy(out, bufmem->data, *outlen);
	BIO_free_all(b64);
	return 0;
}

//base64
int base64_decode(char *in_str, int in_len, char *out_str)
{
    BIO *b64, *bio;
    BUF_MEM *bptr = NULL;
    int counts;
    int size = 0;
 
    if (in_str == NULL || out_str == NULL)
        return -1;
 
    b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
	
	// printf("in_len[%d] \n", in_len);
    bio = BIO_new_mem_buf(in_str, in_len);
    bio = BIO_push(b64, bio);
 
    size = BIO_read(bio, out_str, in_len);
	// printf("size[%d] \n", size);
    out_str[size] = '\0';
 
    BIO_free_all(bio);
    return size;
}

// 加密函数
int aes_encrypt(unsigned char *plaintext, int plaintext_len, unsigned char *key, Uint8 keylen,
                unsigned char *iv, unsigned char *ciphertext) {
    EVP_CIPHER_CTX *ctx;
    int len;
    int ciphertext_len;

    // 创建并初始化上下文
    if (!(ctx = EVP_CIPHER_CTX_new()))
        handle_errors();

    // 初始化加密操作
    switch (keylen)
    {
    case 128:
    {
        if (1 != EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, key, iv))
            handle_errors();
        break;
    }
    case 256:
    {
        if (1 != EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv))
            handle_errors();
        break;
    }
    default:
        break;
    }

    // 执行加密
    if (1 != EVP_EncryptUpdate(ctx, ciphertext, &len, plaintext, plaintext_len))
        handle_errors();
    ciphertext_len = len;

    // 结束加密（处理填充）
    if (1 != EVP_EncryptFinal_ex(ctx, ciphertext + len, &len))
        handle_errors();
    ciphertext_len += len;

    // 清理
    EVP_CIPHER_CTX_free(ctx);
    return ciphertext_len;
}

// 解密函数
int aes_decrypt(unsigned char *ciphertext, int ciphertext_len, unsigned char *key, Uint16 keylen,
                unsigned char *iv, unsigned char *plaintext) {
    EVP_CIPHER_CTX *ctx;
    int len;
    int plaintext_len;

    // 创建并初始化上下文
    if (!(ctx = EVP_CIPHER_CTX_new()))
        handle_errors();

    // 初始化解密操作
    log_trace("keylen[%d bit]", keylen);
    log_trace("key[%s]", key);
    switch (keylen)
    {
    case 128: 
    {
        if (1 != EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, key, iv))
            handle_errors();
        break;
    }
    case 256:
    {
        if (1 != EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv))
            handle_errors();
        break;
    }
    default:
        break;
    }

    // 执行解密
    log_trace("===================== begin decrypt ====================");
    print_hex("ciphertext", ciphertext, ciphertext_len);

    if (1 != EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len))
        handle_errors();
    log_trace("len[%d]", len);
    plaintext_len = len;

    // 结束解密（移除填充）
    if (1 != EVP_DecryptFinal_ex(ctx, plaintext + len, &len))
        handle_errors();
    
    log_trace("len[%d]", len);
    plaintext_len += len;

    // 清理
    EVP_CIPHER_CTX_free(ctx);
    return plaintext_len;
}


/*
 *  aes_ecb_encrypt
 *
 *  Description:
 *      This fuction performs AES encryption using ECB mode.
 *
 *  Parameters:
 *      key [in]
 *          A pointer to the key used for encryption
 *      key_length [in]
 *          The length in bits of the encryption key.  Valid values are
 *          128, 192, and 256.
 *      plaintext [in]
 *          The plaintext that is to be encrypted with the given key.
 *      plaintext_length [in]
 *          The length in octets of the plaintext paramter.  This value
 *          must be a multiple of 16 octets. (See comments.)
 *      ciphertext [out]
 *          A pointer to a buffer to hold the ciphertext.  This function does
 *          not allocate memory and expects the caller to pass a pointer
 *          to a block of memory large enough to hold the output.
 *
 *  Returns:
 *      zero (0) if successful, non-zero if there was an error.  The length
 *      of the ciphertext will be exactly the same size as the original
 *      plaintext.
 *
 *  Comments:
 *      The reason that the plaintext must be a multiple of 16 octets is
 *      that AES operates only on blocks of 16 octets.  This function has a
 *      dependency on the OpenSSL crpyto library to perform AES encryption.
 *      Note that this function will encrypt "in place", meaning the
 *      plaintext buffer and ciphertext buffers might point to the same
 *      chunk of memory.  This property is required by the key wrap function.
 *
 */
int aes_ecb_encrypt(const unsigned char *key,
                    unsigned int key_length,
                    const unsigned char *plaintext,
                    unsigned int plaintext_length,
                    unsigned char *ciphertext)
{
    EVP_CIPHER_CTX *ctx;                        /* Crypto context           */
    const EVP_CIPHER *cipher = NULL;            /* Cipher to use            */
    int ciphertext_length = 0;                  /* Length of ciphertext     */
    int final_length = 0;                       /* Length of final text     */

    /*
     * Ensure the plaintext length is valid (Note: "& 0x0F" == "% 16")
     */
    if ((plaintext_length & 0x0F) || (!plaintext_length))
    {
        return AESKW_BAD_PARAM;
    }

    /*
     * Select the cipher based on the key length
     */
    switch(key_length)
    {
        case 128:
            cipher = EVP_aes_128_ecb();
            break;
        case 192:
            cipher = EVP_aes_192_ecb();
            break;
        case 256:
            cipher = EVP_aes_256_ecb();
            break;
        default:
            return AESKW_BAD_PARAM;
    }

    /*
     * Create the cryptographic context
     */
    if (!(ctx = EVP_CIPHER_CTX_new())) return AESKW_CIPHER_FAIL;

    /*
     * Encrypt the plaintext
     */
    if (!EVP_EncryptInit_ex(ctx, cipher, NULL, key, NULL))
    {
        EVP_CIPHER_CTX_free(ctx);
        return AESKW_CIPHER_FAIL;
    }

    EVP_CIPHER_CTX_set_padding(ctx, 0);

    if (!EVP_EncryptUpdate(ctx,
                           ciphertext,
                           &ciphertext_length,
                           plaintext,
                           plaintext_length))
    {
        EVP_CIPHER_CTX_free(ctx);
        return AESKW_CIPHER_FAIL;
    }

    if (!EVP_EncryptFinal_ex(ctx,
                             ciphertext + ciphertext_length,
                             &final_length))
    {
        EVP_CIPHER_CTX_free(ctx);
        return AESKW_CIPHER_FAIL;
    }

    /*
     * Free the cryptographic context
     */
    EVP_CIPHER_CTX_free(ctx);

    /*
     * Verify the ciphertext length is correct
     */
    if (ciphertext_length + final_length != plaintext_length)
    {
        return AESKW_CIPHER_FAIL;
    }

    return AESKW_OK;
}

/*
 *  aes_ecb_decrypt
 *
 *  Description:
 *      This fuction performs AES decryption using ECB mode.
 *
 *  Parameters:
 *      key [in]
 *          A pointer to the key used for decryption
 *      key_length [in]
 *          The length in bits of the decryption key.  Valid values are
 *          128, 192, and 256.
 *      ciphertext [in]
 *          The ciphertext that is to be decrypted with the given key.
 *      ciphertext_length [in]
 *          The length in octets of the ciphertext paramter.  This value
 *          must be a multiple of 16 octets. (See comments.)
 *      plaintext [out]
 *          A pointer to a buffer to hold the plaintext.  This function does
 *          not allocate memory and expects the caller to pass a pointer
 *          to a block of memory large enough to hold the output.
 *
 *  Returns:
 *      Zero (0) if successful, non-zero if there was an error.  The length
 *      of the plaintext will be exactly the same size as the original
 *      ciphertext.
 *
 *  Comments:
 *      The reason that the ciphertext must be a multiple of 16 octets is
 *      that AES operates only on blocks of 16 octets.  This function has a
 *      dependency on the OpenSSL crpyto library to perform AES encryption.
 *      Note that this function will decrypt "in place", meaning the
 *      plaintext buffer and ciphertext buffers might point to the same
 *      chunk of memory.  This property is required by the key unwrap function.
 *
 */
int aes_ecb_decrypt(const unsigned char *key,
                    unsigned int key_length,
                    const unsigned char *ciphertext,
                    unsigned int ciphertext_length,
                    unsigned char *plaintext)
{
    EVP_CIPHER_CTX *ctx;                        /* Crypto context           */
    const EVP_CIPHER *cipher = NULL;            /* Cipher to use            */
    int plaintext_length = 0;                   /* Length of ciphertext     */
    int final_length = 0;                       /* Length of final text     */

    /*
     * Ensure the ciphertext length is valid (Note: "& 0x0F" == "% 16")
     */
    if ((ciphertext_length & 0x0F) || (!ciphertext_length))
    {
        return AESKW_BAD_PARAM;
    }

    /*
     * Select the cipher based on the key length
     */
    switch(key_length)
    {
        case 128:
            cipher = EVP_aes_128_ecb();
            break;
        case 192:
            cipher = EVP_aes_192_ecb();
            break;
        case 256:
            cipher = EVP_aes_256_ecb();
            break;
        default:
            return AESKW_BAD_PARAM;
    }

    /*
     * Create the cryptographic context
     */
    if (!(ctx = EVP_CIPHER_CTX_new())) return AESKW_CIPHER_FAIL;

    /*
     * Decrypt the ciphertext
     */
    if (!EVP_DecryptInit_ex(ctx, cipher, NULL, key, NULL))
    {
        EVP_CIPHER_CTX_free(ctx);
        return AESKW_CIPHER_FAIL;
    }

    EVP_CIPHER_CTX_set_padding(ctx, 0);

    if (!EVP_DecryptUpdate(ctx,
                           plaintext,
                           &plaintext_length,
                           ciphertext,
                           ciphertext_length))
    {
        EVP_CIPHER_CTX_free(ctx);
        return AESKW_CIPHER_FAIL;
    }

    if (!EVP_DecryptFinal_ex(ctx,
                             plaintext + plaintext_length,
                             &final_length))
    {
        EVP_CIPHER_CTX_free(ctx);
        return AESKW_CIPHER_FAIL;
    }

    /*
     * Free the cryptographic context
     */
    EVP_CIPHER_CTX_free(ctx);

    /*
     * Verify the plaintext length is correct
     */
    if (plaintext_length + final_length != ciphertext_length)
    {
        return AESKW_CIPHER_FAIL;
    }

    return AESKW_OK;
}


/*
 *  aes_key_wrap
 *
 *  Description:
 *      This performs the AES Key Wrap as per RFC 3394.
 *
 *  Parameters:
 *      key [in]
 *          A pointer to the key used for encryption.
 *      key_length [in]
 *          The length in bits of the encryption key.  Valid values are
 *          128, 192, and 256.
 *      plaintext [in]
 *          The plaintext that is to be encrypted with the given key.
 *      plaintext_length [in]
 *          The length in octets of the plaintext paramter.  This value
 *          must be a multiple of 8 octets.
 *      initialization_vector [in]
 *          The 16 octet initialization vector to use with AES Key Wrap.
 *          If this value is NULL, then the default IV will be used as per
 *          RFC 3394.
 *      ciphertext [out]
 *          A pointer to a buffer to hold the ciphertext.  This function does
 *          not allocate memory and expects the caller to pass a pointer
 *          to a block of memory large enough to hold the output.
 *      ciphertext_length [out]
 *          This is a the length of the resulting ciphertext, which will be
 *          exactly 8 octets larger than the original plaintext.
 *
 *  Returns:
 *      Zero (0) if successful, non-zero if there was an error.  The
 *      ciphertext and ciphertext_length parameters will be populated
 *      with the encrypted data and length, respectively.
 *
 *  Comments:
 *      The reason that the plaintext must be a multiple of 8 octets is
 *      that AES Key Wrap requires it (see RFC 3394).  The encryption routines
 *      expected to encrypt "in place", which AES will do.  Thus, the plaintext
 *      and ciphertext pointers are the same when attempting to encrypt data
 *      in some parts of this code.  However, callers of this function should
 *      use different pointers to memory for the ciphertext and plaintext.
 *
 */
int aes_key_wrap(const unsigned char *key,
                 unsigned int key_length,
                 const unsigned char *plaintext,
                 unsigned int plaintext_length,
                 const unsigned char *initialization_vector,
                 unsigned char *ciphertext,
                 unsigned int *ciphertext_length)
{
    int i, j, k;                                /* Loop counters            */
    unsigned int n;                             /* Number of 64-bit blocks  */
    unsigned int t, tt;                         /* Step counters            */
    unsigned char *A;                           /* Integrity check register */
    unsigned char B[16];                        /* Buffer for encryption    */
    unsigned char *R;                           /* Pointer to register i    */

    /*
     * Ensure the plaintext length is valid (Note: "& 0x07" == "% 8")
     */
    if ((plaintext_length & 0x07) || (!plaintext_length))
    {
        return AESKW_BAD_PARAM;
    }

    /*
     * Determine the number of 64-bit blocks to process
     */
    n = plaintext_length >> 3;

    /*
     * Assign the IV
     */
    A = B;
    if (initialization_vector)
    {
        memcpy(A, initialization_vector, 8);
    }
    else
    {
        memcpy(A, AES_Key_Wrap_Default_IV, 8);
    }

    /*
     * Perform the key wrap
     */
    memcpy(ciphertext + 8, plaintext, plaintext_length);
    for (j = 0, t = 1; j <= 5; j++)
    {
        for (i = 1, R = ciphertext + 8; i <= n; i++, t++, R += 8)
        {
            memcpy(B + 8, R, 8);
            if (aes_ecb_encrypt(key, key_length, B, 16, B))
            {
                return AESKW_CIPHER_FAIL;
            }
            for (k = 7, tt = t; (k >= 0) && (tt > 0); k--, tt >>= 8)
            {
                A[k] ^= (unsigned char) (tt & 0xFF);
            }
            memcpy(R, B+8, 8);
        }
    }
    memcpy(ciphertext, A, 8);

    /*
     * Set the ciphertext length value
     */
    *ciphertext_length = plaintext_length + 8;

    return AESKW_OK;
}

/*
 *  aes_key_unwrap
 *
 *  Description:
 *      This performs the AES Key Unwrap as per RFC 3394.  It allows one
 *      to optionally pass a pointer to a buffer to hold the 64-bit IV.
 *      If the "initialization_vector" is provided, this will be used for
 *      integrity checking, rather than using the default value defined
 *      in RFC 3394.  Additionally, to support AES Key Wrap with Padding
 *      (RFC 5639), the "initialization_vector" should be NULL and the
 *      caller should provide a pointer to a 64-bit "integrity_data".
 *      In that case, this function will NOT perform integrity checking
 *      on the unwrapped key.
 *
 *  Parameters:
 *      key [in]
 *          A pointer to the key used for encryption.
 *      key_length [in]
 *          The length in bits of the encryption key.  Valid values are
 *          128, 192, and 256.
 *      ciphertext [in]
 *          The ciphertext that is to be decrypted with the given key.
 *      ciphertext_length [in]
 *          The length in octets of the ciphertext paramter.  This value
 *          must be a multiple of 8 octets.
 *      initialization_vector [in]
 *          The 16 octet initialization vector to use with AES Key Wrap.
 *          If this value is NULL, then the default IV will be used as per
 *          RFC 3394.  However, if "integrity_data" is not NULL, this
 *          routine will not perform an integrity check and, instead,
 *          it will populate that buffer with the integrity data for the
 *          caller to further process.
 *      plaintext [out]
 *          A pointer to a buffer to hold the plaintext.  This function does
 *          not allocate memory and expects the caller to pass a pointer
 *          to a block of memory large enough to hold the output.
 *      plaintext_length [out]
 *          This is a the length of the resulting plaintext, which will be
 *          exactly 8 octets smaller than the original ciphertext.
 *      integrity_data [out]
 *          This is a pointer to a 64-bit buffer that will contain
 *          the integrity data determined through the unwrap process.
 *          If this parameter is NULL, this function will perform integrity
 *          checking internally.  If this parameter is present, this function
 *          will not perform integrity checking and simply return the
 *          integrity data to the caller to be checked.  If both this
 *          and the initialization_vector are present, this parameter
 *          takes precedence.
 *
 *  Returns:
 *      Zero (0) if successful, non-zero if there was an error.  The
 *      plaintext and plaintext_length parameters will be populated
 *      with the decrypted data and length, respectively.  If the
 *      integrity_data parameter was not NULL, then the 64-bit integrity
 *      check register (A[] as defined in RFC 3394) will be returned to
 *      the caller without the integrity data being checked.
 *
 *  Comments:
 *      The reason that the ciphertext must be a multiple of 8 octets is
 *      that AES Key Wrap requires it (see RFC 3394).  The decryption routines
 *      expected to decrypt "in place", which AES will do.  Thus, the plaintext
 *      and ciphertext pointers are the same when attempting to encrypt data
 *      in some parts of this code.  However, callers of this function should
 *      use different pointers to memory for the ciphertext and plaintext.
 *
 */
int aes_key_unwrap(const unsigned char *key,
                   unsigned int key_length,
                   const unsigned char *ciphertext,
                   unsigned int ciphertext_length,
                   const unsigned char *initialization_vector,
                   unsigned char *plaintext,
                   unsigned int *plaintext_length,
                   unsigned char *integrity_data)
{
    int i, j, k;                                /* Loop counters            */
    unsigned int n;                             /* Number of 64-bit blocks  */
    unsigned int t, tt;                         /* Step counters            */
    unsigned char *A;                           /* Integrity check register */
    unsigned char B[16];                        /* Buffer for encryption    */
    unsigned char *R;                           /* Pointer to register i    */

    /*
     * Ensure the plaintext length is valid (Note: "& 0x07" == "% 8")
     */
    if ((ciphertext_length & 0x07) || (!ciphertext_length))
    {
        return AESKW_BAD_PARAM;
    }

    /*
     * Determine the number of 64-bit blocks to process
     */
    n = (ciphertext_length-8) >> 3;

    /*
     * Assign A to be C[0] (first 64-bit block of the ciphertext)
     */
    A = B;
    memcpy(A, ciphertext, 8);

    /*
     * Perform the key wrap
     */
    memcpy(plaintext, ciphertext + 8, ciphertext_length - 8);
    for (j = 5, t = 6 * n; j >= 0; j--)
    {
        for (i = n, R = plaintext + ciphertext_length - 16;
             i >= 1;
             i--, t--, R -= 8)
        {
            for (k = 7, tt = t; (k >= 0) && (tt > 0); k--, tt >>= 8)
            {
                A[k] ^= (unsigned char) (tt & 0xFF);
            }
            memcpy(B + 8, R, 8);
            if (aes_ecb_decrypt(key, key_length, B, 16, B))
            {
                return AESKW_CIPHER_FAIL;
            }
            memcpy(R, B + 8, 8);
        }
    }

    /*
     * Set the ciphertext length value
     */
    *plaintext_length = ciphertext_length - 8;

    /*
     * If the integrity_data paramter is provided, return A[] to the caller
     * to perform integrity checking
     */
    if (integrity_data)
    {
        memcpy(integrity_data, A, 8);
    }
    else
    {
        /*
         * Perform integrity checking internally
         */
        print_hex("IV", A, 8);
        
        if (initialization_vector)
        {
            if (memcmp(initialization_vector, A, 8))
            {
                return AESKW_INTEGRITY_FAIL;
            }
        }
        else
        {
            if (memcmp(AES_Key_Wrap_Default_IV, A, 8))
            {
                return AESKW_INTEGRITY_FAIL;
            }
        }
    }

    return AESKW_OK;
}

int aes_key_unwrap_v2(const unsigned char *key,
                   unsigned int key_length,
                   const unsigned char *ciphertext,
                   unsigned int ciphertext_length,
                   const unsigned char *initialization_vector,
                   unsigned char *plaintext,
                   unsigned int *plaintext_length,
                   unsigned char *integrity_data)
{
    int i, j;                                  /* 修正：移除无用的k/t临时变量 */
    unsigned int n;                             /* 64位块数量 (R[1]~R[n]) */
    uint32_t t;                                 /* 标准定义的32位step计数器（足够容纳6*2^24） */
    unsigned char A[8];                         /* 独立的完整性校验寄存器（修复：不再指向B） */
    unsigned char B[16];                        /* 16字节加密缓冲区 */
    unsigned char *R;                           /* R[i]的指针 */
    int k;                                      /* 字节循环变量 */

    /* 1. 参数校验：密文长度必须是8的倍数且非空 */
    if ((ciphertext_length & 0x07) || (ciphertext_length < 8))  /* 修复：增加最小长度检查 */
    {
        return AESKW_BAD_PARAM;
    }

    /* 2. 计算64位块数量：n = (总长度-8)/8（减去C0） */
    n = (ciphertext_length - 8) >> 3;
    if (n == 0) {  /* 修复：确保至少有1个明文块 */
        return AESKW_BAD_PARAM;
    }

    /* 3. 初始化：A = C0（密文首8字节），R[1..n] = C1~Cn */
    memcpy(A, ciphertext, 8);                  /* 修复：A使用独立缓冲区 */
    memcpy(plaintext, ciphertext + 8, ciphertext_length - 8);

    /* 4. 执行标准的Key Unwrap核心逻辑（RFC 3394） */
    for (j = 5; j >= 0; j--)                   /* 外层循环：j从5到0 */
    {
        for (i = n; i >= 1; i--)               /* 内层循环：i从n到1 */
        {
            /* 4.1 计算t = n*j + i（标准定义的step值） */
            t = n * j + i;

            /* 4.2 将t转为8字节大端格式，与A逐字节异或（补0覆盖全部8字节） */
            for (k = 7; k >= 0; k--)           /* 修复：处理全部8字节，高位补0 */
            {
                A[k] ^= (unsigned char)(t & 0xFF);
                t >>= 8;
            }

            /* 4.3 拼接A + R[i]到B缓冲区（16字节） */
            memcpy(B, A, 8);                   /* 前8字节：A */
            R = plaintext + (i - 1) * 8;       /* 修复：直接计算R[i]的位置（更清晰） */
            memcpy(B + 8, R, 8);               /* 后8字节：R[i] */

            /* 4.4 AES-ECB解密（KEK解密16字节数据） */
            if (aes_ecb_decrypt(key, key_length, B, 16, B))
            {
                return AESKW_CIPHER_FAIL;
            }

            /* 4.5 拆分解密结果：A = B[0~7]，R[i] = B[8~15] */
            memcpy(A, B, 8);
            memcpy(R, B + 8, 8);
        }
    }

    /* 5. 设置明文长度（密文长度-8，即C1~Cn的长度） */
    *plaintext_length = ciphertext_length - 8;

    /* 6. 完整性校验 */
    if (integrity_data)
    {
        /* 输出完整性数据给调用方自行校验 */
        memcpy(integrity_data, A, 8);
    }
    else
    {
        /* 内部校验IV */
        print_hex("IV", A, 8);
        
        const unsigned char *expected_iv = initialization_vector ? 
                                          initialization_vector : 
                                          (const unsigned char*)AES_Key_Wrap_Default_IV;
        
        /* 修复：严格比较8字节IV */
        if (memcmp(expected_iv, A, 8) != 0)
        {
            return AESKW_INTEGRITY_FAIL;
        }
    }

    return AESKW_OK;
}


// 使用FIPS186-2算法生成伪随机数据
static int generate_fips186_2_random(unsigned char *buf, int len) 
{
    // 检查FIPS模式是否启用
    // if (FIPS_mode() != 1) {
    //     fprintf(stderr, "FIPS mode is not enabled\n");
    //     return 0;
    // }

    // 使用RAND_bytes生成随机数据（FIPS模式下符合规范）
    if (RAND_bytes(buf, len) != 1) {
        fprintf(stderr, "Failed to generate random data\n");
        ERR_print_errors_fp(stderr);
        return 0;
    }
    return 1;
}

static int SecurityEX_is_key_asdu(security_t *dp, Uint8 typeID)
{
    Uint8 num = dp->criticalAsduNum;

    if(num == 0) return 0;
    int i;
    for ( i = 0; i < num; i++)
    {
        /* code */
        if (KEY_ASDU[i] == typeID)
        {
            break;
        }
    }
    if(i == num) return 0;
    return 1;
}

static int SecurityEX_is_ex_asdu(Uint8 type)
{
    Uint8 num = sizeof(EX_ASDU) / sizeof(Uint8);
    if(num == 0) return 0;
    int i;
    for ( i = 0; i < num; i++)
    {
        /* code */
        if (EX_ASDU[i] == type)
        {
            break;
        }
    }
    if(i == num) return 0;
    return 1;
}

static int SecurityEX_asduType_map_len(Uint8 type)
{
    Uint8 len = 0;
    
    switch (type)
    {
    case ASDU_TYPE_60870_SIQ_NO_STAMP:              len = 1; break;
    case ASDU_TYPE_60870_DIQ_NO_STAMP:              len = 1; break;
    case ASDU_TYPE_60870_MEASUER_NORM_VAL:          len = 3; break;
    case ASDU_TYPE_60870_MEASUER_SCALE_VAL:         len = 3; break;
    case ASDU_TYPE_60870_MEASUER_FLOAT_VAL:         len = 5; break;
    case ASDU_TYPE_60870_SIQ_WITH_STAMP:            len = 8; break;
    case ASDU_TYPE_60870_DIQ_WITH_STAMP:            len = 8; break;
    case ASDU_TYPE_60870_CMD_SP:                    len = 1; break;
    case ASDU_TYPE_60870_CMD_DP:                    len = 1; break;
    case ASDU_TYPE_60870_CMD_NORM:                  len = 3; break;
    case ASDU_TYPE_60870_CMD_FLOAT:                 len = 5; break;
    case ASDU_TYPE_60870_INIT_FINISHED:             len = 0; break;
    case ASDU_TYPE_60870_CALL_ALL:                  len = 1; break;
    case ASDU_TYPE_60870_COUNTER_CALL:              len = 1; break;
    case ASDU_TYPE_60870_TIME_SYNC:                 len = 7; break;
    case ASDU_TYPE_60870_TEST:                      len = 2; break;
    case ASDU_TYPE_60870_RESET_PROG:                len = 1; break;
    default:break;
    }
    return len;
}

#if 0
void SecurityEX_err_action(security_t *dp, enum ASDU_PROC_ERR errcode)
{
    struct asdu_ex newASDU;

    switch (errcode)
    {
    case PROC_NOERR:        
    {
        log_trace("NOT ERROR");
        break;
    }
    case PROC_USR_INVALID:
    {
        dp->key_asdu_valid = 1;   //丢弃asdu
        dp->discard_msg_cnt ++;         //增加丢弃统计值
        break;
    }
    case PROC_MAC_INVALID:
    {
        dp->reply_timer_startup = 0;     //停止回复定时器
        dp->reply_timer_interval = dp->app->p_data->auth_reply_timeout/TIMER_TICK;  //复位回复超时时间
        dp->key_asdu_valid = 0;   //丢弃待认证的asdu
        dp->discard_msg_cnt ++;         //增加丢弃统计值

        //使能了错误消息发送并且错误消息发送计数没有超过最大值
        if ((dp->app->p_data->err_msg_enable == 1) && (dp->snd_err_cnt <= dp->app->p_data->snd_err_msg_threshold))
        {
            /* code */
            dp->snd_err_cnt ++;
            dp->err_msg = ERR_MSG_DEF[ERROR_AUTH_FAIL];
            makeASDU87_security_ex(dp, 1, ASDU_COT_60870_AUTH, dp->app->addr_device, &newASDU);
            SecurityEX_send_asdu(dp, &newASDU);
        }
        //如果身份认证错误次数不超过最大值
        if (dp->auth_failure_cnt <= dp->app->p_data->auth_fail_threshold)
        {
            /* code */
            dp->auth_failure_cnt ++;
        }
        else
        {
            //身份认证次数超阈值，发统计报告



            //身份认证更新密钥次数不超过阈值
            if(dp->auth_rekey <= dp->app->p_data->auth_fail_update_key_threshold)
            {
                dp->auth_failure_cnt = 0;   //重置认证错误计数器
                dp->auth_rekey ++;      
                dp->key_status = KS_KST_AUTH_FAIL;  //设置会话密钥状态
            }
            else
            {
                dp->auth_failure_cnt = 0;
                //关闭TCP连接
            }
        }
        break;
    }
    case PROC_RSC_NOT_RECOGNIZED:
    case PROC_CSQ_NOT_MATCH:
    {
        dp->key_asdu_valid = 0;   //丢弃ASDU
        dp->discard_msg_cnt ++;
        break;
    }
    case PROC_INVALID_MAL:
    {
        dp->key_asdu_valid = 0;   //丢弃ASDU
        dp->discard_msg_cnt ++;
        
        //使能了错误消息发送并且错误消息发送计数没有超过最大值
        if ((dp->app->p_data->err_msg_enable == 1) && (dp->snd_err_cnt <= dp->app->p_data->snd_err_msg_threshold))
        {
            dp->snd_err_cnt ++;
            dp->err_msg = ERR_MSG_DEF[ERROR_NOT_ALLOW_HMAC_ALGORITHM];
            makeASDU87_security_ex(dp, 1, ASDU_COT_60870_AUTH, dp->app->addr_device, &newASDU);
            SecurityEX_send_asdu(dp, &newASDU);
        }
        break;
    }
    default:
        break;
    }
}
#endif


static int SecurityEX_reset(security_t *dp)
{
    dp->key_status = KS_KST_NOT_INIT;
    return 0;
}

// 解析CP56Time2a格式的7字节数据
static int parse_cp56time2a(const Uint8 *data, CP56Time *time) {
    // 检查输入有效性
    if (data == NULL || time == NULL) {
        return -1;
    }
    
    // 解析毫秒 (2字节)
    time->milliseconds = (data[0] & 0xFF) | ((data[1] & 0x0F) << 8);
    if (time->milliseconds >= 1000) {
        return -2; // 毫秒值无效
    }
    
    // 解析秒和分钟 (1字节)
    time->seconds = ((data[2] & 0x0F) << 2) | ((data[3] >> 6) & 0x03);
    time->minutes = (data[2] & 0xF0) >> 4;
    if (time->seconds >= 60 || time->minutes >= 60) {
        return -3; // 秒或分钟值无效
    }
    
    // 解析小时和日期 (1字节)
    time->hours = data[3] & 0x3F;
    time->day = (data[4] & 0xF8) >> 3;
    if (time->hours >= 24 || time->day < 1 || time->day > 31) {
        return -4; // 小时或日期值无效
    }
    
    // 解析月份和年份 (1字节)
    time->month = (data[4] & 0x07) << 1 | (data[5] >> 7 & 0x01);
    time->year = data[5] & 0x7F;
    if (time->month < 1 || time->month > 12) {
        return -5; // 月份值无效
    }
    
    // 解析标志位 (1字节)
    time->valid = (data[6] & 0x80) ? 1 : 0;
    time->summer_time = (data[6] & 0x02) ? 1 : 0;
    
    return 0; // 解析成功
}


/**
 * 生成CP56Time2a时标
 * @param time2a 输出参数，存储生成的CP56Time2a时标
 * @return 0成功，-1失败
 */
// 生成精确到毫秒的CP56时标
void generate_cp56_timestamp_ms(Uint8* buffer) {
    struct timeval tv;
    struct tm *time_info;
    
    // 获取精确到微秒的系统时间
    gettimeofday(&tv, NULL);
    
    // 转换为本地时间结构
    time_info = localtime(&tv.tv_sec);
    // log_trace("[%d-%d-%d %d:%d:%d]", time_info->tm_year, time_info->tm_mon+1, time_info->tm_mday, time_info->tm_hour, time_info->tm_min, time_info->tm_sec);
    
    // 计算当前分钟内的毫秒数 (0-59999)
    Uint16 milliseconds = time_info->tm_sec * 1000 + tv.tv_usec / 1000;

    /*毫秒值*/
    buffer[0] = milliseconds & 0xFF;
    buffer[1] = (milliseconds >> 8) & 0x0F;

    /*分钟值*/
    buffer[2] = time_info->tm_min & 0x3f;

    /*小时值*/
    buffer[3] = time_info->tm_hour & 0x1f;
    
    // 字节5: 日 + 标志位
    buffer[4] = time_info->tm_mday;         // 日(1-31)
    buffer[4] |= (time_info->tm_isdst > 0) << 5;  // 夏令时标志(1=夏令时)
    // 有效标志位(bit7)默认为0(有效)
    
    // 字节6: 月
    buffer[5] = time_info->tm_mon + 1;      // 月份(1-12)
    
    // 字节7: 年(后两位)
    buffer[6] = (time_info->tm_year % 100); // 自2000年起的年份
}


static void SecurityEX_send_asdu(security_t *dp, struct asdu_ex *asdu)
{
    Uint16 pos = 0;
    Uint16 offset = 0;
    OBJ_ASDU_60870   newasdu;
    QUEUE_ASDU_60870 *asduQueue = &dp->app->queue_asdu;
    Uint8 one_frame = 1;
    Uint32 val = 0;
    Uint8 asc = 0;          //ASDU分段控制字段
    Uint8 segment_cnt = 0;  //分片发送数量
    int i;

    log_trace("asdu->payload_len [%d]", asdu->payload_len);
    while ((asdu->payload_len - offset) > 0)
    {
        /* code */
        memset(&newasdu, 0, sizeof(newasdu));
        newasdu.type = asdu->ti;
        newasdu.vsq = asdu->vsq;
        pos = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof;
        val = asdu->cot;
        pushUINT32ToUINT8Buff(val, &newasdu.val[pos-2], ASDU_EX_DEF_ATTR.COT_sizeof);    //传送原因
        pos += ASDU_EX_DEF_ATTR.COT_sizeof;
        
        val = asdu->ca;
        pushUINT32ToUINT8Buff(val, &newasdu.val[pos-2], ASDU_EX_DEF_ATTR.CA_sizeof);     //公共地址
        pos += ASDU_EX_DEF_ATTR.CA_sizeof;

        dp->asn++;
        asc = ((dp->asn & 0x3f) % 64);
        log_trace("asc[%d]", asc);

        if ((asdu->payload_len - offset) > dp->app->p_data->segment_len)        //需要分段传输
        {
            log_trace("ASDU is sent in segments.");
            segment_cnt++;
            if(one_frame == 1)
            {
                SET_FIR(asc);
                RESET_FIN(asc);
                one_frame = 0;
            }
            else
            {
                RESET_FIR(asc);
                RESET_FIN(asc);
            }
            
            if((newasdu.type != S_KR_NA_1) && (newasdu.type != S_IT_TC_1)) 
            {
                log_trace("asc[0x%x]", asc);
                pushUINT32ToUINT8Buff(asc, &newasdu.val[pos-2], ASDU_EX_DEF_ATTR.ASC_sizeof);
                pos += ASDU_EX_DEF_ATTR.ASC_sizeof;
            }
            for ( i = 0; i < dp->app->p_data->segment_len; i++)
            {
                newasdu.val[pos-2] = asdu->payload[i + offset];
                pos ++;
            }
            offset += dp->app->p_data->segment_len;
        }
        else       
        {
            if((one_frame == 1) && (segment_cnt == 0))
            {
                SET_FIR(asc);
                SET_FIN(asc);
            }
            else
            {
                segment_cnt++;
                RESET_FIR(asc);
                SET_FIN(asc);
            }
            
            if((newasdu.type != S_KR_NA_1) && (newasdu.type != S_IT_TC_1)) 
            {
                log_trace("asc[0x%x]", asc);
                pushUINT32ToUINT8Buff(asc, &newasdu.val[pos-2], ASDU_EX_DEF_ATTR.ASC_sizeof);
                pos += ASDU_EX_DEF_ATTR.ASC_sizeof;
            }
            for ( i = 0; i < (asdu->payload_len - offset); i++)
            {
                newasdu.val[pos-2] = asdu->payload[i + offset];
                pos ++;
            }
            offset += (asdu->payload_len - offset);
        }
        newasdu.len = pos;      //asdu总长度
        log_trace("newasdu.len [%d] segment_cnt [%d]", newasdu.len, segment_cnt);
        // print_hex("asdu format >>", &newasdu.type, newasdu.len);
        switch (newasdu.type)
        {
        case S_CH_NA_1:
        {
            if(segment_cnt <= 1)    //第一帧
            {
                dp->tx_challenge_msg_len = 0;
                memcpy(dp->tx_challenge_msg, &newasdu.type, newasdu.len);      
                dp->tx_challenge_msg_len = newasdu.len;
            }
            else
            {
                Uint8 pt = ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof + ASDU_EX_DEF_ATTR.ASC_sizeof;
                memcpy(&dp->tx_challenge_msg[dp->tx_challenge_msg_len], &newasdu.val[pt], newasdu.len - pt - 2);
                dp->tx_challenge_msg_len += (newasdu.len - pt - 2);
            }
            break;
        }
        default:
            break;
        }
        newasdu.priority = APDU_PRIORITY_SA_PROC;
        
        log_trace("[ +++ TX ] typeID: %d  vsq: %d", newasdu.type, newasdu.vsq);
        print_hex("", &newasdu.val[0], newasdu.len - 2);
        pushAsduToSendQueue_60870(&newasdu, asduQueue);
    }
}

static int SecurityEX_recv_asdu(security_t *dp, OBJ_ASDU_60870 *asdu, Uint8 status)
{
    Uint8 pos = 0;
    Uint8 asc = 0;        //分段控制字段
    Uint8 recv_fini = SEG_RECV_STATUS_WAIT;  
    Uint8 last_seq, cur_seq, seq_is_order;

    pos = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof + ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof;
    asc = asdu->val[pos - 2];
    log_trace("asc[%d] \n", asc);

    /* code */
    log_trace("cur_status[%d]", dp->cur_status);
    switch (dp->cur_status)
    {
    case IDLE:                  //空闲状态
    {
        if(CHECK_FIR(asc) == 0) //FIR错误，丢弃分段
        {
            log_trace("FIR IS ZERO, discard segment");
            recv_fini = SEG_RECV_STATUS_INVALID;
        }
        else if ((CHECK_FIN(asc) == 0x80) && (CHECK_FIR(asc) == 0x40))    //仅一帧报文
        {
            log_trace("Only one frame of message.");
            dp->asduBuff.num = 0;   //清空asdu缓冲区
            dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区中
            recv_fini = SEG_RECV_STATUS_DONE;
        }
        else if ((CHECK_FIR(asc) == 0x40) && (CHECK_FIN(asc) == 0))    //第一帧报文
        {
            dp->asduBuff.num = 0;   //清空asdu缓冲区
            dp->asduBuff.asdu[dp->asduBuff.num] = *asdu;  //收到的asdu存放到将缓冲区中
            dp->asduBuff.num++;
            dp->cur_status = ASSEMBLY;  //转换状态

            // struct timeval tv;
            // gettimeofday(&tv, NULL);
            // dp->segment_frame_startTimestamp = tv.tv_sec * 1000 + tv.tv_usec / 1000;

            log_trace("The first frame of message, entry ASSEMBLY STATUS");
        }
        break;
    }
    case ASSEMBLY:              //组装状态
    {
        log_trace("asdu_num: %d pos: %d  LAST ASC: %d", dp->asduBuff.num, pos, dp->asduBuff.asdu[dp->asduBuff.num-1].val[pos-2]);
        last_seq = dp->asduBuff.asdu[dp->asduBuff.num-1].val[pos-2] & 0x3f;
        cur_seq = asc & 0x3f;
        log_trace("last_seq[%d] cur_seq[%d] \n", last_seq, cur_seq);

        if((CHECK_FIR(asc) == 0x40) && (CHECK_FIN(asc) == 0))  /*如果在组装状态下再次收到FIR=1,则重新用这个作为第一个分片*/
        {
            dp->asduBuff.num = 0;   //清空asdu缓冲区
            dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区中
            log_trace("Re-receive the first fragment.");
        }
        else if((CHECK_FIR(asc) == 0) && (CHECK_FIN(asc) == 0x80))      /*分片的最后一个段*/
        {   
            if(SecurityEX_DUI_match(dp, asdu) != 1)
            {
                log_trace("DUI not match, discard segment, entry IDLE STATUS \n");
                dp->asduBuff.num = 0;
                dp->cur_status = IDLE;
            }
            else if(SecurityEX_asdu_same(&dp->asduBuff.asdu[dp->asduBuff.num - 1], asdu) == 1)
            {
                log_trace("asdu same, discard segment, continued \n");
                asdu->reserved = 0x44; //设置为无效帧
            }
            else if((SecurityEX_asdu_seq_is_order(last_seq,cur_seq) != 1) && (SecurityEX_asdu_same(&dp->asduBuff.asdu[dp->asduBuff.num - 1], asdu) == 0))
            {
                log_trace("asdu seq not order and asdu not same, discard segment, entry IDLE STATUS\n");
                dp->asduBuff.num = 0;
                dp->cur_status = IDLE;
            }
            else
            {
                log_trace("The last frame of message.");
                dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
                dp->cur_status = IDLE;
                recv_fini = SEG_RECV_STATUS_DONE;
            }

            // struct timeval tv;
            // gettimeofday(&tv, NULL);
            // time_t now = tv.tv_sec * 1000 + tv.tv_usec / 1000;  
            // if((now - dp->segment_frame_startTimestamp) > dp->app->p_data->auth_reply_timeout)
            // {
            //     log_trace("auth_reply_timeout, discard segment, entry IDLE STATUS \n");
            //     dp->asduBuff.num = 0;
            //     dp->cur_status = IDLE;
            //     recv_fini = SEG_RECV_STATUS_INVALID;
            // }
        }
        else if ((CHECK_FIR(asc) == 0) && (CHECK_FIN(asc) == 0))   /*分片的中间段*/
        {
            log_trace("The middle frame of message.");

            if(SecurityEX_DUI_match(dp, asdu) != 1)
            {
                log_trace("DUI not match, discard segment, entry IDLE STATUS \n");
                dp->asduBuff.num = 0;
                dp->cur_status = IDLE;
                recv_fini = SEG_RECV_STATUS_INVALID;
            }
            else if(SecurityEX_asdu_same(&dp->asduBuff.asdu[dp->asduBuff.num - 1], asdu) == 1)
            {
                log_trace("asdu same, discard segment, continued \n");
                asdu->reserved = 0x44; //设置为无效帧
            }
            else if((SecurityEX_asdu_seq_is_order(last_seq,cur_seq) != 1) && (SecurityEX_asdu_same(&dp->asduBuff.asdu[dp->asduBuff.num - 1], asdu) == 0))
            {
                log_trace("asdu seq not order and asdu not same, discard segment, entry IDLE STATUS\n");
                dp->asduBuff.num = 0;
                dp->cur_status = IDLE;
                recv_fini = SEG_RECV_STATUS_INVALID;
            }
            else
            {
                log_trace("append segment");
                if(dp->asduBuff.num < 64)
                    dp->asduBuff.asdu[dp->asduBuff.num ++] = *asdu;
            }
        }
        else
        {
            log_trace("asc type not support, discard segment \n");  
        }

#if 0
        if ((CHECK_FIR(asc) == 0) && (SecurityEX_DUI_match(dp, asdu) != 1))
        {
            /* 如果不是多段中的第一个，并且和第一个段的DUI不匹配，则丢弃该段和之前的段，切换到空闲状态 */
            log_trace("DUI not match, discard segment \n");
            dp->asduBuff.num = 0;
            dp->cur_status = IDLE;
        }
        else if ((CHECK_FIR(asc) == 0) && ((SecurityEX_asdu_same(&dp->asduBuff.asdu[dp->asduBuff.num - 1], asdu) == 0)))
        {
            /* FIR=0并且和上一帧报文不是完成相同，可能是来自另一个系列，丢弃该帧和之前的帧,并转换状态到空闲 */
            log_trace("asdu not same, discard segment \n");
            dp->asduBuff.num = 0;
            dp->cur_status = IDLE;
        }
        else if ((CHECK_FIN(asc) == 0) && (CHECK_FIR(asc) == 0) && (SecurityEX_asdu_seq_is_order(last_seq,cur_seq) == 1))
        {
            /* FIR=0和FIN=0,并且分段序号是有序的，则放到asdu缓冲区，状态不变*/
            log_trace("asdu seq is order, put into asduBuff \n");
            dp->asduBuff.num %= 64;
            dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
        }
        else if ((CHECK_FIR(asc) == 0) && (CHECK_FIN(asc) != 0) && (SecurityEX_asdu_seq_is_order(last_seq,cur_seq) == 1))
        {
            /* FIR=0和FIN=1并且分段是有序的，这是最后一帧，切换状态到空闲 */
            log_trace("asdu seq is order, put into asduBuff \n");
            dp->asduBuff.num %= 64;
            dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
            dp->cur_status = IDLE;
            recv_fini = 1;
        }
        else if ((CHECK_FIR(asc) == 0) && (SecurityEX_asdu_seq_is_order(last_seq,cur_seq) == 0))
        {
            /* ASN无序，丢弃该段和之前去全部段，切换状态到空闲 */
            log_trace("asdu seq is not order, discard segment \n");
            dp->asduBuff.num = 0;
            dp->cur_status = IDLE;
        }
        else if ((CHECK_FIR(asc) == 1) && (CHECK_FIN(asc) == 0))
        {
            /* 多个片段中的第一个，清空原缓冲区，状态不变 */
            log_trace("The first frame of message.");
            dp->asduBuff.num = 0;
             dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
        }
        else if ((CHECK_FIN(asc) != 0) && (CHECK_FIR(asc) != 0))
        {
            /* 清空缓冲区，整个分段仅一个asdu,切换状态到空闲 */
            log_trace("The last frame of message.");
            dp->asduBuff.asdu[dp->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
            dp->cur_status = IDLE;
            recv_fini = 1;
        }
        else
        {
            log_trace("ase unknow");
        }
#endif
        break;
    }
    default:
        break;
    }

    return recv_fini;
}


static void SecurityEX_assembly_asdu(security_t *dp, struct asdu_ex *asdu)
{   
    struct asdu_ex *newAsdu = asdu;
    int i;
    Uint16 pos = 0;
    newAsdu->payload_len = 0;

    newAsdu->ti = dp->asduBuff.asdu[0].type;
    log_trace("ti[0x%02x]", newAsdu->ti);

    newAsdu->vsq = dp->asduBuff.asdu[0].vsq;
    pos += ASDU_EX_DEF_ATTR.TI_sizeof;
    pos += ASDU_EX_DEF_ATTR.VSQ_sizeof;
    log_trace("vsq[0x%02x]", newAsdu->vsq);

    newAsdu->cot = getUINT32FromUINT8Buff(&dp->asduBuff.asdu[0].val[pos-2], ASDU_EX_DEF_ATTR.COT_sizeof);  //传送原因
    log_trace("cot[0x%02x]", newAsdu->cot);

    pos += ASDU_EX_DEF_ATTR.COT_sizeof;
    newAsdu->ca = getUINT32FromUINT8Buff(&dp->asduBuff.asdu[0].val[pos-2], ASDU_EX_DEF_ATTR.CA_sizeof);    //公共地址
    pos += ASDU_EX_DEF_ATTR.CA_sizeof;
    log_trace("ca[0x%02x]", newAsdu->ca);

    newAsdu->segment = getUINT32FromUINT8Buff(&dp->asduBuff.asdu[0].val[pos-2], ASDU_EX_DEF_ATTR.ASC_sizeof);    //分段控制
    pos += ASDU_EX_DEF_ATTR.ASC_sizeof;
    log_trace("segment[0x%02x]", newAsdu->segment);

    Uint16 len;
    log_trace("asduBuff.num[%d]", dp->asduBuff.num);
    char prefix[32];
    for ( i = 0; i < dp->asduBuff.num; i++)
    {
        len = dp->asduBuff.asdu[i].len-7;   //减去7个字节的消息头
        sprintf(prefix, "segment%02d:", i);
        print_hex(prefix,&dp->asduBuff.asdu[i].val[pos-2], len);
        memcpy(&newAsdu->payload[newAsdu->payload_len], &dp->asduBuff.asdu[i].val[pos-2], len); //从分段控制字段后一个字节开始
        newAsdu->payload_len += len;
        newAsdu->payload_len %= MAX_LEN_PAYLOAD_DATA;
    }
}


static int SecurityEX_asdu_same(OBJ_ASDU_60870 *asdu1, OBJ_ASDU_60870 *asdu2)
{
    int i;
    char *p1 = (char *)asdu1;
    char *p2 = (char *)asdu2;
    char asdu1Sum = getCheckSum(p1, asdu1->len);
    char asdu2Sum = getCheckSum(p2, asdu2->len);
    log_trace("asdu1Sum[0x%02x], asdu2Sum[0x%02x]", asdu1Sum, asdu2Sum);

    if(asdu1Sum == asdu2Sum)
    {
        return 1;
    }
    return 0;
}

static int SecurityEX_asdu_seq_is_order(Uint8 last_seq, Uint8 cur_seq)
{   
    //确保输入的序号在0~63范围内（模64处理，防止非法输入）
    uint8_t last = last_seq % 64;
    uint8_t cur = cur_seq % 64;

    // 判断是否是模64连续
    // 情况1：正常连续（last+1 == cur）
    // 情况2：边界连续（last=63，cur=0）
    if (((last + 1) % 64) == cur)
    {
        return 1;  // 连续
    }
    else
    {
        return 0;  // 不连续
    }
}

static int SecurityEX_DUI_match(security_t *dp, OBJ_ASDU_60870 *asdu)
{
    Uint8 match = 0;
    Uint16 first_segment_cot,cot;
    
    Uint8 pt_cot = dp->app->str_asdu.pt_cot;
    Uint8 len_cot = dp->app->str_asdu.len_cot;
    first_segment_cot = getUINT32FromUINT8Buff(&dp->asduBuff.asdu[0].val[pt_cot], len_cot);
    cot = getUINT32FromUINT8Buff(&asdu->val[pt_cot], len_cot);

    Uint8 pt_caa = dp->app->str_asdu.pt_com_addr;
    Uint8 len_caa = dp->app->str_asdu.len_com_addr;
    Uint32 first_segment_caa = getUINT32FromUINT8Buff(&dp->asduBuff.asdu[0].val[pt_caa], len_caa);
    Uint32 cot_caa = getUINT32FromUINT8Buff(&asdu->val[pt_caa], len_caa);

    if ((dp->asduBuff.asdu[0].type == asdu->type) && 
        (dp->asduBuff.asdu[0].vsq == asdu->vsq) && 
        (first_segment_cot == cot) &&
        (first_segment_caa == cot_caa))
    {
        match = 1;
    }
    return match;
}

static Uint8  SecurityEX_parseCriticalASDU(char *criticalAsdu, Uint8 *output)
{
    if((criticalAsdu == NULL) || (output == NULL))
    {
        return;
    }   

    log_trace("criticalAsdu[%s]", criticalAsdu);

    char* token;  // 存储每次分割出的子串
    Uint8 count = 0;

    // 第一次调用strtok：传入原始字符串和分隔符
    token = strtok(criticalAsdu, ",");
    while (token != NULL) {
        // 将子串转换为整数并存储
        output[count++] = atoi(token);
        // 后续调用：第一个参数传NULL，继续分割剩余部分
        token = strtok(NULL, ",");
    }
    return count;
}


static void SecurityEX_AuthStataHandler(security_t *dp)
{
    OBJ_ASDU_60870 asdu;

    /*意外消息统计*/
    if (((dp->unexpectedMsgCnt == dp->app->p_data->unexpected_msg_threshold) && dp->unexpectedMsgCntOver != 1) ||
        ((dp->unexpectedMsgCnt > 0) && (dp->lastUnexpectedMsgCnt < dp->unexpectedMsgCnt) && (dp->unexpectedMsgCnt % dp->app->p_data->unexpected_msg_threshold == 0)) 
       )
    {
        log_trace("Unexpected message counter exceeds threshold.");
        dp->unexpectedMsgCntOver = 1;
        dp->lastUnexpectedMsgCnt = dp->unexpectedMsgCnt;

        SecurityStatInfo info;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_unexpectedStatistic;
        info.bcr.counter_reading = dp->unexpectedMsgCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->unexpectedMsgCnt = 0;
        // writeOutVarVal((void*)&dp->unexpectedMsgCnt);
    }
    else if(dp->unexpectedMsgCnt < dp->app->p_data->unexpected_msg_threshold)
    {
        dp->unexpectedMsgCntOver = 0;
        dp->lastUnexpectedMsgCnt = 0;
    }

    /*授权失败统计*/
    
    /*认证失败统计*/
    if (((dp->authenFailCnt == dp->app->p_data->auth_fail_threshold) && (dp->authenFailCntOver != 1)) || 
        ((dp->authenFailCnt > 0) && (dp->lastAuthenFailCnt < dp->authenFailCnt) && (dp->authenFailCnt % dp->app->p_data->auth_fail_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Authentication failure counter exceeds threshold.");
        dp->authenFailCntOver = 1;
        dp->lastAuthenFailCnt = dp->authenFailCnt;
        
        SecurityStatInfo info;
        // dp->authenFailHis += dp->authenFailCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_authFailStatistic;
        info.bcr.counter_reading = dp->authenFailCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->authenFailCnt = 0;
        // writeOutVarVal((void*)&dp->authenFailCnt);
    }
    else if(dp->authenFailCnt < dp->app->p_data->auth_fail_threshold)
    {
        dp->authenFailCntOver = 0;
        dp->lastAuthenFailCnt = 0;
    }

#if 0
    /*应答超时统计*/
    if (((dp->replyTimeoutCnt == dp->app->p_data->reply_timeout_threshold) && dp->replyTimeoutCntOver != 1) || 
        ((dp->replyTimeoutCnt > 0) && (dp->lastReplyTimeoutCnt < dp->replyTimeoutCnt) && (dp->replyTimeoutCnt % dp->app->p_data->reply_timeout_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Response timeout counter exceeds threshold.");
        dp->replyTimeoutCntOver = 1;
        dp->lastReplyTimeoutCnt = dp->replyTimeoutCnt;

        SecurityStatInfo info;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_replyTimeoutStatistic;
        info.bcr.counter_reading = dp->replyTimeoutCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);

        // dp->key_status = KS_KST_COMM_FAIL;
        // dp->replyTimeoutCnt = 0;
        // writeOutVarVal((void*)&dp->replyTimeoutCnt);
    }
    else if(dp->replyTimeoutCnt < dp->app->p_data->reply_timeout_threshold)
    {
        dp->replyTimeoutCntOver = 0;
        dp->lastReplyTimeoutCnt = 0;
    }
#endif

    /*因认证失败更改会话密钥统计*/
    if (((dp->rekeyDueToAuthenFailCnt == dp->app->p_data->auth_fail_update_key_threshold) && (dp->rekeyDueToAuthenFailCntOver != 1)) || 
        ((dp->rekeyDueToAuthenFailCnt > 0) && (dp->lastRekeyDueToAuthenFailCnt < dp->rekeyDueToAuthenFailCnt) && (dp->rekeyDueToAuthenFailCnt % dp->app->p_data->auth_fail_update_key_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Authentication failure update session key counter exceeds threshold.");
        dp->rekeyDueToAuthenFailCntOver = 1;
        dp->lastRekeyDueToAuthenFailCnt = dp->rekeyDueToAuthenFailCnt;

        SecurityStatInfo info;
        dp->rekeyDueToAuthenFailHis += dp->rekeyDueToAuthenFailCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_authFailRekeyStatistic;
        info.bcr.counter_reading = dp->rekeyDueToAuthenFailCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->rekeyDueToAuthenFailCnt = 0;
        // writeOutVarVal((void*)&dp->rekeyDueToAuthenFailCnt);
    }
    else if(dp->rekeyDueToAuthenFailCnt < dp->app->p_data->auth_fail_update_key_threshold)
    {
        dp->rekeyDueToAuthenFailCntOver = 0;
        dp->lastRekeyDueToAuthenFailCnt = 0;
    }
    
    /*总发送消息数统计*/
    if (((dp->totalMsgSendCnt == dp->app->p_data->total_snd_msg_threshold) && (dp->lastTotalMsgSendCntOver != 1)) || 
        ((dp->totalMsgSendCnt > 0) && (dp->lastTotalMsgSendCnt < dp->totalMsgSendCnt) && (dp->totalMsgSendCnt % dp->app->p_data->total_snd_msg_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Total sent message counter exceeds threshold.");
        SecurityStatInfo info;
        dp->lastTotalMsgSendCntOver = 1;
        dp->totalMsgSendHis += dp->totalMsgSendCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_totalSendMsgStatistic;
        info.bcr.counter_reading = dp->totalMsgSendCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->totalMsgSendCnt = 0;
        //writeOutVarVal((void*)&dp->totalMsgSendCnt);
    }

    /*总的接收消息数统计*/
    if (((dp->totalMsgRecvCnt == dp->app->p_data->total_rcv_msg_threshold) && (dp->lastTotalMsgRecvCntOver != 1)) || 
        ((dp->totalMsgRecvCnt > 0) && (dp->lastTotalMsgRecvCnt < dp->totalMsgRecvCnt) && (dp->totalMsgRecvCnt % dp->app->p_data->total_rcv_msg_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Total received message counter exceeds threshold.");
        SecurityStatInfo info;

        dp->lastTotalMsgRecvCntOver = 1;

        dp->totalMsgRecvHis = dp->totalMsgRecvCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_totalRecvMsgStatistic;
        info.bcr.counter_reading = dp->totalMsgRecvCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->totalMsgRecvCnt = 0;
        //writeOutVarVal((void*)&dp->totalMsgRecvCnt);
    }

    /*关键消息发送统计*/
    if (((dp->criticalMsgSendCnt == dp->app->p_data->snd_key_asdu_threshold) && (dp->lastCriticalMsgSendCntOver != 1)) || 
        ((dp->criticalMsgSendCnt > 0) && (dp->lastCriticalMsgSendCnt < dp->criticalMsgSendCnt) && (dp->criticalMsgSendCnt % dp->app->p_data->snd_key_asdu_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Critical message sent counter exceeds threshold.");
        SecurityStatInfo info;
        dp->lastCriticalMsgSendCntOver = 1;
        dp->criticalMsgSendHis += dp->criticalMsgSendCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_SendCriticalMsgStatistic;
        info.bcr.counter_reading = dp->criticalMsgSendCnt;
        info.bcr.sequence_notation.all = 0;
        log_trace("info.bcr.counter_reading[%d]", info.bcr.counter_reading);
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->criticalMsgSendCnt = 0;
        //writeOutVarVal((void*)&dp->criticalMsgSendCnt);
    }

    /*关键消息接收统计*/
    if (((dp->criticalMsgRecvCnt == dp->app->p_data->rcv_key_asdu_threshold) && (dp->lastCriticalMsgRecvCntOver != 1)) || 
        ((dp->criticalMsgRecvCnt > 0) && (dp->lastCriticalMsgRecvCnt < dp->criticalMsgRecvCnt) && (dp->criticalMsgRecvCnt % dp->app->p_data->rcv_key_asdu_threshold == 0)) 
       )
    {
        /* code */
        log_trace("Critical message received counter exceeds threshold.");
        SecurityStatInfo info;
        dp->lastCriticalMsgRecvCntOver = 1;
        dp->criticalMsgRecvHis += dp->criticalMsgRecvCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_RecvCriticalMsgStatistic;
        info.bcr.counter_reading = dp->criticalMsgRecvCnt;
        info.bcr.sequence_notation.all = 0;
        log_trace("info.bcr.counter_reading[%d]", info.bcr.counter_reading);
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->criticalMsgRecvCnt = 0;
        //writeOutVarVal((void*)&dp->criticalMsgRecvCnt);
    }

    /*丢弃消息统计*/
    if (((dp->discardedMsgCnt == dp->app->p_data->discard_msg_threshold) && (dp->discardedMsgCntOver != 1)) || 
        ((dp->discardedMsgCnt > 0) && (dp->lastDiscardedMsgCnt < dp->discardedMsgCnt) && (dp->discardedMsgCnt % dp->app->p_data->discard_msg_threshold == 0))
       )
    {
        /* code */
        log_trace("Discarded message counter exceeds threshold.");
        dp->discardedMsgCntOver = 1;
        dp->lastDiscardedMsgCnt = dp->discardedMsgCnt;

        SecurityStatInfo info;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_discardMsgStatistic;
        info.bcr.counter_reading = dp->discardedMsgCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->discardedMsgCnt = 0;
        // writeOutVarVal((void*)&dp->discardedMsgCnt);
    }
    else if (dp->discardedMsgCnt < dp->app->p_data->discard_msg_threshold)
    {
        dp->discardedMsgCntOver = 0;
        dp->lastDiscardedMsgCnt = 0;
    }

    /*发送错误消息统计*/
    if (((dp->errorMsgSendCnt == dp->app->p_data->snd_err_msg_threshold) && (dp->errorMsgSendCntOver != 1)) || 
        ((dp->errorMsgSendCnt > 0) && (dp->lastErrorMsgSendCnt < dp->errorMsgSendCnt) && (dp->errorMsgSendCnt % dp->app->p_data->snd_err_msg_threshold == 0))
       )
    {
        /* code */
        log_trace("Error message sending counter exceeds threshold.");
        dp->errorMsgSendCntOver = 1;
        dp->lastErrorMsgSendCnt = dp->errorMsgSendCnt;

        SecurityStatInfo info;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_SendErrorMsgStatistic;
        info.bcr.counter_reading = dp->errorMsgSendCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->errorMsgSendCnt = 0;
        // writeOutVarVal((void*)&dp->errorMsgSendCnt);
    }
    else if (dp->errorMsgSendCnt < dp->app->p_data->snd_err_msg_threshold)
    {
        dp->errorMsgSendCntOver = 0;
        dp->lastErrorMsgSendCnt = 0;
    }

    /*错误消息接收统计*/
    if (((dp->errorMsgRecvCnt == dp->app->p_data->rcv_err_msg_threshold) && (dp->errorMsgRecvCntOver != 1)) || 
        ((dp->errorMsgRecvCnt > 0) && (dp->lastErrorMsgRecvCnt < dp->errorMsgRecvCnt) && (dp->errorMsgRecvCnt % dp->app->p_data->rcv_err_msg_threshold == 0))
       )
    {
        /* code */
        log_trace("Error message receiving counter exceeds threshold.");
        dp->errorMsgRecvCntOver = 1;
        dp->lastErrorMsgRecvCnt = dp->errorMsgRecvCnt;

        SecurityStatInfo info;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_RecvErrorMsgStatistic;
        info.bcr.counter_reading = dp->errorMsgRecvCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->errorMsgRecvCnt = 0;
        // writeOutVarVal((void*)&dp->errorMsgRecvCnt);
    }
    else if (dp->errorMsgRecvCnt < dp->app->p_data->rcv_err_msg_threshold)
    {
        dp->errorMsgRecvCntOver = 0;
        dp->lastErrorMsgRecvCnt = 0;
    }

    /*认证通过统计*/
    if (((dp->authenMsgPassCnt == dp->app->p_data->auth_pass_threshold) && (dp->authenMsgPassCntOver != 1)) || 
        ((dp->authenMsgPassCnt > 0) && (dp->lastAuthenMsgPassCnt < dp->authenMsgPassCnt) && (dp->authenMsgPassCnt % dp->app->p_data->auth_pass_threshold == 0))
       )
    {
        /* code */
        log_trace("Authentication success counter exceeds threshold.");
        dp->authenMsgPassCntOver = 1;
        dp->lastAuthenMsgPassCnt = dp->authenMsgPassCnt;

        SecurityStatInfo info;
        dp->authenMsgPassHis += dp->authenMsgPassCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_authPassStatistic;
        info.bcr.counter_reading = dp->authenMsgPassCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);
        //dp->authenMsgPassCnt = 0;
        // writeOutVarVal((void*)&dp->authenMsgPassCnt);
    }
    else if (dp->authenMsgPassCnt < dp->app->p_data->auth_pass_threshold)
    {
        dp->authenMsgPassCntOver = 0;
        dp->lastAuthenMsgPassCnt = 0;
    }
    
    /*会话密钥变更统计*/
    if (((dp->sessionKeyChangesCnt == dp->app->p_data->update_session_key_threshold) && (dp->sessionKeyChangesCntOver != 1)) || 
        ((dp->sessionKeyChangesCnt > 0) && (dp->lastSessionKeyChangesCnt < dp->sessionKeyChangesCnt) && (dp->sessionKeyChangesCnt % dp->app->p_data->update_session_key_threshold == 0))
       )
    {
        /* code */
        log_trace("Session key change counter exceeds threshold.");
        dp->sessionKeyChangesCntOver = 1;
        dp->lastSessionKeyChangesCnt = dp->sessionKeyChangesCnt;

        SecurityStatInfo info;
        dp->sessionKeyChangesHis += dp->sessionKeyChangesCnt;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_sessionRekeyStatistic;
        info.bcr.counter_reading = dp->sessionKeyChangesCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);

        //dp->sessionKeyChangesCnt = 0;
        // writeOutVarVal((void*)&dp->sessionKeyChangesCnt);

        // dp->session_key_valid = 0;  //设置会话密钥无效   
        // dp->AR_mode_activete = 0;   //会话密钥变更超过阈值，AR模式失效
        // log_trace("AR_mode_activete[%d]", dp->AR_mode_activete);
        // SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_STATION_REINIT);  
    }
    else if (dp->sessionKeyChangesCnt < dp->app->p_data->update_session_key_threshold)
    {
        dp->sessionKeyChangesCntOver = 0;
        dp->lastSessionKeyChangesCnt = 0;
    }

    /*会话密钥变更失败统计*/
    if (((dp->failSessionKeyChangesCnt == dp->app->p_data->update_fail_session_key_threshold) && (dp->failSessionKeyChangesCntOver != 1)) ||
        ((dp->failSessionKeyChangesCnt > 0) && (dp->lastFailSessionKeyChangesCnt < dp->failSessionKeyChangesCnt) && (dp->failSessionKeyChangesCnt % dp->app->p_data->update_fail_session_key_threshold == 0))
       )
    {
        /* code */
        log_trace("Session key change failure counter exceeds threshold.");
        dp->failSessionKeyChangesCntOver = 1;
        dp->lastFailSessionKeyChangesCnt = dp->failSessionKeyChangesCnt;
        

        SecurityStatInfo info;
        info.AID = dp->aid;
        info.IOA = dp->app->p_data->usIOA_sessionRekeyFailStatistic;
        info.bcr.counter_reading = dp->failSessionKeyChangesCnt;
        info.bcr.sequence_notation.all = 0;
        generate_cp56_timestamp_ms(&info.cp56);
        makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
        pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);

        //dp->failSessionKeyChangesCnt = 0;
        // writeOutVarVal((void*)&dp->failSessionKeyChangesCnt);
    }
    else if (dp->failSessionKeyChangesCnt < dp->app->p_data->update_fail_session_key_threshold)
    {
        dp->failSessionKeyChangesCntOver = 0;
        dp->lastFailSessionKeyChangesCnt = 0;
    }
}


static void SecurityEX_sessionkeyReqAlarmHandler(security_t *dp)
{
    log_trace("newTime: %ld, next_time_session_key_expri: %ld", time(NULL), dp->next_time_session_key_expri);

    slid_tw_add(dp->slid_time_win, time(NULL), dp->next_time_session_key_expri);

    if(slid_tw_check_span_less(dp->slid_time_win, dp->app->p_data->session_key_validity_period) == 1)
    {
        dp->session_key_update_cnt ++;
        writeOutVarVal((void*)&dp->session_key_update_cnt);
    }

    if((dp->session_key_update_cnt >= dp->app->p_data->max_session_status_count) && (dp->app->p_data->fp != NULL))
    {
        log_warn("Warning! Multiple session key changes occurred during the session key validity period.  Count: %d", dp->session_key_update_cnt);
    }
}

void SecurityEX_TimerHandle(security_t *dp)
{
    // security_t *dp = (security_t *)ctx; 
    Event ev;

#if 0
    while (1)
    {
#endif
        //检查应答超时
        if ((dp->reply_timer_startup == 1) && (dp->reply_timer_interval >= 1))
        {
            if (( dp->reply_timer_interval % 2) == 0)
            {
                log_trace("dp->reply_timer_interval[%d]", dp->reply_timer_interval);
            }
            
            dp->reply_timer_interval--;
            if(dp->reply_timer_interval == 0)
            {
                log_trace("reply timer timeout \n");
                ev.type = EV_REPLY_TIMEOUT;
                challengeReplyFSM(dp, ev);
                dp->reply_timerout_flag = 1;
                // dp->reply_timer_startup = 0;
            }
        }
        //检查回复超时次数
        // if (dp->replyTimeoutCnt > dp->app->p_data->reply_timeout_threshold)
        // {
        //     /* 处理回复超时次数越限 */
        //     log_trace("The number of timeout responses exceeds the limit. =%d", dp->replyTimeoutCnt);
        //     dp->key_status = KS_KST_COMM_FAIL;
        //     dp->key_asdu_valid = 0;
        //     dp->discardedMsgCnt ++;
        //     writeOutVarVal((void*)&dp->discardedMsgCnt);
        // }

        //检查会话密钥是否过期
        if ((dp->app->p_data->session_key_update_enable == 1) && (dp->session_key_update_startup == 1))
        {
            // if((dp->session_key_update_interval % 5) == 0)
            // {
            //     log_trace("dp->session_key_update_interval[%d]", dp->session_key_update_interval);
            // }
            dp->session_key_update_interval --;
            if (dp->session_key_update_interval == 1)
            {
                log_trace("session key expried");
                // dp->key_status = KS_KST_NOT_INIT;  
                slid_tw_reset(dp->slid_time_win);
                SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_SESSION_KEY_CHANGE_TIMEOUT);

                dp->session_key_update_interval = (dp->app->p_data->session_key_validity_period * 1000) / TIMER_TICK;
                dp->session_key_update_startup = 0;
                dp->session_key_expried = 1;    //会话密钥过期
                dp->session_key_valid = 0;      //设置会话密钥无效
                dp->session_key_update_cnt = 0; //会话密钥更新计数器复位

                // dp->AR_mode_activete = 0;       //禁止主动认证模式
                // log_trace("AR_mode_activete[%d]", dp->AR_mode_activete);
            }
        }
        
        /*安全统计*/
        // if (dp->app->flag_connect == FLAG_VISITOR_ACTIVATED)
        // {
        //     SecurityEX_AuthStataHandler(dp);
        // }

        //检查会话密钥更新超时
        // log_trace("session_updateing[%d] dp->session_updated_timestamp[%d]",dp->session_updateing,  dp->session_updated_timestamp);
        // if ((dp->session_updateing == 1) && (local_sys_sec - dp->session_updated_timestamp) >= dp->app->p_data->session_key_update_timeout)
        // {
        //     Event ev;
        //     ev.type = EV_SESSION_UPDATE_TIMEOUT;
        //     sessionKeyFSM(dp, NULL, ev);
        //     dp->session_updateing = 0;
        // }
#if 0
        usleep(TIMER_TICK * 1000);
    }
#endif
    return 0;
}


static void sessionKeyFSM(security_t *dp, OBJ_ASDU_60870 *recvAsdu, Event ev)
{
    Uint8 status = dp->session_key_manage_FSMstatus;
    struct asdu_ex asduEX;      //扩展ASDU
    int i;
    int rst;
    log_trace("status[%d] event[%d] dp->key_status[%d]", status, ev.type, dp->key_status);
    
    memset(&asduEX, 0, sizeof(asduEX));

    if(ev.type == EV_SESSION_KEY_STATUS_REQ)
    {
        dp->session_updated_timestamp = local_sys_sec;      //设置会话密钥发生变更的时间戳
        dp->session_updateing = 1;      //设置会话密钥更新中标志 

        /* 会话密钥状态请求 */
        asduEX.ti = recvAsdu->type;
        asduEX.vsq = recvAsdu->vsq;
        Uint16 pos = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof;
        Uint32 cot = getUINT32FromUINT8Buff(&recvAsdu->val[pos-2], ASDU_EX_DEF_ATTR.COT_sizeof);        //获取传送原因
        log_trace("cot[%d]", cot);
        pos += ASDU_EX_DEF_ATTR.COT_sizeof;
        Uint32 addr = getUINT32FromUINT8Buff(&recvAsdu->val[pos-2], ASDU_EX_DEF_ATTR.CA_sizeof);        //获取公共地址
        log_trace("addr[%d]", addr);
        asduEX.cot = cot;      
        asduEX.ca = addr;
        Uint16 payload_len = recvAsdu->len - (2 + ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof);
        for ( i = 0; i < payload_len; i++)
        {
            asduEX.payload[i] = recvAsdu->val[pos+i];
        }
        asduEX.payload_len = payload_len;
        rst = procAsdu84_62351(dp, &asduEX);   //处理会话密钥请求
        log_trace("rst[%d]", rst);
        switch (rst)
        {
        case PROC_USR_INVALID:          //用户无效
        {
            log_trace("USER INVALID");
            dp->key_asdu_valid = 0;
            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);
            break;  
        }
        case PROC_NOERR:               //无错误
        {
            log_trace("NO ERR");
            dp->flag_init = 0x55;   
            status = SESSION_KEY_WAIT_UPDATE;
            break;
        }
        case PROC_COT_INVALID:          //无效的传输原因
        {
            log_trace("COT INVALID");
            break;
        }
        case PROC_VSQ_FAIL:             //可变结构限定词错误
        {
            log_trace("VSQ FAIL");
            break;
        }
        default:
            log_trace("UNKNOW ERR");
            break;
        }
    }
    else if (ev.type == EV_SESSION_KEY_UPDATE)
    {
        /* 会话密钥更新 */   
        if(SecurityEX_recv_asdu(dp, recvAsdu, dp->cur_status) != 1)     //分段接收
        {
            log_trace("The data has not been fully received.");
            return;
        }
        
        SecurityEX_assembly_asdu(dp, &asduEX);  //组装
        log_trace("Assemble the message");
        // print_hex("payload", asduEX.payload, asduEX.payload_len);
        rst = procAsdu86_62351(dp, &asduEX);
        log_trace("rst[%d]", rst);
        switch (rst)
        {
        case PROC_NOERR:
        {
            // if(dp->flag_init == 0xaa)
            // {
            //     dp->AR_mode_activete = 1;
            // }
            break;
        }
        case PROC_USR_INVALID:
        {
            dp->key_asdu_valid = 0;
            // dp->discardedMsgCnt ++;
            // writeOutVarVal((void*)&dp->discardedMsgCnt);
            break;
        }
        case PROC_WKD_INVALID:
        {
            dp->key_asdu_valid = 0;
            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);
            // dp->authenFailCnt ++;
            // writeOutVarVal((void*)&dp->authenFailCnt);
            break;  
        }
        case PROC_FRAME_ERR:
        {
            log_trace("frame fail");   
            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);
            break;
        }
        default:
            log_trace("OTHER ERR");
            break;
        }
        dp->session_updateing = 0;
        status = SESSION_KEY_IDLE;  //转换到空闲状态
    }
    else
    {
        log_trace("UNKNOW EVENT");
    }


#if 0    
    switch (status)
    {
    case SESSION_KEY_IDLE:     //空闲状态
    {
        if (ev.type == EV_SESSION_KEY_STATUS_REQ)       //会话密钥状态请求
        {
            dp->session_updated_timestamp = local_sys_sec;      //设置会话密钥发生变更的时间戳
            dp->session_updateing = 1;      //设置会话密钥更新中标志 

            /* 会话密钥状态请求 */
            asduEX.ti = recvAsdu->type;
            asduEX.vsq = recvAsdu->vsq;
            Uint16 pos = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof;
            Uint32 cot = getUINT32FromUINT8Buff(&recvAsdu->val[pos-2], ASDU_EX_DEF_ATTR.COT_sizeof);        //获取传送原因
            log_trace("cot[%d]", cot);
            pos += ASDU_EX_DEF_ATTR.COT_sizeof;
            Uint32 addr = getUINT32FromUINT8Buff(&recvAsdu->val[pos-2], ASDU_EX_DEF_ATTR.CA_sizeof);        //获取公共地址
            log_trace("addr[%d]", addr);
            asduEX.cot = cot & 0xff;      
            asduEX.ca = addr;
            Uint16 payload_len = recvAsdu->len - (2 + ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof);
            for ( i = 0; i < payload_len; i++)
            {
                asduEX.payload[i] = recvAsdu->val[pos+i];
            }
            asduEX.payload_len = payload_len;
            rst = procAsdu84_62351(dp, &asduEX);   //处理会话密钥请求
            log_trace("rst[%d]", rst);
            switch (rst)
            {
            case PROC_USR_INVALID:          //用户无效
            {
                log_trace("USER INVALID");
                dp->key_asdu_valid = 0;
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;  
            }
            case PROC_NOERR:               //无错误
            {
                log_trace("NO ERR");
                dp->flag_init = 0x55;   
                status = SESSION_KEY_WAIT_UPDATE;
                break;
            }
            case PROC_COT_INVALID:          //无效的传输原因
            {
                log_trace("COT INVALID");
                break;
            }
            case PROC_VSQ_FAIL:             //可变结构限定词错误
            {
                log_trace("VSQ FAIL");
                break;
            }
            default:
                log_trace("UNKNOW ERR");
                break;
            }
            log_trace("dp->key_status[%d]", dp->key_status);
            // if (dp->key_status != KS_KST_OK)
            // {
            //     /* 会话密钥不是OK,则转换状态到SESSION_KEY_WAIT_UPDATE */
            //     status = SESSION_KEY_WAIT_UPDATE;
            // }
        }
        break;
    }
    case SESSION_KEY_WAIT_UPDATE:
    {
        if (ev.type == EV_SESSION_KEY_UPDATE)       //会话密钥更新
        {
            /* 会话密钥更新 */   
            if(SecurityEX_recv_asdu(dp, recvAsdu, dp->cur_status) != 1)     //分段接收
            {
                log_trace("The data has not been fully received.");
                break;
            }
            SecurityEX_assembly_asdu(dp, &asduEX);  //组装
            log_trace("Assemble the message");
            // print_hex("payload", asduEX.payload, asduEX.payload_len);
            rst = procAsdu86_62351(dp, &asduEX);
            log_trace("rst[%d]", rst);
            switch (rst)
            {
            case PROC_NOERR:
            {
                if(dp->flag_init == 0xaa)
                {
                    dp->AR_mode_activete = 1;
                }
                break;
            }
            case PROC_USR_INVALID:
            {
                dp->key_asdu_valid = 0;
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            case PROC_WKD_INVALID:
            {
                dp->key_asdu_valid = 0;
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                dp->authenFailCnt ++;
                writeOutVarVal((void*)&dp->authenFailCnt);
                break;  
            }
            case PROC_FRAME_ERR:
            {
                log_trace("frame fail");   
                break;
            }
            default:
                log_trace("OTHER ERR");
                break;
            }
            dp->session_updateing = 0;
            status = SESSION_KEY_IDLE;  //转换到空闲状态
        }
        else if(ev.type == EV_SESSION_UPDATE_TIMEOUT)
        {
            dp->session_updateing = 0;
            status = SESSION_KEY_IDLE;
            log_trace("SESSION KEY UPDATE TIMEOUT");
        }
        else
        {
            log_trace("unknow event");
        }
        break;
    }
    default:
        break;
    }
    dp->session_key_manage_FSMstatus = status;  //更新状态
#endif
}

static void challengeReplyFSM(security_t *dp, Event ev)
{
    Uint8 status = dp->challenge_reply_FSMstatus;
    struct asdu_ex asduEX;      //扩展ASDU
    Uint8 rst;

    memset(&asduEX, 0, sizeof(asduEX));
    Uint8 offset = ASDU_EX_DEF_ATTR.COT_sizeof;
    Uint32 devaddr = getUINT32FromUINT8Buff(&dp->recvOneASDU.val[offset], ASDU_EX_DEF_ATTR.CA_sizeof);
    log_trace("status[%d] event_type[%d]", status, ev.type);
    switch (status)
    {
    case CN_RP_IDLE:            //空闲状态
    {
        if(ev.type == EV_RECV_KEY_ASDU)    /*收到关键ASDU*/
        {
            log_trace("sendKeyasduWaitReply [%d]", dp->sendKeyasduWaitReply);
            /* 处理关键asdu事件 */
            if(dp->sendKeyasduWaitReply != 1)
            {
                dp->rx_key_asdu = dp->recvOneASDU;  //保存待认证ASDU
                dp->key_asdu_valid = 1; 
                dp->rsc = RSC_CRITIAL;  //设置挑战原因
                makeASDU81_security_ex(dp, 1, ASDU_COT_60870_AUTH, devaddr, &asduEX);   /*发起挑战*/
                SecurityEX_send_asdu(dp, &asduEX);

                dp->reply_timer_interval = 0;    //重置回复超时间隔
                dp->reply_timer_startup = 1;    //启动回复定时器
                // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔


                dp->criticalMsgRecvCnt ++;
                writeOutVarVal((void*)&dp->criticalMsgRecvCnt);

                log_trace("reply timer startup");
                status = CN_RP_WAIT_RP; //转换状态到等待应答
            }
            else
            {
                /*发送关键asdu后，等待挑战消息收到关键ASDU*/
                dp->criticalMsgRecvCnt ++;
                writeOutVarVal((void*)&dp->criticalMsgRecvCnt);
                dp->key_asdu_valid = 0;
                
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
            }
        }
        else if (ev.type == EV_RECV_CH_REPORT)  /*收到挑战消息*/
        {
            if(dp->sendKeyasduWaitReply != 1)
            {
                log_trace("Challenge message received before key ASDU.");
                dp->key_asdu_valid = 0;
                break;
            }

            /* 收到挑战 */
            Uint16 pt = ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof + ASDU_EX_DEF_ATTR.ASC_sizeof;
            
            if(SecurityEX_recv_asdu(dp, &dp->recvOneASDU, dp->cur_status) != 1)     //分段接收
            {
                if(dp->asduBuff.num == 1)   //首帧
                {
                    dp->rx_challenge_msg_len = 0;
                    memcpy(&dp->rx_challenge_msg[dp->rx_challenge_msg_len], &dp->recvOneASDU.type, dp->recvOneASDU.len);
                    dp->rx_challenge_msg_len += dp->recvOneASDU.len;

                    // struct timeval tv;
                    // gettimeofday(&tv, NULL);
                    // dp->segment_frame_startTimestamp = tv.tv_sec * 1000 + tv.tv_usec / 1000;
                }
                else
                {
                    if(dp->recvOneASDU.reserved != 0x44)
                    {
                        memcpy(&dp->rx_challenge_msg[dp->rx_challenge_msg_len], &dp->recvOneASDU.val[pt], dp->recvOneASDU.len - pt - 2);
                        dp->rx_challenge_msg_len += (dp->recvOneASDU.len - pt - 2);
                    }
                }
                break;
            }
            else
            {
                if(dp->asduBuff.num == 1)  //没有分片传输
                {
                    dp->rx_challenge_msg_len = 0;
                    memcpy(&dp->rx_challenge_msg[dp->rx_challenge_msg_len], &dp->recvOneASDU.type, dp->recvOneASDU.len);
                    dp->rx_challenge_msg_len += dp->recvOneASDU.len;
                }
                else    //分片传输的最后一帧
                {
                    if(dp->recvOneASDU.reserved != 0x44)
                    {
                        memcpy(&dp->rx_challenge_msg[dp->rx_challenge_msg_len], &dp->recvOneASDU.val[pt], dp->recvOneASDU.len - pt - 2);
                        dp->rx_challenge_msg_len += (dp->recvOneASDU.len - pt - 2);
                    }
                    // struct timeval tv;
                    // gettimeofday(&tv, NULL);
                    // time_t now = tv.tv_sec * 1000 + tv.tv_usec / 1000;
                    // if((now - dp->segment_frame_startTimestamp) > dp->app->p_data->auth_reply_timeout)
                    // {
                    //     dp->segment_frame_timeout = 1;
                    //     log_trace("segment frame timeout: %d", dp->segment_frame_timeout);
                    //     break
                    // }
                }
            }

            if(dp->reply_timerout_flag == 1)
            {
                log_trace("reply timer timeout.");
                dp->reply_timerout_flag = 0;    //重置回复超时标志
                dp->sendKeyasduWaitReply = 0;
                break;
            }

            SecurityEX_assembly_asdu(dp, &asduEX);  //组装
            rst = procAsdu81_62351(dp, &asduEX); //处理挑战
            switch (rst)
            {
            case PROC_NOERR:
            {
                log_trace("NO ERR");
                dp->reply_timer_startup = 0;    //停止应答超时定时器
                dp->sendKeyasduWaitReply = 0;   /*收到了有效的挑战消息，复位*/

                // dp->AR_mode_activete = 1;       //激活侵略模式请求
                // status = CN_RP_IDLE;            //转换到空闲状态
                break;
            }
            case PROC_USR_INVALID:
            case PROC_RSC_NOT_RECOGNIZED:
            {
                log_trace("USR_INVALID or RSC_NOT_RECOGNIZED");
                dp->key_asdu_valid = 0;
                // dp->reply_timer_startup = 0;    //停止应答超时定时器
                
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            case PROC_INVALID_MAL:
            {
                log_trace("INVALID_MAL");
                dp->key_asdu_valid = 0;   //丢弃ASDU

                // dp->reply_timer_startup = 0;    //停止应答超时定时器

                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
        
                //使能了错误消息发送并且错误消息发送计数没有超过最大值
                if ((dp->app->p_data->err_msg_enable == 1) && (dp->errorMsgSendCnt <= dp->app->p_data->snd_err_msg_threshold))
                {
                    log_trace("send err msg");
                    dp->errorMsgSendCnt ++;
                    writeOutVarVal((void*)&dp->errorMsgSendCnt);
                    // dp->snd_err_cnt ++;

                    dp->err_msg = ERR_MSG_DEF[ERROR_NOT_ALLOW_HMAC_ALGORITHM];
                    makeASDU87_security_ex(dp, 1, ASDU_COT_60870_AUTH, dp->app->addr_device, &asduEX);
                    SecurityEX_send_asdu(dp, &asduEX);
                }
                break;
            }
            default:
                break;
            }

            // dp->sendKeyasduWaitReply = 0;   /*收到了挑战消息，复位*/
        }
        else if (ev.type == EV_REPLY_TIMEOUT)   /*超时事件*/
        {
#if 1
            /* 处理回复超时事件 */
            if(dp->replyTimeoutCnt <= dp->app->p_data->reply_timeout_threshold)   //回复超时计数器不超过阈值
            {
                dp->replyTimeoutCnt++;
                writeOutVarVal((void*)&dp->replyTimeoutCnt);

                /*应答超时统计*/
                if (((dp->replyTimeoutCnt == dp->app->p_data->reply_timeout_threshold) && dp->replyTimeoutCntOver != 1) || 
                    ((dp->replyTimeoutCnt > 0) && (dp->lastReplyTimeoutCnt < dp->replyTimeoutCnt) && (dp->replyTimeoutCnt % dp->app->p_data->reply_timeout_threshold == 0)) 
                )
                {
                    /* code */
                    log_trace("Response timeout counter exceeds threshold.");
                    dp->replyTimeoutCntOver = 1;
                    dp->lastReplyTimeoutCnt = dp->replyTimeoutCnt;

                    SecurityStatInfo info;
                    OBJ_ASDU_60870 asdu;
                    info.AID = dp->aid;
                    info.IOA = dp->app->p_data->usIOA_replyTimeoutStatistic;
                    info.bcr.counter_reading = dp->replyTimeoutCnt;
                    info.bcr.sequence_notation.all = 0;
                    generate_cp56_timestamp_ms(&info.cp56);
                    makeASDU41_security_ex_2(dp, 1, ASDU_COT_60870_M_SPON, &asdu, &info);
                    pushAsduToSendQueue_60870(&asdu, &dp->app->queue_asdu);

                    // dp->key_status = KS_KST_COMM_FAIL;
                    // dp->replyTimeoutCnt = 0;
                    // writeOutVarVal((void*)&dp->replyTimeoutCnt);
                }
                else if(dp->replyTimeoutCnt < dp->app->p_data->reply_timeout_threshold)
                {
                    dp->replyTimeoutCntOver = 0;
                    dp->lastReplyTimeoutCnt = 0;
                }

                // dp->reply_timerout_flag = 0;

                // dp->discardedMsgCnt ++;
                // writeOutVarVal((void*)&dp->discardedMsgCnt);

                // LINK_101S *linkLay = &(g_MOD_PROTOCAL_101S[dp->app->idx_visitor].layer_link);
                // log_trace("serial_resend_flag: %d ", linkLay->serial_resend_flag);

                if(dp->sendKeyasduWaitReply == 1)
                {
                    log_trace("resend critical asdu");
                    pushAsduToSendQueue_60870(&dp->tx_key_asdu, &dp->app->queue_asdu);    /*重发关键asdu*/
                }

                dp->reply_timer_startup = 1;    //回复超时统计没有超过阈值，再次重启定时器
                dp->reply_timer_interval = 0;    //重置回复超时间隔
                // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔

            }
            else
            {
                log_trace("The number of response timeouts exceeds the threshold.");

                // dp->timestamp_resend = 0;

                dp->sendKeyasduWaitReply = 0;
                dp->key_asdu_valid = 0;
                
                dp->reply_timer_startup = 0;    //停止回复超时定时器
                // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔

                dp->replyTimeoutCnt = 0;
                writeOutVarVal((void*)&dp->replyTimeoutCnt);

                dp->session_key_valid = 0;  //设置会话密钥无效
                dp->key_status = KS_KST_COMM_FAIL;
            }
#endif
        }
        else if (ev.type == EV_RECV_RP_REPORT)
        {
            /* 空闲状态收到回复消息 */
            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);
        }
        else if (ev.type == EV_RECV_NON_KEY_ASDU)
        {
            /*处理非关键ASDU事件*/
            if(dp->sendKeyasduWaitReply != 0)     //正在进行双向认证
            {
                log_trace("recv non key asdu while mutual auth is busy");

                dp->non_key_asdu_valid = 0;

                dp->unexpectedMsgCnt ++;            //增加意外消息统计
                writeOutVarVal((void*)&dp->unexpectedMsgCnt);

                dp->discardedMsgCnt ++;          //增加丢弃消息统计
                writeOutVarVal((void*)&dp->discardedMsgCnt);
            }
            else
            {
                dp->non_key_asdu_valid = 1;
            }
        }
        else
        {
            log_trace("unknow event");
        }
        break;
    }
    case CN_RP_WAIT_RP:     //等待回复状态
    {   
        if (ev.type == EV_RECV_RP_REPORT)   /*收到应答消息*/
        {
            /*处理应答事件*/
            if(SecurityEX_recv_asdu(dp, &dp->recvOneASDU, dp->cur_status) != 1)     //分段接收
            {
                dp->rx_asdu_valid = 0;
                break;
            }

            if(dp->reply_timerout_flag == 1)
            {
                log_trace("reply timer timeout.");
                dp->reply_timerout_flag = 0;    //重置回复超时标志
                status = CN_RP_IDLE;    //转换到空闲状态下
                break;
            }

            dp->rx_asdu_valid = 1;
            SecurityEX_assembly_asdu(dp, &asduEX);  //组装
            rst = procAsdu82_62351(dp, &asduEX);    /*处理应答消息*/
            log_trace("rst[%d]", rst);
            switch (rst)
            {
            case PROC_NOERR:
            {
                log_trace("NO ERR");
                dp->key_asdu_valid = 1;
                dp->sendKeyasduWaitReply = 0;

                dp->reply_timer_startup = 0;            //停止回复计时器
                // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔

                dp->authenMsgPassCnt++;    //递增成功认证计数器
                writeOutVarVal((void*)&dp->authenMsgPassCnt);
                dp->replyTimeoutCnt = 0;    //重置回复超时计数器
                writeOutVarVal((void*)&dp->replyTimeoutCnt);

                status = CN_RP_IDLE;    //转换到空闲状态下
                break;
            }
            case PROC_USR_INVALID:  //无效用户
            {
                log_trace("USR_INVALID");                
                dp->key_asdu_valid = 0;
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            case PROC_MAC_INVALID:  //MAC无效
            {
                log_trace("MAC_INVALID");
                dp->reply_timer_startup = 0;     //停止回复定时器
                // dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;  //复位回复超时时间

                dp->replyTimeoutCnt = 0;        //重置回复超时统计
                writeOutVarVal((void*)&dp->replyTimeoutCnt);
               
                dp->key_asdu_valid = 0;   //丢弃待认证的asdu
                dp->discardedMsgCnt ++;   //增加丢弃统计值
                writeOutVarVal((void*)&dp->discardedMsgCnt);

                //使能了错误消息发送并且错误消息发送计数没有超过最大值
                if ((dp->app->p_data->err_msg_enable == 1) && (dp->errorMsgSendCnt <= dp->app->p_data->snd_err_msg_threshold))
                {
                    /* code */
                    dp->errorMsgSendCnt ++;
                    writeOutVarVal((void*)&dp->errorMsgSendCnt);
                    dp->err_msg = ERR_MSG_DEF[ERROR_AUTH_FAIL];
                    makeASDU87_security_ex(dp, 1, ASDU_COT_60870_AUTH, dp->app->addr_device, &asduEX);  /*发送错误消息*/
                    SecurityEX_send_asdu(dp, &asduEX);
                }
                //如果身份认证错误次数不超过最大值
                if (dp->authenFailCnt <= dp->app->p_data->auth_fail_threshold)
                {
                    /* code */
                    dp->authenFailCnt ++;
                    writeOutVarVal((void*)&dp->authenFailCnt);
                }
                else
                {
                    log_trace("The number of identity authentication errors exceeds the threshold.");
                    // SecurityEX_stati_info_add(dp, AUTH_FAIL_ADDR, 0, dp->auth_failure_cnt);
                    // SecurityEX_reportSecuriryStatistics(dp, 1, devaddr);
                    //身份认证更新密钥次数不超过阈值
                    if(dp->rekeyDueToAuthenFailCnt <= dp->app->p_data->auth_fail_update_key_threshold)
                    {
                        dp->authenFailCnt = 0;   //重置认证失败计数器
                        writeOutVarVal((void*)&dp->authenFailCnt);
                        dp->rekeyDueToAuthenFailCnt ++;      
                        writeOutVarVal((void*)&dp->rekeyDueToAuthenFailCnt);
                        dp->session_key_valid = 0;
                        dp->key_status = KS_KST_AUTH_FAIL;  //设置会话密钥状态
                    }
                    else
                    {
                        log_trace("The number of key updates due to identity authentication errors exceeds the threshold.");

                        dp->authenFailCnt = 0;  //重置认证失败计数器
                        writeOutVarVal((void*)&dp->authenFailCnt);

                        // dp->rekeyDueToAuthenFailCnt = 0;       //重置rekey计数器
                        // writeOutVarVal((void*)&dp->rekeyDueToAuthenFailCnt);

                        dp->session_key_valid = 0;
                        dp->key_status = KS_KST_AUTH_FAIL;
            
                        //关闭连接
                    }
                }
                status = CN_RP_IDLE;    //转换到空闲状态下
                break;
            }
            case PROC_CSQ_NOT_MATCH:    //CSQ不匹配
            {
                log_trace("CSQ_NOT_MATCH");
                dp->key_asdu_valid = 0;   //丢弃ASDU
                
                dp->discardedMsgCnt++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            default:
                break;
            }
        }
        else if ((ev.type == EV_RECV_KEY_ASDU))     /*收到关键ASDU消息*/
        {
            /* 处理关键asdu事件 */
            log_trace("recv key asdu");
            dp->key_asdu_valid = 0;

            dp->criticalMsgRecvCnt++;
            writeOutVarVal((void*)&dp->criticalMsgRecvCnt);
            
            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);
        }
        else if (ev.type == EV_RECV_NON_KEY_ASDU)
        {
            //处理非关键asdu事件
            log_trace("recv non key asdu");

            if (dp->sendKeyasduWaitReply != 0)
            {
                log_trace("recv non key asdu while mutual auth is busy");

                dp->non_key_asdu_valid = 0;         //丢弃非关键ASDU

                dp->unexpectedMsgCnt ++;            //增加意外消息统计 
                writeOutVarVal((void*)&dp->unexpectedMsgCnt);

                dp->discardedMsgCnt ++;             //增加丢弃消息统计
                writeOutVarVal((void*)&dp->discardedMsgCnt);
            }
            else
            {
                dp->non_key_asdu_valid = 1;
            }
        }
        else if (ev.type == EV_RECV_ER_REPORT)  /*收到错误消息 */
        {
            /* 处理错误消息事件 */
            log_trace("recv err msg");
            dp->reply_timer_startup = 0;
            dp->key_asdu_valid = 0;

            dp->replyTimeoutCnt = 0;    //重置回复超时计数器
            writeOutVarVal((void*)&dp->replyTimeoutCnt);

            dp->errorMsgRecvCnt ++;
            writeOutVarVal((void*)&dp->errorMsgRecvCnt);

            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);

            dp->rcv_err_cnt ++;
            status = CN_RP_IDLE;    //转换到空闲状态下
        }
        else if (ev.type == EV_REPLY_TIMEOUT)  
        {
            /* 处理回复超时事件 */
            log_trace("reply timeout");
            dp->reply_timer_startup = 0;
            
            // if(dp->key_asdu_valid == 1)
            // {
            //     dp->key_asdu_valid = 0;
            //     dp->discardedMsgCnt += 2;
            //     writeOutVarVal((void*)&dp->discardedMsgCnt);
            // }

            dp->key_asdu_valid = 0;
            dp->discardedMsgCnt++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);

            if(dp->replyTimeoutCnt <= dp->app->p_data->reply_timeout_threshold)   //回复超时计数器不超过阈值
            {
                dp->replyTimeoutCnt ++;
                writeOutVarVal((void*)&dp->replyTimeoutCnt);
            }
            else
            {
                log_trace("The number of response timeouts exceeds the threshold.");
                dp->replyTimeoutCnt = 0;
                writeOutVarVal((void*)&dp->replyTimeoutCnt);

                dp->session_key_valid = 0;  //设置会话密钥无效
                dp->key_status = KS_KST_COMM_FAIL;
            }
            status = CN_RP_IDLE;    //转换到空闲状态下
        }
        // else if (ev.type == EV_REPLY_TIMEOUT_OVER)
        // {
        //     /* 处理回复超时次数越限 */
        //     log_trace("The number of timeout responses exceeds the limit. =%d", dp->reply_timeout_cnt);
        //     dp->key_status = KS_KST_COMM_FAIL;
        //     dp->key_asdu_valid = 0;
        //     dp->discard_msg_cnt ++;
        //     dp->reply_timeout_cnt  = 0;
        // }
        else
        {
            log_trace("UNKNOW EVENT");
        }
        // status = CN_RP_IDLE;    //转换到空闲状态下
        break;
    }
#if 0
    case CN_RE_WAIT_CH:
    {
        if (ev.type == EV_RECV_CH_REPORT)
        {
            /* 收到挑战 */
            if(SecurityEX_recv_asdu(dp, &dp->recvOneASDU, dp->cur_status) != 1)     //分段接收
                break;
            SecurityEX_assembly_asdu(dp, &asduEX);  //组装
            rst = procAsdu81_62351(dp, &asduEX); //处理挑战
            switch (rst)
            {
            case PROC_NOERR:
            {
                makeASDU82_security_ex(dp, 1, ASDU_COT_60870_AUTH, asduEX.ca, &asduEX, dp->perr_hmac_algo);
                SecurityEX_send_asdu(dp, &asduEX);
                status = CN_RP_IDLE;    //转换到空闲状态
                break;
            }
            case PROC_USR_INVALID:
            case PROC_RSC_NOT_RECOGNIZED:
            {
                dp->key_asdu_valid = 0;
                dp->discard_msg_cnt ++;
                break;
            }
            case PROC_INVALID_MAL:
            {
                dp->key_asdu_valid = 0;   //丢弃ASDU
                dp->discard_msg_cnt ++;
        
                //使能了错误消息发送并且错误消息发送计数没有超过最大值
                if ((dp->app->p_data->err_msg_enable == 1) && (dp->snd_err_cnt <= dp->app->p_data->snd_err_msg_threshold))
                {
                    dp->snd_err_cnt ++;
                    dp->err_msg = ERR_MSG_DEF[ERROR_NOT_ALLOW_HMAC_ALGORITHM];
                    makeASDU87_security_ex(dp, 1, ASDU_COT_60870_AUTH, dp->app->addr_device, &asduEX);
                    SecurityEX_send_asdu(dp, &asduEX);
                }
                break;
            }
            default:
                break;
            }
        }
        if (ev.type == EV_REPLY_TIMEOUT)
        {
            /* 处理回复超时事件 */
            if(dp->reply_timeout_cnt <= dp->app->p_data->reply_timeout_threshold)   //回复超时计数器不超过阈值
            {
                dp->reply_timeout_cnt ++;
                dp->reply_timer_interval = (dp->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔
                dp->reply_timer_startup = 1;
            }
            else
            {
                log_trace("The number of response timeouts exceeds the threshold.");
                dp->reply_timeout_cnt = 0;
                dp->key_status = KS_KST_COMM_FAIL;
            }
        }
        if (ev.type == EV_RECV_KEY_ASDU)
        {
            /* 收到关键asdu */
            dp->RXkeyASDU_cnt ++;
            dp->key_asdu_valid = 0;
            dp->discard_msg_cnt ++;
        }
        break;
    }
#endif
    default:
        break;
    }
    dp->challenge_reply_FSMstatus = status;
}

/**
 * @brief   主动认证模式状态机
 */
static void aggressiveModeAuthFSM(security_t *dp, OBJ_ASDU_60870 *recvAsdu, Event ev)
{
    Uint8 status = dp->aggressive_mode_FSMstatus;
    struct asdu_ex asduEX;      //扩展ASDU
    Uint8 rst;

    log_trace("aggressive_mode_FSMstatus[%d]  event[%d]", dp->aggressive_mode_FSMstatus, ev.type);
    switch (status)
    {
    case AGGRESSIVE_MODE_IDLE:
    {
        if (ev.type == EV_RECV_AR_REPORT)
        {
            /*收到激进请求认证*/
            if(dp->key_status != KS_KST_OK)
            {
                log_trace("key_status <> OK");

                dp->key_asdu_valid = 0;
                dp->session_key_valid = 0;
                dp->AR_mode_activete = 0;
                
                dp->unexpectedMsgCnt++;
                writeOutVarVal((void*)&dp->unexpectedMsgCnt);

                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            
            Uint16 pt = ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof + ASDU_EX_DEF_ATTR.ASC_sizeof;
            if(SecurityEX_recv_asdu(dp, &dp->recvOneASDU, dp->cur_status) != 1)     //分段接收
            {
                if(dp->asduBuff.num == 1)   //首帧
                {
                    dp->rx_aggression_msg_len = 0;
                    memcpy(&dp->rx_aggression_msg[dp->rx_aggression_msg_len], &dp->recvOneASDU.type, dp->recvOneASDU.len);
                    dp->rx_aggression_msg_len += dp->recvOneASDU.len;
                }
                else
                {
                    if(dp->recvOneASDU.reserved != 0x44)
                    {
                        memcpy(&dp->rx_aggression_msg[dp->rx_aggression_msg_len], &dp->recvOneASDU.val[pt], dp->recvOneASDU.len - pt - 2);
                        dp->rx_aggression_msg_len += (dp->recvOneASDU.len - pt - 2);
                    }
                }
                break;
            }
            else
            {
                if(dp->asduBuff.num == 1)  //没有分片传输
                {
                    dp->rx_aggression_msg_len = 0;
                    memcpy(&dp->rx_aggression_msg[dp->rx_aggression_msg_len], &dp->recvOneASDU.type, dp->recvOneASDU.len);
                    dp->rx_aggression_msg_len += dp->recvOneASDU.len;
                }
                else    //分片传输的最后一帧
                {
                    if(dp->recvOneASDU.reserved != 0x44)
                    {
                        memcpy(&dp->rx_aggression_msg[dp->rx_aggression_msg_len], &dp->recvOneASDU.val[pt], dp->recvOneASDU.len - pt - 2);
                        dp->rx_aggression_msg_len += (dp->recvOneASDU.len - pt - 2);
                    }   

                }
            }

            SecurityEX_assembly_asdu(dp, &asduEX);  //组装
            rst = procAsdu83_62351(dp,&asduEX);
            log_trace("rst[%d]", rst);
            switch (rst)
            {   
            case PROC_COT_INVALID:
            {
                log_trace("INVALID COT");
                break;
            }
            case PROC_INVALID_CRITICAL_ASDU:
            {
                log_trace("INVALID CRITICAL ASDU");
                break;
            }
            case PROC_NOERR:    //侵略认证通过
            {
                log_trace("recv aggressive request auth pass");
                dp->authenMsgPassCnt ++;      //认证通过计数器递增
                writeOutVarVal((void*)&dp->authenMsgPassCnt);
                dp->key_asdu_valid = 1;  
                break;
            }
            case PROC_USR_INVALID:  //用户无效
            {
                log_trace("recv aggressive request auth usr invalid");
                dp->key_asdu_valid = 0;

                dp->discardedMsgCnt ++;         //丢弃消息统计
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            case PROC_INVALID_KEY_STATUS:   //会话密钥状态不是OK
            {
                log_trace("recv aggressive request auth key status invalid");
                dp->unexpectedMsgCnt ++;
                writeOutVarVal((void*)&dp->unexpectedMsgCnt);
                dp->key_asdu_valid = 0;
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                break;
            }
            case PROC_MAC_INVALID:  //MAC无效
            {
                log_trace("recv aggressive request auth mac invalid");
                dp->key_asdu_valid = 0;
                dp->discardedMsgCnt ++;
                writeOutVarVal((void*)&dp->discardedMsgCnt);
                if ((dp->app->p_data->err_msg_enable == 1) && (dp->errorMsgSendCnt <= dp->app->p_data->snd_err_msg_threshold))
                {
                    dp->errorMsgSendCnt ++;
                    writeOutVarVal((void*)&dp->errorMsgSendCnt);
                    dp->err_msg = ERR_MSG_DEF[ERROR_AUTH_FAIL];
                    makeASDU87_security_ex(dp, 1, ASDU_COT_60870_AUTH, dp->app->addr_device, &asduEX);
                    SecurityEX_send_asdu(dp, &asduEX);
                }
                //如果身份认证错误次数不超过最大值
                if (dp->authenFailCnt <= dp->app->p_data->auth_fail_threshold)
                {
                    /* code */
                    dp->authenFailCnt ++;
                    writeOutVarVal((void*)&dp->authenFailCnt);
                }
                else
                {
                    log_trace("The number of identity authentication errors exceeds the threshold.");
                    //身份认证更新密钥次数不超过阈值
                    if(dp->rekeyDueToAuthenFailCnt <= dp->app->p_data->auth_fail_update_key_threshold)
                    {
                        dp->authenFailCnt = 0;   //重置认证错误计数器
                        writeOutVarVal((void*)&dp->authenFailCnt);
                        dp->rekeyDueToAuthenFailCnt ++;     
                        writeOutVarVal((void*)&dp->rekeyDueToAuthenFailCnt);
                        dp->session_key_valid = 0;
                        dp->key_status = KS_KST_AUTH_FAIL;  //设置会话密钥状态
                    }
                    else
                    {
                        log_trace("The number of key updates due to identity authentication errors exceeds the threshold.");
                        dp->authenFailCnt = 0;
                        writeOutVarVal((void*)&dp->authenFailCnt);

                        dp->session_key_valid = 0;

                        // dp->rekeyDueToAuthenFailCnt = 0;
                        // writeOutVarVal((void*)&dp->rekeyDueToAuthenFailCnt);

                        dp->key_status = KS_KST_AUTH_FAIL;

                        //关闭TCP连接
                    }
                }
                break;
            }
            case PROC_INVALID_MAL:
            {
                log_trace("HMAC INVALID");
                break;
            }
            default:
                break;
            }

            // //检查会话密钥Change Count是否超出阈值
            // if(dp->sessionKeyChangesCnt > dp->app->p_data->update_session_key_threshold)
            // {
            //     dp->AR_mode_activete = 0;
            //     dp->session_key_valid = 0;  //设置会话密钥无效   
            //     SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_STATION_REINIT); 
            //     // break; 
            // }

            break;
        }
        else if (ev.type == EV_RECV_KEY_ASDU)
        {
            /* 收到关键asdu */
            log_trace("AR mode recv critical asdu");
            dp->key_asdu_valid = 0; 
            dp->criticalMsgRecvCnt++;       //递增关键消息
            writeOutVarVal((void*)&dp->criticalMsgRecvCnt);
            dp->discardedMsgCnt ++;         //递增丢弃消息
            writeOutVarVal((void*)&dp->discardedMsgCnt);
        }
    }
    default:
        break;
    }
    dp->aggressive_mode_FSMstatus = status;
}


static int procAsdu81_62351(security_t *dp, struct asdu_ex *asdu)
{
    Uint8 ret = PROC_NOERR;
    Uint16 usr = 0;
    Uint8  mal = 0;       //HMAC算法
    Uint16 pos = 0;
    Uint8  rsc = 0;       //挑战原因
    Uint16 cln = 0;       //挑战数据长度
    UINT8 RST = PROC_NOERR;

    if (asdu->vsq != 1)
    {
        /* code */
        log_trace("VSQ ERR");
        return PROC_FRAME_ERR;
    }

    // dp->rxed_ex_asdu = *asdu;

    UINT8 COT;
    COT = asdu->cot & 0xff;
    dp->origi_addr = (asdu->cot >> 8) & 0xff;     //获取源地址
    dp->caa_rxed = asdu->ca; //获取公共地址

    log_trace("COT: %d  ORIGI_ADDR: %d ", COT, dp->origi_addr);
    
    switch (COT)
    {
    case ASDU_COT_60870_AUTH:
    {
        log_trace("Recved CAA: %d", asdu->ca);
        if(dp->app->addr_device != asdu->ca)
        {
            if((asdu->ca == 0xffff) || (asdu->ca == 0xff) || (asdu->ca == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
            {
                asdu->ca = dp->app->addr_device;
            }
            asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR);
            log_trace("unknow CAA");
            SecurityEX_send_asdu(dp, asdu);
            return PROC_INVALID_EXT_ASDU;
        }

        dp->peer_csq = getUINT32FromUINT8Buff(&asdu->payload[pos], CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof);   //控制站CSQ
        log_trace("dp->peer_csq[%d]", dp->peer_csq);
        CSQ = dp->peer_csq;

        pos += CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof;

        usr = getUINT32FromUINT8Buff(&asdu->payload[pos], CHALLENGE_MSG_DEF_ATTR.USR_sizeof);        //控制站USR
        pos += CHALLENGE_MSG_DEF_ATTR.USR_sizeof;
        if (usr != dp->usr)
        {
            log_trace("USR ERR");
            return PROC_USR_INVALID;
        }
        dp->perr_hmac_algo = getUINT32FromUINT8Buff(&asdu->payload[pos], CHALLENGE_MSG_DEF_ATTR.HAL_sizeof);        //获取HMAC算法
        log_trace("dp->perr_hmac_algo[%d]", dp->perr_hmac_algo);
        if ((dp->perr_hmac_algo != HMAC_SHA_256_8BYTE) && (dp->perr_hmac_algo != HMAC_SHA_256_16BYTE) && (dp->perr_hmac_algo != AES_GMAC))
        {
            /* code */
            log_trace("invalid MAL");
            return PROC_INVALID_MAL;     //TEST
        }
        pos += CHALLENGE_MSG_DEF_ATTR.HAL_sizeof;

        rsc = getUINT32FromUINT8Buff(&asdu->payload[pos], CHALLENGE_MSG_DEF_ATTR.RSC_sizeof);        //获取挑战原因
        log_trace("rsc[%d]", rsc);
        pos += CHALLENGE_MSG_DEF_ATTR.RSC_sizeof;

        cln = getUINT32FromUINT8Buff(&asdu->payload[pos], CHALLENGE_MSG_DEF_ATTR.CLN_sizeof);        //获取数字签名长度
        log_trace("cln[%d]", cln);
        pos += CHALLENGE_MSG_DEF_ATTR.CLN_sizeof;

        // uint16_t sign_len;
        // char *sign = dsa_sign(dp->dsa_priv_key, &asdu->payload[0], pos, &sign_len);
        // print_hex("test sign", sign, sign_len);

        // if(dsa_verify(dp->dsa_pub_key, &asdu->payload[0], 8, &asdu->payload[pos], cln) == -1)
        // {
        //     log_trace("verify dsa fail");
        //     return PROC_VERI_FAIL;
        // }

        if (rsc == 1)
        {
            struct asdu_ex newASDU;
            makeASDU82_security_ex(dp, 1, ASDU_COT_60870_AUTH, asdu->ca, &newASDU, dp->perr_hmac_algo);
            SecurityEX_send_asdu(dp, &newASDU);
        }
        else
        {
            log_trace("UNUSED RSC");
            return PROC_RSC_NOT_RECOGNIZED;
        }
        break;
    }
    
    default:
        log_trace("unknow COT");
        asdu->cot = (asdu->cot & 0xFF00) | (ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT) & 0xFF);       /*未知传送原因*/
        SecurityEX_send_asdu(dp, asdu);
        RST = PROC_COT_INVALID;
        break;
    }
    return RST; 
}

static int procAsdu82_62351(security_t *dp, struct asdu_ex *asdu)
{
    Uint32 csq = 0;
    Uint16 usr = 0;
    Uint16 hln = 0;       //HMAC数据长度
    Uint16 pos = 0;
    UINT8 RST = PROC_NOERR;
    int valid = 0;

    if (asdu->vsq != 1)
    {
        /* code */
        log_trace("VSQ ERR");
        return PROC_FRAME_ERR;      
    }

    // dp->rxed_ex_asdu = *asdu;

    // UINT8 COT = asdu->cot & 0xff;
    UINT8 COT;
    COT = asdu->cot & 0xff;
    dp->origi_addr = (asdu->cot >> 8) & 0xff;     //获取源地址
    dp->caa_rxed = asdu->ca; //获取公共地址

    log_trace("COT: %d  ORIGI_ADDR: %d ", COT, dp->origi_addr);

    switch (COT)
    {
    case ASDU_COT_60870_AUTH:
    {
        log_trace("Recved CAA: %d", asdu->ca);
        if(dp->app->addr_device != asdu->ca)
        {
            if((asdu->ca == 0xffff) || (asdu->ca == 0xff) || (asdu->ca == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
            {
                asdu->ca = dp->app->addr_device;
            }
            asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR);
            log_trace("unknow CAA");
            SecurityEX_send_asdu(dp, asdu);
            return PROC_INVALID_EXT_ASDU;
        }

        csq = getUINT32FromUINT8Buff(&asdu->payload[pos], REPLY_MSG_DEF_ATTR.CSQ_sizeof);
        pos += REPLY_MSG_DEF_ATTR.CSQ_sizeof;
        log_trace("csq[%d] CSQ[%d]", csq, CSQ);
        if (csq != CSQ)
        {
            return PROC_CSQ_NOT_MATCH;   //TEST
        }
		
        usr = getUINT32FromUINT8Buff(&asdu->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
        // dp->usr = usr;  //从应答消息中获取用户号
        pos += REPLY_MSG_DEF_ATTR.USR_sizeof;
        if (usr != dp->usr)
        {
            return PROC_USR_INVALID;
        }
        hln = getUINT32FromUINT8Buff(&asdu->payload[pos], REPLY_MSG_DEF_ATTR.HLN_sizeof);
        pos += REPLY_MSG_DEF_ATTR.HLN_sizeof;
        log_trace("HLN [%d] \n", hln);

        //校验HMAC,验证数据完整性
        Uint8 input_data[1024] = {0};
        Uint16 input_data_len = 0;

        //输入挑战消息
        Uint8 offset = 0;
        memcpy(input_data, &(dp->tx_challenge_msg[offset]), 6);  //挑战消息头
        input_data_len += 6;
        offset += 7;    //跳过分片控制字段
        memcpy(&(input_data[input_data_len]), &(dp->tx_challenge_msg[offset]), dp->tx_challenge_msg_len - offset);   //挑战数据
        input_data_len += (dp->tx_challenge_msg_len - offset);
        
        // pushUINT32ToUINT8Buff(asdu->ca, &input_data[input_data_len], ASDU_EX_DEF_ATTR.CA_sizeof);    //寻址信息，这里用公共地址
        // input_data_len += ASDU_EX_DEF_ATTR.CA_sizeof;

        pushUINT32ToUINT8Buff(dp->rx_key_asdu.type, &input_data[input_data_len], ASDU_EX_DEF_ATTR.TI_sizeof);    //挑战ASDU类型标识符
        input_data_len += ASDU_EX_DEF_ATTR.TI_sizeof;

        pushUINT32ToUINT8Buff(dp->rx_key_asdu.vsq, &input_data[input_data_len], ASDU_EX_DEF_ATTR.VSQ_sizeof);    //挑战ASDU可变结构限定词
        input_data_len += ASDU_EX_DEF_ATTR.VSQ_sizeof;
        
        memcpy(&input_data[input_data_len], dp->rx_key_asdu.val, dp->rx_key_asdu.len-2);   //负载数据
        input_data_len += dp->rx_key_asdu.len-2;   

        // if( (input_data_len % 8 ) != 0)
        // {
        //     input_data_len = input_data_len + (8 - input_data_len % 8);
        // }

        print_hex("input data", input_data, input_data_len);

        //开始校验
        int valid = verify_hmac(dp, dp->C_session_key, dp->session_Key_len, input_data, input_data_len, &asdu->payload[pos], hln, dp->app->p_data->HMAC_algo, csq);
        log_trace("Verification (correct): %s\n", valid ? "Success" : "Failure");
        if (valid != 1)
        {
            return PROC_MAC_INVALID; //TEST
        }
        break;
    }
    default:
        log_trace("unknow COT");
        asdu->cot = (asdu->cot & 0xFF00) | (ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT) & 0xFF);
        SecurityEX_send_asdu(dp, asdu);
        RST = PROC_COT_INVALID;
        break;
    }
    return RST; 
}

static int procAsdu83_62351(security_t *dp, struct asdu_ex *asdu)
{
    Uint32 csq = 0;
    Uint16 usr = 0;
    Uint8  type,vsq;   
    Uint8 offset = 0;   
    int valid = 0;
    UINT8 RST = PROC_NOERR;

    Uint8 total_info_len = 0;     //信息体总长度 (信息体地址长度+信息体长度)
    Uint8 asdu_len = 0;

    // dp->rxed_ex_asdu = *asdu;
    // if (dp->key_status != KS_KST_OK)
    // {
    //     /* 会话密钥状态不是OK */
    //     log_trace("session key status not OK");
    //     return PROC_INVALID_KEY_STATUS;
    // }

    UINT8 COT = asdu->cot & 0xff;
    dp->origi_addr = ( asdu->cot >> 8 ) & 0xff;     //获取源地址
    dp->caa_rxed = asdu->ca; //获取公共地址
    
    switch (COT)
    {
    case ASDU_COT_60870_AUTH:
    {
        log_trace("Recved CAA: %d", asdu->ca);
        if(dp->app->addr_device != asdu->ca)
        {
            if((asdu->ca == 0xffff) || (asdu->ca == 0xff) || (asdu->ca == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
            {
                asdu->ca = dp->app->addr_device;
            }
            asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR);
            log_trace("unknow CAA");
            SecurityEX_send_asdu(dp, asdu);
            return PROC_INVALID_EXT_ASDU;
        }

        type = getUINT32FromUINT8Buff(&asdu->payload[offset++], ASDU_EX_DEF_ATTR.TI_sizeof);       //封装ASDU类型标识符
        log_trace("封装ASDU[%d]", type);
        
        vsq = getUINT32FromUINT8Buff(&asdu->payload[offset++], ASDU_EX_DEF_ATTR.VSQ_sizeof);       //封装ASDU可变结构限定词
        log_trace("封装VSQ[%d]", vsq);

        Uint8 sig_info_len = SecurityEX_asduType_map_len(type);   //计算单个信息体对象长度 


        if (vsq & 0x80)
        {
            /* 连续 */
            total_info_len = (vsq & 0x7f) * sig_info_len + dp->app->str_asdu.len_msg_addr;
        }
        else
        {
            //离散
            total_info_len = (vsq & 0x7f) * (sig_info_len + dp->app->str_asdu.len_msg_addr);
        }
        asdu_len = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof + ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof;
        asdu_len += total_info_len;
        log_trace("total_info_len[%d] sig_info_len [%d] asdu_len[%d]\n", total_info_len, sig_info_len, asdu_len);

        int i;
        for ( i = 0; i < dp->criticalAsduNum; i++)
        {
            /* code */
            if(type == KEY_ASDU[i])
            {
                break;
            }
        }
        if(i == dp->criticalAsduNum)
        {
            dp->non_key_asdu.type = type;
            dp->non_key_asdu.vsq = vsq;
            memcpy(dp->non_key_asdu.val, &asdu->payload[offset], asdu_len-2);   //从传送原因开始
            dp->non_key_asdu.len = asdu_len;
            dp->non_key_asdu_valid = 1;
            return PROC_INVALID_CRITICAL_ASDU;
        }

        //填充认证ASDU
        dp->rx_key_asdu.type = type;
        dp->rx_key_asdu.vsq = vsq;
        memcpy(dp->rx_key_asdu.val, &asdu->payload[offset], asdu_len-2);   //从传送原因开始
        dp->rx_key_asdu.len = asdu_len;

        offset = asdu_len;
        csq = getUINT32FromUINT8Buff(&asdu->payload[offset], AR_MSG_ATTR.CSQ_sizeof); //挑战序列号
        log_trace("csq[%d]", csq);
        // switch_csq = csq;
        offset += AR_MSG_ATTR.CSQ_sizeof;

        usr = getUINT32FromUINT8Buff(&asdu->payload[offset], AR_MSG_ATTR.USR_sizeof); //用户号
        if (usr != dp->usr)
        {
            log_trace("USR ERR");
            return PROC_USR_INVALID;
        }
        offset += AR_MSG_ATTR.USR_sizeof;

        //计算HMAC值
        Uint8 input_data[1024] = {0};
        Uint16 input_data_len = 0;
        
        Uint8 pos = 0;
        //输入挑战消息
        memcpy(&(input_data[input_data_len]), dp->tx_challenge_msg, 6);  
        input_data_len += 6;
        pos += 7;
        memcpy(&(input_data[input_data_len]), &(dp->tx_challenge_msg[pos]), dp->tx_challenge_msg_len - pos);
        input_data_len += (dp->tx_challenge_msg_len-pos);
        
        // pushUINT32ToUINT8Buff(asdu->ca, &input_data[input_data_len], ASDU_EX_DEF_ATTR.CA_sizeof);    //输入寻址信息
        // input_data_len += ASDU_EX_DEF_ATTR.CA_sizeof;

        log_trace("dp->rx_aggression_msg_len[%d]", dp->rx_aggression_msg_len);
        
        //输入侵略认证消息
        pos = 0;
        memcpy(&input_data[input_data_len], dp->rx_aggression_msg, 6); 
        input_data_len += 6;

        log_trace("dp->perr_hmac_algo[%d]", dp->perr_hmac_algo);
        pos += 7;
        if (dp->perr_hmac_algo == HMAC_SHA_256_8BYTE)
        {
            /* code */
            memcpy(&input_data[input_data_len], &(dp->rx_aggression_msg[pos]), dp->rx_aggression_msg_len-pos-8);
            input_data_len += (dp->rx_aggression_msg_len-pos-8);
        }
        else if (dp->perr_hmac_algo == HMAC_SHA_256_16BYTE)
        {
            memcpy(&input_data[input_data_len], &(dp->rx_aggression_msg[pos]), dp->rx_aggression_msg_len-pos-16);
            input_data_len += (dp->rx_aggression_msg_len-pos-16);
        }
        else if (dp->perr_hmac_algo == AES_GMAC)
        {
            memcpy(&input_data[input_data_len], &(dp->rx_aggression_msg[pos]), dp->rx_aggression_msg_len-pos-12);
            input_data_len += (dp->rx_aggression_msg_len-pos-12);
        }
        else
        {
            log_trace("HMAC algorithm is not supported.");
            return PROC_INVALID_MAL;
        }

        print_hex("input data", input_data, input_data_len);

        // Uint8 hmac_result[64];
        // Uint8 hmac_result_len;
        switch (dp->perr_hmac_algo) //使用最近一次认证挑战HMAC算法
        {
        case HMAC_SHA_256_8BYTE:
        {
            valid = verify_hmac(dp, dp->C_session_key, dp->session_Key_len, input_data, input_data_len, &asdu->payload[offset], 8, HMAC_SHA_256_8BYTE, 0);
            break;
        }
        case HMAC_SHA_256_16BYTE:
        {
            valid = verify_hmac(dp, dp->C_session_key, dp->session_Key_len, input_data, input_data_len, &asdu->payload[offset], 16, HMAC_SHA_256_16BYTE, 0);
            break;
        }
        case AES_GMAC:
        {
            valid = verify_hmac(dp, dp->C_session_key, dp->session_Key_len, input_data, input_data_len, &asdu->payload[offset], 12, AES_GMAC, csq);
            break;
        }
        default:
            log_trace("unknow hmac algo \n"); return -1;
        }

        if (valid != 1)
        {
            /* code */
            log_trace("HMAC INVALID");
            dp->ar_csq = 0;
            return PROC_MAC_INVALID; //TEST
        }
        log_trace("HMAC IS VALID");
        // dp->ar_csq = csq;   //获取主动认证CSQ
        CSQ = csq;  //获取主动认证CSQ
        // log_trace("switch_csq[%d]", switch_csq);
        break;
    }   
    default:
        log_trace("unknow COT");
        asdu->cot = (asdu->cot & 0xFF00) | (ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT) & 0xFF);
        SecurityEX_send_asdu(dp, asdu);
        RST = PROC_COT_INVALID;
        break;
    }

    // dp->sessionKeyChangesCnt++;
    // writeOutVarVal((void*)&dp->sessionKeyChangesCnt);

    // if(dp->sessionKeyChangesCnt >= dp->app->p_data->update_session_key_threshold)
    // {
    //     dp->AR_mode_activete = 0;
    //     dp->session_key_valid = 0;  //设置会话密钥无效   
    //     SecurityEX_set_session_Key_invalid(dp, SESSION_KEY_INVALID_STATION_REINIT);  
    // }

    dp->AR_req_cnt++;
    return RST;
}

static int procAsdu84_62351(security_t *dp, struct asdu_ex *asdu)
{   
    Uint8 rst = PROC_NOERR;
    Uint32 usr;
    Uint8 vsq;

    if(((asdu->vsq & 0x7f) != 1) || (asdu->vsq & 0x80))
    {
        return PROC_VSQ_FAIL;
    }

    // dp->rxed_ex_asdu = *asdu;

    UINT8 COT;
    COT = asdu->cot & 0xff;
    dp->origi_addr = (asdu->cot >> 8) & 0xff;     //获取源地址
    dp->caa_rxed = asdu->ca; //获取公共地址

    log_trace("COT: %d  ORIGI_ADDR: %d ", COT, dp->origi_addr);

    switch (COT)
    {
    case ASDU_COT_60870_KEEP_SESSION_KEY:       //认证会话密钥
    {
        log_trace("Recved CAA: %d", asdu->ca);
        if(dp->app->addr_device != asdu->ca)
        {
            if((asdu->ca == 0xffff) || (asdu->ca == 0xff) || (asdu->ca == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
            {
                asdu->ca = dp->app->addr_device;
            }
            asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR);
            log_trace("unknow CAA");
            SecurityEX_send_asdu(dp, asdu);
            return PROC_INVALID_EXT_ASDU;
        }

        usr = getUINT32FromUINT8Buff(&asdu->payload[0], KEY_STATUS_MSG_DEF_ATTR.USR_sizeof);     //获取用户号
        dp->kr_usr = usr;  //获取会话密钥状态请求的用户号，用于后续验证 7.5.3.3.3

        log_trace("usr[%d] dp->usr[%d]", usr, dp->usr); 
        if (usr != dp->usr)
        {
            log_trace("The user ID does not match."); 
            rst = PROC_USR_INVALID; 
            break;
        }
        dp->usr = usr;
        dp->ks_ksq ++;  
        vsq = 1;
        struct asdu_ex newASDU;
        //构造会话密钥状态
        makeASDU85_security_ex(dp, vsq, ASDU_COT_60870_KEEP_SESSION_KEY, dp->app->addr_device, &newASDU);      
        SecurityEX_send_asdu(dp, &newASDU);  //分段发送ASDU
        break;
    }
    default:
        log_trace("unknow COT");
        rst = PROC_COT_INVALID;
        asdu->cot = (asdu->cot & 0xFF00) | (ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT) & 0xFF);
        SecurityEX_send_asdu(dp, asdu);
        break;
    }
    return rst;
}


static int procAsdu86_62351(security_t *dp, struct asdu_ex *asdu)
{
    Uint8  rst = PROC_NOERR;
    Uint16 pos = 0;
    Uint16 ksq = 0;
    Uint16 usr = 0;
    Uint16 kwa = 0;
    Uint16 kst = 0;
    Uint16 mal = 0;
    Uint16 wkl = 0;

    log_trace("asdu->vsq[%d]", asdu->vsq);
    if(asdu->vsq != 1)
    {
        log_trace("vsq error");
        return -1;
    }

    // dp->rxed_ex_asdu = *asdu;

    dp->last_kc_msg = *asdu; //保存密钥更改请求ASDU

    UINT8 COT;
    COT = asdu->cot & 0xff;
    dp->origi_addr = (asdu->cot >> 8) & 0xff;     //获取源地址
    dp->caa_rxed = asdu->ca; //获取公共地址

    log_trace("COT: %d  ORIGI_ADDR: %d ", COT, dp->origi_addr);
    switch (COT)
    {
    case ASDU_COT_60870_KEEP_SESSION_KEY:
    {   
        log_trace("Recved CAA: %d", asdu->ca);
        if(dp->app->addr_device != asdu->ca)
        {
            if((asdu->ca == 0xffff) || (asdu->ca == 0xff) || (asdu->ca == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
            {
                asdu->ca = dp->app->addr_device;
            }
            asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR);
            log_trace("unknow CAA");
            SecurityEX_send_asdu(dp, asdu);
            return PROC_INVALID_EXT_ASDU;
        }

        ksq = getUINT32FromUINT8Buff(&asdu->payload[pos], KEY_CHANGE_MSG_DEF_ATTR.KSQ_sizeof);     //获取密钥变更序列号
        log_trace("ksq[%d]  dp->ks_ksq[%d]", ksq, dp->ks_ksq);
        // if (ksq != dp->ks_ksq)
        // {
        //     log_trace("KSQ ERR");
        //     dp->failSessionKeyChangesCnt++;
        //     rst = PROC_KSQ_INVALID;
        //     break;
        // }
        pos += KEY_CHANGE_MSG_DEF_ATTR.KSQ_sizeof;
        usr = getUINT32FromUINT8Buff(&asdu->payload[pos], KEY_CHANGE_MSG_DEF_ATTR.USR_sizeof);     //获取用户号
        log_trace("recved usr[%d] own usr[%d] kr_usr[%d]", usr, dp->usr, dp->kr_usr);
        if ((usr != dp->usr) || (dp->kr_usr != usr))           
        {
            log_trace("USR ERR");
            dp->failSessionKeyChangesCnt++;
            writeOutVarVal((void*)&dp->failSessionKeyChangesCnt);
            
            dp->discardedMsgCnt ++;
            writeOutVarVal((void*)&dp->discardedMsgCnt);
            rst = PROC_USR_INVALID;
            break;
        }
        pos += KEY_CHANGE_MSG_DEF_ATTR.USR_sizeof;
        wkl = getUINT32FromUINT8Buff(&asdu->payload[pos], KEY_CHANGE_MSG_DEF_ATTR.WKL_sizeof);     //获取包装密钥数据长度
        log_trace("WKL[%d]", wkl);
        pos += KEY_CHANGE_MSG_DEF_ATTR.WKL_sizeof;

        Uint8 plaintext[512] = {0};
        Uint8 offset = 0;
        Uint16 plaintext_len; 
        unsigned char key[] = {
            0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 
            0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 
            0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 
            0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 
        };
        
        int i;
        for ( i = 0; i < 32; i++)
        {
            if(key[i] != dp->update_key_aes[i])
            {
                log_trace("i=[%d] break", i);
                break;
            }
        }

        //密钥封装解密
        log_trace("unwrap parameter +++");
        print_hex("AES Key: ", dp->update_key_aes, dp->update_key_len);
        print_hex("ciphertext: ", &asdu->payload[pos], wkl);

        int rst = aes_key_unwrap_v2(dp->update_key_aes, dp->update_key_len * 8, &asdu->payload[pos], wkl, NULL, plaintext, &plaintext_len, NULL);     
        log_trace("rst[%d]", rst);
        log_trace("plaintext_len [%d] \n\t", plaintext_len);
        if(plaintext_len >= 512)
        {
            log_trace("plaintext_len error");
            return -1;
        }
        print_hex("plain text", plaintext, plaintext_len);

        //解析明文数据
        dp->session_Key_len = getUINT32FromUINT8Buff(&plaintext[offset], 2);    //读取会话密钥长度，2字节
        log_trace("dp->session_Key_len[%d]", dp->session_Key_len);
        if((dp->session_Key_len > 0 ) && (dp->session_Key_len <= PRIVATE_KEY_LEN))
        {
            // dp->failSessionKeyChangesCnt++;
            // writeOutVarVal((void*)&dp->failSessionKeyChangesCnt);
            // return PROC_FRAME_ERR;
            offset += 2;
            memset(dp->C_session_key, 0, PRIVATE_KEY_LEN);
            memcpy(dp->C_session_key, &plaintext[offset], dp->session_Key_len);  //控制方向密钥
            print_hex("C_session_key", dp->C_session_key, dp->session_Key_len);
            offset += dp->session_Key_len;

            memset(dp->M_session_key, 0, PRIVATE_KEY_LEN);
            memcpy(dp->M_session_key, &plaintext[offset], dp->session_Key_len);  //监视方向密钥
            print_hex("M_session_key", dp->M_session_key, dp->session_Key_len);
            offset += dp->session_Key_len;

            ksq = getUINT32FromUINT8Buff(&plaintext[offset], 4);    //获取密钥序列号
            offset+=4;
            log_trace("ksq[%d]", ksq);

            usr = getUINT32FromUINT8Buff(&plaintext[offset], 2);    //获取用户号
            log_trace("usr[%d]", usr);
            offset+=2;

            kwa = getUINT32FromUINT8Buff(&plaintext[offset], 1);    //获取密钥包装算法
            log_trace("kwa[%d]", kwa);
            offset+=1;

            kst = getUINT32FromUINT8Buff(&plaintext[offset], 1);    //获取密钥状态
            log_trace("kst[%d]", kst);
            offset+=1;

            mal = getUINT32FromUINT8Buff(&plaintext[offset], 1);    //获取MAC算法
            log_trace("mal[%d]", mal);
            offset+=1;  
        }
        log_trace("usr: %d kwa: %d kst: %d mal: %d", usr, kwa, kst, mal);
        log_trace("dp >> [usr: %d kwd_algo: %d ksq: %d key_status: %d HMAC_algo: %d]", dp->usr, dp->app->p_data->KWA_algo, dp->ks_ksq, dp->key_status, dp->app->p_data->HMAC_algo);
        if ((usr == dp->usr) &&                         //() || kst == dp->key_status  ksq == dp->ks_ksq
            (kwa == dp->app->p_data->KWA_algo) &&
            (dp->session_key_valid != 1)?(mal == 0):((mal == dp->app->p_data->HMAC_algo)))
        {
            dp->key_status = KS_KST_OK; //设置会话密钥状态
            dp->session_key_valid = 1;  //会话密钥有效
            dp->session_key_expried = 0; //会话密钥有效
            dp->AR_mode_activete = 0;   //禁止主动认证模式
            dp->sessionKeyChangesCnt = 0; //复位会话密钥变更计数器
            dp->flag_init = 0x55;       //复位初始化标志

            dp->authenFailCnt = 0;      //复位认证错误计数器
            writeOutVarVal((void*)&dp->authenFailCnt);
            log_trace("AUTH SUCCESS");
        }
        else
        {
            rst = PROC_WKD_INVALID;
            dp->session_key_valid = 0;  //会话密钥无效

            // dp->failSessionKeyChangesCnt++;
            // writeOutVarVal((void*)&dp->failSessionKeyChangesCnt);

            dp->authenFailCnt++;            //递增认证错误计数器
            writeOutVarVal((void*)&dp->authenFailCnt);

            dp->discardedMsgCnt ++;         //递增丢弃消息计数器
            writeOutVarVal((void*)&dp->discardedMsgCnt);    

            dp->key_status = KS_KST_AUTH_FAIL;  //认证错误
            log_trace("AUTU ERROR");
        }
        
        dp->ks_ksq ++;
        struct asdu_ex newASDU;
        if(makeASDU85_security_ex(dp, 1, ASDU_COT_60870_KEEP_SESSION_KEY, asdu->ca, &newASDU) == 0)
        {
            SecurityEX_send_asdu(dp, &newASDU);  //分段发送ASDU
            // dp->sessionKeyChangesCnt++; //递增会话密钥变更
            // writeOutVarVal((void*)&dp->sessionKeyChangesCnt);
            if(dp->key_status == KS_KST_OK)
            {
                dp->session_key_update_startup = 1;  //启动会话密钥更改计时器
                dp->session_key_update_interval = (dp->app->p_data->session_key_validity_period * 1000) / TIMER_TICK;   //复位会话密钥更改计时器间隔
                dp->next_time_session_key_expri = local_sys_sec + dp->app->p_data->session_key_validity_period;
            }
        }   
        break;
    }
    default:
        log_trace("unknow COT");
        asdu->cot = (asdu->cot & 0xFF00) | (ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT) & 0xFF);
        SecurityEX_send_asdu(dp, asdu);
        rst = PROC_COT_INVALID;
        break;
    }
    return rst; 
}

static void procAsdu87_62351(security_t *dp, struct asdu_ex *asdu)
{
    Uint16 offset = 0;
    Uint32 ksq = 0;
    Uint16 usr = 0;
    Uint16 aid = 0;
    Uint8  err = 0;
    CP56Time cp56;

    if(asdu->vsq != 1)
    {
        log_trace("vsq error");
        return;
    }

    UINT8 COT;
    COT = asdu->cot & 0xff;
    dp->origi_addr = (asdu->cot >> 8) & 0xff;     //获取源地址
    dp->caa_rxed = asdu->ca; //获取公共地址

    log_trace("COT: %d  ORIGI_ADDR: %d ", COT, dp->origi_addr);

    switch (COT)
    {
    case ASDU_COT_60870_AUTH:
    {
        log_trace("Recved CAA: %d", asdu->ca);
        if(dp->app->addr_device != asdu->ca)
        {
            if((asdu->ca == 0xffff) || (asdu->ca == 0xff) || (asdu->ca == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
            {
                asdu->ca = dp->app->addr_device;
            }
            asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR);
            log_trace("unknow CAA");
            SecurityEX_send_asdu(dp, asdu);
            return PROC_INVALID_EXT_ASDU;
        }

        ksq = getUINT32FromUINT8Buff(&asdu->payload[offset], ERR_MSG_ATTR.KSQ_sizeof);     //获取密钥变更序列号
        log_trace("ksq[%d]", ksq);
        offset += ERR_MSG_ATTR.KSQ_sizeof;

        usr = getUINT32FromUINT8Buff(&asdu->payload[offset], ERR_MSG_ATTR.USR_sizeof);     //获取密钥变更序列号
        log_trace("usr[%d]", usr);
        if (usr != dp->usr)
        {
            /* code */
            log_trace("USR ERR");
            break;
        }
        offset += ERR_MSG_ATTR.USR_sizeof;

        aid = getUINT32FromUINT8Buff(&asdu->payload[offset], ERR_MSG_ATTR.AID_sizeof);   //获取关联ID
        offset += ERR_MSG_ATTR.AID_sizeof;
        log_trace("AID[%d]", aid);
        if (aid != dp->aid)
        {
            /* code */
            log_trace("AID ERR");
            break;
        }
        err = getUINT32FromUINT8Buff(&asdu->payload[offset], ERR_MSG_ATTR.ERR_sizeof);   //获取错误代码
        offset += ERR_MSG_ATTR.ERR_sizeof;
        log_trace("err[%d]", err);
        //处理错误码
        switch (err)
        {
        case ERROR_AUTH_FAIL:
        {
            break;
        }
        case ERROR_UNEXPE_REPLY_MSG:
        {
            break;
        }
        case ERROR_NOT_REPLY_MSG:
        {
            break;
        }
        case ERROR_NOT_ALLOW_ARM:
        {
            break;
        }
        case ERROR_NOT_ALLOW_HMAC_ALGORITHM:
        {
            break;
        }
        case ERROR_AUTHOR_FAIL:
        {
            break;
        }
        case ERROR_NOT_ALLOW_OPTHION:
        {
            break;
        }
        case ERROR_INVALID_SIGNATURE:
        {
            break;
        }
        case ERROR_INVALID_AUTU_DATA:
        {
            break;
        }
        case ERROR_UNKNOW_USER:
        {
            break;
        }
        default:
            log_trace("unknow error");
            break;
        }

        Uint8 rst = parse_cp56time2a(&asdu->payload[offset], &cp56);
        log_trace("rst[%d]", rst);
        if (rst != 0)        //解析CP56Time
        {
            /* code */
            log_trace("parse CP56Time2a Err");
            break;
        }
        offset += ERR_MSG_ATTR.EMT_sizeof;

        Uint16 errlen = getUINT32FromUINT8Buff(&asdu->payload[offset], ERR_MSG_ATTR.ELN_sizeof);
        offset += ERR_MSG_ATTR.ELN_sizeof;
        log_trace("errlen[%d]", errlen);

        // dp->key_asdu_valid = 0;   //丢弃ASDU
        // dp->discardedMsgCnt ++; 
        // writeOutVarVal((void*)&dp->discardedMsgCnt);
        break;
    }
    default:
        log_trace("unknow COT");
        asdu->cot = (asdu->cot & 0xFF00) | (ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT) & 0xFF);
        SecurityEX_send_asdu(dp, asdu);
        break;
    }
}


static int makeASDU81_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu)
{
    if((dp == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;
    //DUI字段赋值
    pmsg->ti = S_CH_NA_1;
    pmsg->vsq = vsq;

    pmsg->cot = cot & 0xff;
    //镜像原地址
#ifdef MIRROR_ORIGI_ADDR
    pmsg->cot |= (dp->origi_addr << 8);
#endif

    pmsg->ca = ca;


    ++CSQ;
    
    Uint16 pos = 0;   //挑战消息起始位置
    //挑战序列号 
    log_trace("CSQ[%d] peer_csq[%d]", CSQ, dp->peer_csq);
    pushUINT32ToUINT8Buff(CSQ, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof);
    // dp->ar_csq ++;
    // if (CSQ > dp->ar_csq)
    // {
    //     pushUINT32ToUINT8Buff(CSQ, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof);
    // }
    // else
    // {
    //     pushUINT32ToUINT8Buff(dp->ar_csq + 1, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof);
    //     CSQ = dp->ar_csq;
    // }
    pos += CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof;

    //用户号
    if(dp->flag_init == 0x55)
    {
        pushUINT32ToUINT8Buff(0, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.USR_sizeof);
    }
    else
    {
        pushUINT32ToUINT8Buff(dp->usr, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.USR_sizeof);
    }
    pos += CHALLENGE_MSG_DEF_ATTR.USR_sizeof;
    
    //HMAC算法
    log_trace("p_data->HMAC_algo[%d]", dp->app->p_data->HMAC_algo);
    switch (dp->app->p_data->HMAC_algo)
    {
    case 3:
    {
        pushUINT32ToUINT8Buff(HMAC_SHA_256_8BYTE, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.HAL_sizeof);
        break;
    }
    case 4:
    {
        pushUINT32ToUINT8Buff(HMAC_SHA_256_16BYTE, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.HAL_sizeof);
        break;
    }
    case 6:
    {
        pushUINT32ToUINT8Buff(AES_GMAC, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.HAL_sizeof);
        break;
    }
    default:
        break;
    }
    pos += CHALLENGE_MSG_DEF_ATTR.HAL_sizeof;
    //挑战原因码
    pushUINT32ToUINT8Buff(dp->rsc, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.RSC_sizeof);
    pos += CHALLENGE_MSG_DEF_ATTR.RSC_sizeof;

    //伪随机挑战数据
    Uint16 sign_len = 0;  //数字签名长度

    Uint8 *sign = dsa_sign(dp->dsa_priv_key, pmsg->payload, pos, &sign_len);   //对挑战消息数字签名
    log_trace("raw sign_len[%d]", sign_len);
    if((4 <= dp->app->p_data->AuthChallengeDataLength <= 64) && (dp->app->p_data->AuthChallengeDataLength <= sign_len))
    {
        sign_len = dp->app->p_data->AuthChallengeDataLength;
    }
    log_trace("real sign len[%d]", sign_len);
    memcpy(&pmsg->payload[pos], &sign_len, CHALLENGE_MSG_DEF_ATTR.CLN_sizeof);   //挑战数据长度
    pos += CHALLENGE_MSG_DEF_ATTR.CLN_sizeof;
    memcpy(&pmsg->payload[pos], sign, sign_len);
    
    free(sign);
    pos += sign_len;    
    pmsg->payload_len = pos;
    log_trace("switch_csq[%d]", switch_csq);
    log_trace("payload_len = %d \n", pmsg->payload_len);
    return 0;
}

static int makeASDU82_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu, Uint8 hmacAlgo)
{
    if((dp == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;
    //DUI字段赋值
    Uint8 offset = 0;
    pmsg->ti = S_RP_NA_1;
    pmsg->vsq = vsq;

    pmsg->cot = cot;
//镜像原地址
#ifdef MIRROR_ORIGI_ADDR
    pmsg->cot |= (dp->origi_addr << 8);
#endif

    //处理公共地址
    log_trace("Recved CAA: %d", dp->caa_rxed);
    if(dp->app->addr_device != dp->caa_rxed)
    {
        if((dp->caa_rxed == 0xffff) || (dp->caa_rxed == 0xff) || (dp->caa_rxed == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
        {
            dp->caa_rxed = dp->app->addr_device;
        }
        pmsg->cot |= ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR) & 0xff;
    }

    pmsg->ca = ca;

    uint16_t pos = 0;
    
    //挑战序列号 
    pushUINT32ToUINT8Buff(dp->peer_csq, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.CSQ_sizeof);
    pos += REPLY_MSG_DEF_ATTR.CSQ_sizeof;

    //用户号
    // if(dp->flag_init != 0xaa)
    // {
    //     pushUINT32ToUINT8Buff(0, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
    //     pos += REPLY_MSG_DEF_ATTR.USR_sizeof;
    // }
    // else
    // {
    //     pushUINT32ToUINT8Buff(dp->usr, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
    //     pos += REPLY_MSG_DEF_ATTR.USR_sizeof;
    // }
    pushUINT32ToUINT8Buff(dp->usr, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
    pos += REPLY_MSG_DEF_ATTR.USR_sizeof;

    //HMAC长度
    switch (hmacAlgo)
    {
    case HMAC_SHA_256_8BYTE: 
    {
        pushUINT32ToUINT8Buff(8, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.HLN_sizeof);    //
        pos += REPLY_MSG_DEF_ATTR.HLN_sizeof;
        break;
    }
    case HMAC_SHA_256_16BYTE: 
    {
        pushUINT32ToUINT8Buff(16, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.HLN_sizeof);    //
        pos += REPLY_MSG_DEF_ATTR.HLN_sizeof;
        break;
    }
    case AES_GMAC: 
    {
        pushUINT32ToUINT8Buff(12, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.HLN_sizeof);    //
        pos += REPLY_MSG_DEF_ATTR.HLN_sizeof;
        break;
    }
    default:
        break;
    }
    //准备用于计算HMAC的输入数据
    Uint8     input_data[1024] = {0};
    Uint16    input_data_len = 0;

    //输入挑战消息
    offset = 0;
    memcpy(&input_data[input_data_len], &(dp->rx_challenge_msg[offset]), 6);   //挑战消息头
    input_data_len += 6;
    offset += 7;    //跳过挑战消息头和分片控制字段
    memcpy(&input_data[input_data_len], &(dp->rx_challenge_msg[offset]), dp->rx_challenge_msg_len - offset);   //挑战数据
    input_data_len += (dp->rx_challenge_msg_len - offset);

    // pushUINT32ToUINT8Buff(ca, &input_data[input_data_len], ASDU_EX_DEF_ATTR.CA_sizeof);     //寻址信息，这里用公共地址
    // input_data_len += ASDU_EX_DEF_ATTR.CA_sizeof;

    //先前的整个受挑战的ASDU
    pushUINT32ToUINT8Buff(dp->tx_key_asdu.type, &input_data[input_data_len], ASDU_EX_DEF_ATTR.TI_sizeof);  
    input_data_len += ASDU_EX_DEF_ATTR.TI_sizeof;
    
    pushUINT32ToUINT8Buff(dp->tx_key_asdu.vsq, &input_data[input_data_len], ASDU_EX_DEF_ATTR.VSQ_sizeof);  
    input_data_len += ASDU_EX_DEF_ATTR.VSQ_sizeof;

    memcpy(&input_data[input_data_len], dp->tx_key_asdu.val, dp->tx_key_asdu.len-2);    
    input_data_len +=  dp->tx_key_asdu.len-2;
    
    // if( (input_data_len % 8 ) != 0)
    // {
    //     input_data_len = input_data_len + (8 - input_data_len % 8);
    // }
    print_hex("input data", input_data, input_data_len);

    Uint8 hmac_result[32] = {0};
    Uint8 hmac_result_len = 0;
    switch (hmacAlgo)
    {
    case HMAC_SHA_256_8BYTE:
    {
        generate_hmac(dp->M_session_key, dp->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
        hmac_result_len = 8;
        break;
    }
    case HMAC_SHA_256_16BYTE:
    {
        generate_hmac(dp->M_session_key, dp->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
        hmac_result_len = 16;
        break;
    }
    case AES_GMAC:
    {
        Uint8 IV[12] = {0};
        Uint8 tag[12] = {0};
        log_trace("switch_csq[%d]", switch_csq);
        uint8_t iv_len = aes_gmac_IV(1, dp->usr, dp->ks_ksq, switch_csq, IV);    //计算初始化向量
        print_hex("IV", IV, 12);
        aes_gmac(dp->M_session_key, dp->session_Key_len, IV, iv_len, input_data, input_data_len, tag, 12);
        print_hex("gmac tag ", tag, 12);
        memcpy(hmac_result, tag, 12);
        hmac_result_len = 12;
        break;
    }
    default:
        log_trace("unknow hmac algo \n"); return -1;
    }
    
    //HMAC
    print_hex("hmac", hmac_result, hmac_result_len);
    memcpy(&pmsg->payload[pos], hmac_result, hmac_result_len);
    pos += hmac_result_len;

    if(dp->flag_init == 0x55)
    {
        dp->flag_init = 0xaa;
        dp->AR_mode_activete = 1;   //激活侵略模式请求
        log_trace("securty init finish: AR_mode_activete = %d \n", dp->AR_mode_activete);
    }

    pmsg->payload_len = pos;
    dp->reply_cnt ++;
    log_trace("payload_len = %d \n", pmsg->payload_len);
    return 0;
}

int makeASDU83_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asduEX, OBJ_ASDU_60870 *asdu)
{   
    if((dp == NULL) || (asduEX == NULL)) return -1;


    // *asduEX = dp->rxed_ex_asdu;
    // //处理公共地址
    // log_trace("Recved CAA: %d", dp->caa_rxed);
    // if(dp->app->addr_device != dp->caa_rxed)
    // {
    //     if((dp->caa_rxed == 0xffff) || (dp->caa_rxed == 0xff) || (dp->caa_rxed == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
    //     {
    //         dp->caa_rxed = dp->app->addr_device;
    //     }
    //     asduEX->cot |= ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR) & 0xff;
    //     return 0;
    // }
    
    //DUI字段赋值
    Uint8 offset = 0;
    asduEX->ti = S_AR_NA_1;
    asduEX->vsq = vsq;

    asduEX->cot = cot;
    
    //镜像原地址
#ifdef MIRROR_ORIGI_ADDR
    asduEX->cot |= (dp->origi_addr << 8);
#endif


    asduEX->ca = dp->caa_rxed;

    Uint16 pos = 0;
    //封装的标准asdu
    pushUINT32ToUINT8Buff(asdu->type, &asduEX->payload[pos], ASDU_EX_DEF_ATTR.TI_sizeof); //类型标识符
    pos += ASDU_EX_DEF_ATTR.TI_sizeof;
    pushUINT32ToUINT8Buff(asdu->vsq, &asduEX->payload[pos], ASDU_EX_DEF_ATTR.VSQ_sizeof); //可变结构限定词
    pos += ASDU_EX_DEF_ATTR.VSQ_sizeof;
    memcpy(&asduEX->payload[pos], asdu->val, asdu->len-2);  //从cot开始

    
    pos += asdu->len-2;

    // ++dp->ar_csq;
    CSQ++;
    log_trace("CSQ = %d", CSQ);
    // pushUINT32ToUINT8Buff(dp->peer_csq + dp->AR_req_cnt + 1, &asduEX->payload[pos], AR_MSG_ATTR.CSQ_sizeof);
    pushUINT32ToUINT8Buff(CSQ, &asduEX->payload[pos], AR_MSG_ATTR.CSQ_sizeof);
    pos += AR_MSG_ATTR.CSQ_sizeof;

    //用户号
    log_trace("usr = %d", dp->usr);
    pushUINT32ToUINT8Buff(dp->usr, &asduEX->payload[pos], AR_MSG_ATTR.USR_sizeof);
    pos += AR_MSG_ATTR.USR_sizeof;

    asduEX->payload_len = pos;

    //计算HMAC
    Uint8 input_data[1024] = {0};
    Uint16 input_data_len = 0;

    //输入最近收到的挑战消息
    offset = 0;
    memcpy(&input_data[input_data_len], &(dp->rx_challenge_msg[offset]), 6);
    input_data_len += 6;
    offset += 7;
    memcpy(&input_data[input_data_len], &(dp->rx_challenge_msg[offset]), dp->rx_challenge_msg_len - offset);
    input_data_len += dp->rx_challenge_msg_len - offset;

    //输入寻址信息
    // pushUINT32ToUINT8Buff(ca, &input_data[input_data_len], ASDU_EX_DEF_ATTR.CA_sizeof);
    // input_data_len += ASDU_EX_DEF_ATTR.CA_sizeof;

    //输入认证数据
    pushUINT32ToUINT8Buff(asduEX->ti, &input_data[input_data_len], ASDU_EX_DEF_ATTR.TI_sizeof); input_data_len += ASDU_EX_DEF_ATTR.TI_sizeof;
    pushUINT32ToUINT8Buff(asduEX->vsq, &input_data[input_data_len], ASDU_EX_DEF_ATTR.VSQ_sizeof); input_data_len += ASDU_EX_DEF_ATTR.VSQ_sizeof;
    pushUINT32ToUINT8Buff(asduEX->cot, &input_data[input_data_len], ASDU_EX_DEF_ATTR.COT_sizeof); input_data_len += ASDU_EX_DEF_ATTR.COT_sizeof;
    pushUINT32ToUINT8Buff(asduEX->ca, &input_data[input_data_len], ASDU_EX_DEF_ATTR.CA_sizeof); input_data_len += ASDU_EX_DEF_ATTR.CA_sizeof;

    memcpy(&input_data[input_data_len], &(asduEX->payload[0]), asduEX->payload_len); //整个封装ASDU数据
    input_data_len += asduEX->payload_len;

    print_hex("input data", input_data, input_data_len);
    
    Uint8 hmac_result[32] = {0};
    Uint8 hmac_result_len = 0;
    switch (dp->perr_hmac_algo)
    {
    case HMAC_SHA_256_8BYTE:
    {
        generate_hmac(dp->M_session_key, dp->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
        hmac_result_len = 8; 
        break;
    }
    case HMAC_SHA_256_16BYTE:
    {
        generate_hmac(dp->M_session_key, dp->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
        hmac_result_len = 16;
        break;
    }
    case AES_GMAC:
    {
        Uint8 IV[12] = {0};
        Uint8 tag[12] = {0};
        log_trace("switch_csq[%d]", switch_csq);
        uint8_t iv_len = aes_gmac_IV(dp->app->addr_device, dp->usr, dp->ks_ksq, switch_csq, IV);
        aes_gmac(dp->M_session_key, dp->session_Key_len, IV, iv_len, input_data, input_data_len, tag, sizeof(tag));
        hmac_result_len = 12;
        break;
    }
    default:
        log_trace("unknow hmac algo \n"); return -1;
    }
    //HMAC长度
    // pushUINT32ToUINT8Buff(hmac_result_len, pos, REPLY_MSG_DEF_ATTR.HLN_sizeof);
    // pos += REPLY_MSG_DEF_ATTR.HLN_sizeof;

    //HMAC
    memcpy(&asduEX->payload[pos], hmac_result, hmac_result_len);
    pos += hmac_result_len;

    asduEX->payload_len = pos;
    log_trace("payload_len = %d \n", asduEX->payload_len);
    return 0;
}

static int makeASDU84_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu)
{
    if((dp == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;

    Uint8 offset = 0;
    //DUI字段赋值
    pmsg->ti = S_KR_NA_1;
    pmsg->vsq = vsq;

    pmsg->cot = cot;
    //镜像原地址
#ifdef MIRROR_ORIGI_ADDR
    pmsg->cot |= (dp->origi_addr << 8);
#endif

    pmsg->ca = ca;
    
    Uint8 *pos = &pmsg->payload[offset];
    //用户号
    memcpy(pos, &dp->usr, CHALLENGE_MSG_DEF_ATTR.USR_sizeof);
    pos += CHALLENGE_MSG_DEF_ATTR.USR_sizeof;

    pmsg->payload_len = pos - pmsg->payload;
    log_trace("payload_len = %d \n", pmsg->payload_len);
    return 0;
}

static int makeASDU85_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu)
{
    if((dp == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;

    Uint8 offset = 0;
    Uint16 kcl; /*密钥状态挑战消息长度*/
    
    //DUI字段赋值
    pmsg->ti = S_KS_NA_1;
    pmsg->vsq = vsq;

    pmsg->cot = cot;
    //镜像原地址
#ifdef MIRROR_ORIGI_ADDR
    pmsg->cot |= (dp->origi_addr << 8);
#endif

    //处理公共地址
    log_trace("Recved CAA: %d", dp->caa_rxed);
    if(dp->app->addr_device != dp->caa_rxed)
    {
        if((dp->caa_rxed == 0xffff) || (dp->caa_rxed == 0xff) || (dp->caa_rxed == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
        {
            dp->caa_rxed = dp->app->addr_device;
        }
        pmsg->cot |= ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR) & 0xff;
    }

    pmsg->ca = dp->caa_rxed;

    // Uint8 *pos = &pmsg->payload[offset];  
    uint16_t pos = 0;
    //密钥变更序列号
    pushUINT32ToUINT8Buff(dp->ks_ksq, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.KSQ_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.KSQ_sizeof;
    //用户号
    pushUINT32ToUINT8Buff(dp->usr, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.USR_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.USR_sizeof;
    //密钥封装算法
    pushUINT32ToUINT8Buff(dp->app->p_data->KWA_algo, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.KWA_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.KWA_sizeof;
    //密钥状态
    pushUINT32ToUINT8Buff(dp->key_status, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.KST_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.KST_sizeof;
    //HMAC算法
    log_trace("session_key_valid[%d]", dp->session_key_valid);
    if (dp->session_key_valid == 1)
    {
        /* 会话密钥有效 */
        pushUINT32ToUINT8Buff(dp->app->p_data->HMAC_algo, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.MAL_sizeof);
    }
    else
    {
        Uint8 hmac_algo = 0;  //会话密钥无效
        pushUINT32ToUINT8Buff(hmac_algo, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.MAL_sizeof);
    }
    pos += KEY_STATUS_MSG_DEF_ATTR.MAL_sizeof;

    log_trace("key_status: %d", dp->key_status);
    if(dp->key_status == KS_KST_OK) /*如果密钥状态=1，则包含伪随机挑战数据*/
    {
        //伪随机挑战数据
        Uint16 sign_len = 0;  //数字签名长度
        Uint8 *sign = dsa_sign(dp->dsa_priv_key, pmsg->payload, pos, &sign_len);   //对挑战消息数字签名
        log_trace("sign_len[%d]", sign_len);
        print_hex("sign", sign, sign_len);
        
        if((4 <= dp->app->p_data->AuthChallengeDataLength <= 64) && (dp->app->p_data->AuthChallengeDataLength <= sign_len))
        {
            sign_len = dp->app->p_data->AuthChallengeDataLength;
        }

        kcl = sign_len;
        pushUINT32ToUINT8Buff(kcl, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CLN_sizeof);   //挑战数据长度
        pos += CHALLENGE_MSG_DEF_ATTR.CLN_sizeof;
        memcpy(&pmsg->payload[pos], sign, sign_len);
        pos += sign_len;  
        free(sign); 
    }
    else
    {
        kcl = 0;
        pushUINT32ToUINT8Buff(kcl, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CLN_sizeof);   //挑战数据长度
        pos += CHALLENGE_MSG_DEF_ATTR.CLN_sizeof;
    }

    if (dp->session_key_valid)
    {
        //计算HMAC
        Uint8 input_data[2048] = {0};
        Uint8 *input_pos = input_data;
        //填充上一次收到的密钥变更消息整个ASDU
        pushUINT32ToUINT8Buff(dp->last_kc_msg.ti, input_pos, ASDU_EX_DEF_ATTR.TI_sizeof);   //类型标识符
        input_pos += ASDU_EX_DEF_ATTR.TI_sizeof;
        pushUINT32ToUINT8Buff(dp->last_kc_msg.vsq, input_pos, ASDU_EX_DEF_ATTR.VSQ_sizeof);   //可变结构限定词
        input_pos += ASDU_EX_DEF_ATTR.VSQ_sizeof;
        pushUINT32ToUINT8Buff(dp->last_kc_msg.cot, input_pos, ASDU_EX_DEF_ATTR.COT_sizeof);   //传送原因
        input_pos += ASDU_EX_DEF_ATTR.COT_sizeof;
        pushUINT32ToUINT8Buff(dp->last_kc_msg.ca, input_pos, ASDU_EX_DEF_ATTR.CA_sizeof);   //公共地址
        input_pos += ASDU_EX_DEF_ATTR.CA_sizeof;
        // pushUINT32ToUINT8Buff(dp->last_kc_msg.segment, input_pos, ASDU_EX_DEF_ATTR.ASC_sizeof);   //分段控制
        // input_pos += ASDU_EX_DEF_ATTR.ASC_sizeof;

        //负载数据
        memcpy(input_pos, dp->last_kc_msg.payload, dp->last_kc_msg.payload_len);    
        input_pos += dp->last_kc_msg.payload_len;

        Uint16 input_data_len = input_pos - input_data;     //输入数据长度
        log_trace("input_data_len [%d] \n\t", input_data_len);
        print_hex("input_data", input_data, input_data_len);

        Uint8 hmac_result[32] = {0};
        Uint8 hmac_result_len = 0;

        log_trace("p_data->HMAC_algo[%d]", dp->app->p_data->HMAC_algo);
        switch (dp->app->p_data->HMAC_algo)
        {
        case HMAC_SHA_256_8BYTE:
        {
            generate_hmac(dp->M_session_key, dp->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
            print_hex("hmac_result", hmac_result, hmac_result_len);
            memcpy(&pmsg->payload[pos], hmac_result, 8);   
            pos += 8;
            break;
        }
        case HMAC_SHA_256_16BYTE:
        {
            generate_hmac(dp->M_session_key, dp->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
            print_hex("hmac_result", hmac_result, hmac_result_len);
            memcpy(&pmsg->payload[pos], hmac_result, 16);   
            pos += 16;
            break;
        }
        case AES_GMAC:
        {
            Uint8 IV[12] = {0};
            Uint8 tag[12] = {0};
            log_trace("CSQ[%d] PEER_CSQ[%d] switch_csq[%d]  ar_csq[%d]", CSQ, dp->peer_csq, switch_csq, dp->ar_csq);
            uint8_t iv_len = aes_gmac_IV(dp->app->addr_device, dp->usr, dp->ks_ksq, switch_csq, IV);
            print_hex("IV", IV, 12);
            aes_gmac(dp->M_session_key, dp->session_Key_len, IV, iv_len, input_data, input_data_len, tag, sizeof(tag));
            print_hex("gmac tag", tag, 12);
            memcpy(&pmsg->payload[pos], tag, 12);
            pos += 12;
            break;
        }
        default:
            log_trace("unknow HMAC algo \n"); return -1;
        }
    }

    pmsg->payload_len = pos;
    
    log_trace("payload_len = %d \n", pmsg->payload_len);
    return 0;
}

static int makeASDU87_security_ex(security_t *dp, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu)
{
    if((dp == NULL) || (asdu == NULL)) return -1;
    struct asdu_ex *pmsg = asdu;
    //DUI字段赋值
    pmsg->ti = S_ER_NA_1;
    pmsg->vsq = vsq;
    
    pmsg->cot = cot;
//     //镜像原地址
#ifdef MIRROR_ORIGI_ADDR
    pmsg->cot |= (dp->origi_addr << 8);
#endif

    pmsg->ca = ca;

    uint16_t pos = 0;

    //密钥变更序列号
    pushUINT32ToUINT8Buff(dp->ks_ksq, &pmsg->payload[pos], ERR_MSG_ATTR.KSQ_sizeof);
    pos += ERR_MSG_ATTR.KSQ_sizeof;
    //用户编号
    pushUINT32ToUINT8Buff(dp->usr, &pmsg->payload[pos], ERR_MSG_ATTR.USR_sizeof);
    pos += ERR_MSG_ATTR.USR_sizeof;
    //关联AID
    pushUINT32ToUINT8Buff(dp->aid, &pmsg->payload[pos], ERR_MSG_ATTR.AID_sizeof);
    pos += ERR_MSG_ATTR.AID_sizeof;
    //错误码
    pushUINT32ToUINT8Buff(dp->err_msg.errcode, &pmsg->payload[pos], ERR_MSG_ATTR.ERR_sizeof);
    pos += ERR_MSG_ATTR.ERR_sizeof;
    //错误时间戳

    OBJ_TIME curTime;
    getSysTime(&curTime);
    log_trace("year: %d month: %d day: %d hour: %d min: %d msec: %d",   curTime.year, 
                                                                        curTime.mon,
                                                                        curTime.day,
                                                                        curTime.min,
                                                                        curTime.sec,
                                                                        curTime.ms);
 
    UINT16 cp56ms = curTime.ms + curTime.sec * 1000;
    //毫秒
    pmsg->payload[pos++] = cp56ms & 0xff;
    pmsg->payload[pos++] = (cp56ms >> 8) & 0xff;
    //分钟
    pmsg->payload[pos++] =  curTime.min & 0x3f;

    if((dp->app->p_data->ucClockSyncExpired != 0) || (dp->app->p_data->ucClockSyncFini != 1))
    {
        log_trace("set timestamp invalid");
        pmsg->payload[pos] |= 0x80;
    }
    else
    {
        log_trace("set timestamp valid");
        pmsg->payload[pos] &= 0x7f;
    }
    //小时
    pmsg->payload[pos++] = curTime.hour & 0x1f;
    //日期
    pmsg->payload[pos++] = curTime.day & 0x1f;
    //月份
    pmsg->payload[pos++] = curTime.mon & 0x0f;
    //年份
    pmsg->payload[pos++] = ((curTime.year - 2000) & 0x7f);

    // getSysTime(&dp->err_msg.CP56);
    // OBJ_TIME time = dp->err_msg.CP56;

    // int tmp = time.sec * 1000 + time.ms;
    // pmsg->payload[pos++] = tmp & 0xff;
    // pmsg->payload[pos++] = (tmp >> 8) & 0xff;
    // pmsg->payload[pos++] = time.min & 0x3f;
    // pmsg->payload[pos++] = time.hour & 0x1f;
    // pmsg->payload[pos++] = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
    // pmsg->payload[pos++] = time.mon & 0x0f;
    // pmsg->payload[pos++] = (time.year % 100) & 0x7f;

    //错误长度
    if (dp->err_msg.errtext != NULL)
    {
        /* code */
        dp->err_msg.errlen = strlen(dp->err_msg.errtext);
    }
    else
    {
        dp->err_msg.errlen = 0;
    }
    
    pushUINT32ToUINT8Buff(dp->err_msg.errlen, &pmsg->payload[pos], ERR_MSG_ATTR.ELN_sizeof);
    pos += ERR_MSG_ATTR.ELN_sizeof;
    //错误文本
    if((dp->err_msg.errtext) && (dp->err_msg.errlen > 0))
    {
        memcpy(&pmsg->payload[pos], dp->err_msg.errtext, dp->err_msg.errlen);
        pos += dp->err_msg.errlen;
    }
    dp->snd_err_cnt ++;
    pmsg->payload_len = pos;
    log_trace("payload_len = %d \n", pmsg->payload_len);
    return 0;
}


static int makeASDU41_security_ex_2(security_t *dp, uint8_t vsq, Uint8 cot, OBJ_ASDU_60870 *asdu, SecurityStatInfo *info)
{   
    Uint8 pos = 0;
    Uint8 sq = vsq & 0x80;
    Uint8 num = vsq & 0x7f;

    asdu->type = S_IT_TC_1;
    asdu->vsq = vsq;  

    pushUINT32ToUINT8Buff(cot, &asdu->val[pos], ASDU_EX_DEF_ATTR.COT_sizeof);
    pos += ASDU_EX_DEF_ATTR.COT_sizeof;
    pushUINT32ToUINT8Buff(dp->app->addr_device, &asdu->val[pos], ASDU_EX_DEF_ATTR.CA_sizeof);
    pos += ASDU_EX_DEF_ATTR.CA_sizeof;

    int i;
    // log_trace("sq[%d]", sq);
    if (sq != 0)
    {
        /* 信息体地址连续 */
        pushUINT32ToUINT8Buff(info->IOA, &asdu->val[pos], dp->app->str_asdu.len_msg_addr);       /*信息体地址*/
        pos += dp->app->str_asdu.len_msg_addr;
        for ( i = 0; i < num; i++)
        {
            pushUINT32ToUINT8Buff(info[i].AID, &asdu->val[pos], 2);          /*关联ID*/
            pos += 2;
            pushUINT32ToUINT8Buff(info[i].bcr.counter_reading, &asdu->val[pos], 4);  /*BCR*/
            pos += 4;

            // info[i].bcr.sequence_notation.bit.sq ++;
            // if((dp->app->p_data->ucClockSyncExpired != 0) || (dp->app->p_data->ucClockSyncFini != 1))
            // {
            //     log_trace("Timestamp Is Invalid");
            //     info[i].bcr.sequence_notation.bit.iv = 1;
            // }
            // else
            // {
            //     log_trace("Timestamp Is valid");
            //     info[i].bcr.sequence_notation.bit.iv = 0;
            // }
            
            info[i].bcr.sequence_notation.all = 0;
            pushUINT32ToUINT8Buff(info[i].bcr.sequence_notation.all, &asdu->val[pos], 1);    
            pos += 1;  

            if((dp->app->p_data->ucClockSyncExpired != 0) || (dp->app->p_data->ucClockSyncFini != 1))
            {
                info[i].cp56.bytes[2] |= 0x80;      //分钟最高位
            }
            else
            {
                info[i].cp56.bytes[2] &= 0x7f;      
            }

            memcpy(&asdu->val[pos], info[i].cp56.bytes, 7);      /*CP56*/
            pos += 7;
        }
    }
    else
    {   
        /*信息体地址离散*/
        for ( i = 0; i < num; i++)
        {
            pushUINT32ToUINT8Buff(info->IOA, &asdu->val[pos], dp->app->str_asdu.len_msg_addr);    /*信息体地址*/
            pos += dp->app->str_asdu.len_msg_addr;
            pushUINT32ToUINT8Buff(info[i].AID, &asdu->val[pos], 2);  /*关联ID*/
            pos += 2;
            pushUINT32ToUINT8Buff(info[i].bcr.counter_reading, &asdu->val[pos], 4);  /*BCR*/
            pos += 4;
                        
            // info[i].bcr.sequence_notation.bit.sq ++;
            // if((dp->app->p_data->ucClockSyncExpired != 0) || (dp->app->p_data->ucClockSyncFini != 1))
            // {
            //     log_trace("Timestamp Is Invalid");
            //     info[i].bcr.sequence_notation.bit.iv = 1;
            // }
            // else
            // {
            //     log_trace("Timestamp Is valid");
            //     info[i].bcr.sequence_notation.bit.iv = 0;
            // }
            info[i].bcr.sequence_notation.all = 0;
            pushUINT32ToUINT8Buff(info[i].bcr.sequence_notation.all, &asdu->val[pos], 1); 
            pos += 1;

            if((dp->app->p_data->ucClockSyncExpired != 0) || (dp->app->p_data->ucClockSyncFini != 1))
            {
                log_trace("set timestamp IV");
                info[i].cp56.bytes[2] |= 0x80;      
            }
            else
            {
                log_trace("reset timestamp IV");
                info[i].cp56.bytes[2] &= 0x7f;      
            }

            memcpy(&asdu->val[pos], info[i].cp56.bytes, 7);  /*CP56*/
            pos += 7;
        }
    }
    asdu->len = pos + 2;
    return 0;
}
