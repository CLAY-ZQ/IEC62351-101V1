/*
 * @Author: clay
 * @Date: 2026-03-26 21:16:05
 * @LastEditors: clay
 * @LastEditTime: 2026-03-30 13:44:41
 * @FilePath: \IEC101_IEC62351-2026年3月24日140451\rtpd.hmi\hmi2.1\app_101S\src\security_v2.c
 * @Description: 
 * 
 * Copyright (c) 2025 by ${git_name_email}, All Rights Reserved. 
 */
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>  // 包含atoi函数（字符串转整数）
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

#include "security_v2.h"
#include "stateMachine.h"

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

/*ASDU分段控制状态机状态*/
enum {IDLE, ASSEMBLY};


// 环形缓冲区最大容量（固定128个事件）
#define EVENT_RINGBUF_MAX_SIZE 128

/**
 * @brief 事件环形缓冲区结构体（数组实现）
 */
typedef struct {
    struct event buffer[EVENT_RINGBUF_MAX_SIZE];
    size_t head;
    size_t tail;
    size_t count;
} event_ringbuf;

/**
 * @brief 初始化环形缓冲区
 * @param buf 环形缓冲区指针
 */
void event_ringbuf_init(event_ringbuf *buf)
{
    if (buf == NULL) return;
    buf->head = 0;
    buf->tail = 0;
    buf->count = 0;
    memset(buf->buffer, 0, sizeof(buf->buffer));
}

/**
 * @brief 向环形缓冲区入队一个事件
 * @param buf 环形缓冲区指针
 * @param ev 要入队的事件
 * @return 成功返回0，缓冲区满返回-1
 */
int event_ringbuf_enqueue(event_ringbuf *buf, const struct event *ev)
{
    // 参数合法性检查
    if (buf == NULL || ev == NULL) return -1;

    // 缓冲区已满，无法入队
    if (buf->count >= EVENT_RINGBUF_MAX_SIZE) {
        return -1;
    }

    // 将事件拷贝到缓冲区（值拷贝）
    buf->buffer[buf->tail] = *ev;
    // 写索引后移，循环取模
    buf->tail = (buf->tail + 1) % EVENT_RINGBUF_MAX_SIZE;
    // 有效事件数+1
    buf->count++;

    return 0;
}

/**
 * @brief 从环形缓冲区出队一个事件
 * @param buf 环形缓冲区指针
 * @param ev 存储出队事件的指针
 * @return 成功返回0，缓冲区空返回-1
 */
int event_ringbuf_dequeue(event_ringbuf *buf, struct event *ev)
{
    // 参数合法性检查
    if (buf == NULL || ev == NULL) return -1;

    // 缓冲区为空，无法出队
    if (buf->count == 0) {
        return -1;
    }

    // 将队头事件拷贝出去
    *ev = buf->buffer[buf->head];
    // 读索引后移，循环取模
    buf->head = (buf->head + 1) % EVENT_RINGBUF_MAX_SIZE;
    // 有效事件数-1
    buf->count--;

    return 0;
}

/**
 * @brief 判断环形缓冲区是否为空
 */
bool event_ringbuf_is_empty(const event_ringbuf *buf)
{
    return (buf == NULL) || (buf->count == 0);
}

/**
 * @brief 判断环形缓冲区是否已满
 */
bool event_ringbuf_is_full(const event_ringbuf *buf)
{
    return (buf != NULL) && (buf->count >= EVENT_RINGBUF_MAX_SIZE);
}

/**
 * @brief 获取当前缓冲区中的事件数量
 */
size_t event_ringbuf_count(const event_ringbuf *buf)
{
    return (buf == NULL) ? 0 : buf->count;
}

/**
 * @brief 清空环形缓冲区
 */
void event_ringbuf_clear(event_ringbuf *buf)
{
    if (buf == NULL) return;
    event_ringbuf_init(buf);
}



struct security_v2 {
    Uint8                     is_active;                                                              /**< 安全组件激活状态 */
    struct stateMachine       stateMachine;                                                           /**< 状态机 */
    event_ringbuf             eventRingbuf;                                                           /**< 事件环形缓冲区 */
    Uint8                     criticalASDU[64];                                                       /**< 关键asdu */
    Uint8                     flag_init;                                                              /**< 初始化标志，=0x55(初始化未完成) =0xaa(初始化完成) */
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
    Uint16                    rsc;                                                                    /**< 挑战原因码*/                                                   /**< 更新密钥长度 */
    Uint8                     C_session_key[PRIVATE_KEY_LEN];                                         /**< 控制方向会话密钥 */
    Uint8                     M_session_key[PRIVATE_KEY_LEN];                                         /**< 监视方向会话密钥 */
    Uint16                    session_Key_len;                                                        /**< 会话密钥长度 */
    Uint8                     update_key_aes[256];                                                     /**< AES更新密钥 */
    Uint16                    update_key_len;                                                         /**< 更新密钥长度,bit位 */
    Uint32                    snd_cnt_amr;                                                            /**< 主动认证请求发送计数器 */
    Uint32                    ks_ksq;                                                                 /**< 密钥改变序列号 */
    struct asdu_ex            last_kc_msg;                                                            /**< 上一次收到的密钥变更消息 */
    APP_60870                 *app;                                                                   
    Uint8                     cur_status;                                                             /**< ASDU分段控制状态机状态 */
    Uint8                     asn;                                                                    /**< 分段控制序号 */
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
    Uint32                    session_key_update_interval;                                            /**< 会话密钥超时更新间隔 */
    Uint8                     session_key_update_startup;                                             /**< 会话密钥更改计数器启动标志 */
    Uint8                     session_key_expried;                                                    /**< 会话密钥过期标志 */
    Uint8                     session_key_overflow_changer;                                           /**< 超出USR预期会话密钥更改计数 */
    DSA                       *dsa_priv_key;
    DSA                       *dsa_pub_key;
    char                      pub_key_name[128];                                                     /**< DSA公钥文件名称 */
    char                      priv_key_name[128 ];                                                    /**< DSA私钥文件名称 */
    
    //状态机
    Uint8                     session_key_manage_FSMstatus;                                           /**< 会话密钥维护状态机状态 */
    Uint8                     challenge_reply_FSMstatus;                                              /**< 挑战应答状态机状态 */
    Uint8                     aggressive_mode_FSMstatus;                                              /**< 激进模式认证状态机状态 */
    
    // struct stateMachine       startM_session_key_manage;                                             /**< 会话密钥维护状态机 */
    // struct QueueTag           sessionKeyUpdateEventQueue;                                            /**< 会话密钥更新事件队列 */

    // struct stateMachine       startM_challenge_reply;                                                /**< 挑战应答状态机 */
    // struct stateMachine       startM_aggressive;                                                     /**< 主动认证状态机 */
    
    //安全统计
    Uint32                    unexpectedMsgCnt;                                                       /**< 意外消息计数器 */
    Uint32                    authorFailCnt;                                                          /**< 授权失败计数器 */
    Uint32                    authenFailCnt;                                                          /**< 认证失败计数器 */
    Uint32                    authenFailHis;                                                          /**< 认证失败历史计数 */
    Uint32                    replyTimeoutCnt;                                                        /**< 响应超时计数器 */
    Uint32                    rekeyDueToAuthenFailCnt;                                                /**< 因认证失败而更新密钥计数器 */
    Uint32                    rekeyDueToAuthenFailHis;                                                /**< 因认证失败而更新密钥历史计数 */
    Uint32                    totalMsgSendCnt;                                                        /**< 总消息发送计数器 */
    Uint32                    totalMsgSendHis;                                                        /**< 总消息发送历史计数 */
    Uint32                    totalMsgRecvCnt;                                                        /**< 总消息接受计数器 */
    Uint32                    totalMsgRecvHis;                                                        /**< 总消息接收历史计数 */
    Uint32                    criticalMsgSendCnt;                                                     /**< 关键消息发送计数器 */
    Uint32                    criticalMsgSendHis;                                                     /**< 关键消息发送历史计数 */
    Uint32                    criticalMsgRecvCnt;                                                     /**< 关键消息接受计数器 */
    Uint32                    criticalMsgRecvHis;                                                     /**< 关键消息接收历史计数 */
    Uint32                    discardedMsgCnt;                                                        /**< 被丢弃消息计数器 */
    Uint32                    discardedMsgHis;                                                        /**< 被丢弃消息历史计数 */
    Uint32                    errorMsgSendCnt;                                                        /**< 错误消息发送计数器 */
    Uint32                    errorMsgRecvCnt;                                                        /**< 错误消息接受计数器 */
    Uint32                    authenMsgPassCnt;                                                       /**< 认证通过计数器 */
    Uint32                    authenMsgPassHis;                                                       /**< 认证通过历史计数 */
    Uint32                    sessionKeyChangesCnt;                                                   /**< 会话密钥变更计数器 */
    Uint32                    sessionKeyChangesHis;                                                   /**< 会话密钥变更历史计数 */
    Uint32                    failSessionKeyChangesCnt;                                               /**< 会话密钥变更失败计数器 */
    Uint32                    updateKeyChangesCnt;                                                    /**< 更新密钥变更计数器 */
    Uint32                    failUpdateKeyChangesCnt;                                                /**< 更新密钥变更失败计数器 */
    Uint32                    rekeyDueToRestartCnt;                                                   /**< 因重启而重置更新密钥计数器 */
};


/*本地方法*/
static DSA* load_dsa_private_key(const char* filename);
static DSA* load_dsa_public_key(const char* filename);
static int get_dsa_p_bits(DSA *dsa);

static int procAsdu84_62351(security_v2_t *self, struct asdu_ex *asdu);
static int procAsdu86_62351(security_v2_t *self, struct asdu_ex *asdu);

static int makeASDU81_security_ex(security_v2_t *self, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);
static int makeASDU82_security_ex(security_v2_t *self, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu, Uint8 hmacAlgo);
static int makeASDU85_security_ex(security_v2_t *self, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu);


// static void SecurityEX_set_session_Key_invalid(security_v2_t *self, enum eSessionKeyInvalidCondition condition)
// {
//     switch (condition)
//     {
//     case SESSION_KEY_INVALID_STATION_REINIT: self->key_status = KS_KST_NOT_INIT;  break;
//     case SESSION_KEY_INVALID_STATION_DISCONN: self->key_status = KS_KST_COMM_FAIL; break;
//     case SESSION_KEY_INVALID_SESSION_KEY_CHANGE_TIMEOUT: self->key_status = KS_KST_NOT_INIT; break;
//     case SESSION_KEY_INVALID_SESSION_KEY_CHANGE_EXCEED: self->key_status = KS_KST_NOT_INIT; break;
//     default:
//         break;
//     }
// }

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

static void security_reset(security_v2_t *self)
{
    self->flag_init = 0x55;
    // SecurityEX_set_session_Key_invalid(self, SESSION_KEY_INVALID_STATION_REINIT);
    self->key_status = SESSION_KEY_INVALID_STATION_REINIT;
    self->ks_ksq = 0;                                                         /**< 密钥改变序列号 */       
    self->AR_req_cnt = 0;                                                   /**< 侵略模式应答计数器 */     
    self->criticalAsduNum = 0;
    self->session_key_manage_FSMstatus = SESSION_KEY_IDLE;
    self->challenge_reply_FSMstatus = CN_RP_IDLE;
    self->aggressive_mode_FSMstatus = AGGRESSIVE_MODE_IDLE;
}

static Uint8  SecurityEX_parseCriticalASDU(char *criticalAsdu, Uint8 *output)
{
    if((criticalAsdu == NULL) || (output == NULL))
    {
        return;
    }   

    TRACE_EXCEPTION_PRINT("criticalAsdu[%s]", criticalAsdu);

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

// 从PEM文件加载DSA私钥（支持2048位）
static DSA* load_dsa_private_key(const char* filename) 
{
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("无法打开私钥文件");
        return NULL;
    }

    DSA* dsa = PEM_read_DSAPrivateKey(file, NULL, NULL, (void*)"triangle");
    fclose(file);

    if (!dsa) {
        fprintf(stderr, "加载DSA私钥失败\n");
        // handle_errors();
        return NULL;
    }

    // 验证p参数是否为2048位
    int p_bits = get_dsa_p_bits(dsa);
    TRACE_EXCEPTION_PRINT("DSA p位数: %d", p_bits);
    if (p_bits != 2048) {
        fprintf(stderr, "错误：私钥p参数不是2048位\n");
        DSA_free(dsa);
        return NULL;
    }

    return dsa;
}

// 从PEM文件加载DSA公钥（支持2048位）
static DSA* load_dsa_public_key(const char* filename) 
{
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("无法打开公钥文件");
        return NULL;
    }

    DSA* dsa = PEM_read_DSA_PUBKEY(file, NULL, NULL, (void*)"triangle");
    fclose(file);

    if (!dsa) {
        fprintf(stderr, "加载DSA公钥失败\n");
        // handle_errors();
        return NULL;
    }

    // 验证p参数是否为2048位
    int p_bits = get_dsa_p_bits(dsa);
    TRACE_EXCEPTION_PRINT("DSA p位数: %d", p_bits);
    if (p_bits != 2048) {
        fprintf(stderr, "错误:  公钥p参数不是2048位\n");
        DSA_free(dsa);
        return NULL;
    }

    return dsa;
}

// 辅助函数：获取DSA密钥的p参数位数（2048位验证）
static int get_dsa_p_bits(DSA *dsa) 
{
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

/* 安全扩展模块API开始  */

void SecurityEX_set_asdu_header_parameter(Uint8 cotSizeof, Uint8 caaSizeof)
{
    ASDU_EX_DEF_ATTR.COT_sizeof = cotSizeof;
    ASDU_EX_DEF_ATTR.CA_sizeof = caaSizeof;
}


// OBJ_ASDU_60870* Security_GetChallengeASDU(void *self)
// {
//     security_v2_t *self = (security_v2_t *)self;
//     if (self)
//     {
//         self->criticalMsgSendCnt ++;          /*如果收到关键asdu，应该也是用关键asdu响应*/
//         TRACE_EXCEPTION_PRINT("criticalMsgSendCnt[%d]", self->criticalMsgSendCnt);
//         return &self->rx_key_asdu;
//     }
//     return NULL;

// }

int SecurityEX_readUpdatekey(security_v2_t *self, const char *filename, uint8_t algo)
{
    if (filename == NULL)
    {
        /* code */
        TRACE_EXCEPTION_PRINT("filename is null");
        return -1;
    }

    // security_v2_t *self = (security_v2_t *)self;

    // 打开文件
    TRACE_EXCEPTION_PRINT("filename[%s]", filename);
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
    TRACE_EXCEPTION_PRINT("result[%s] len[%d]", result, len);

    memset(self->update_key_aes, 0, 256);
    self->update_key_len = 0;
    uint8_t _H, _L;
    switch (algo)
    {
    case KWA_AES_128:
    {
        if((len/2) != 16)
        {
            TRACE_EXCEPTION_PRINT("key len fail");
            break;
        }
        for ( i = 0; i < (len/2); i++)
        {
            char temp[3] = {0};
            // 提取两个字符作为临时字符串
            strncpy(temp, result + i * 2, 2);
            // 转换为十六进制数值（strtol支持大小写字母）
            self->update_key_aes[i] = (unsigned char)strtol(temp, NULL, 16);
        }
        self->update_key_len = 16; 
        break;
    }
    case KWA_AES_256:
    {
        if((len/2) != 32)
        {
            TRACE_EXCEPTION_PRINT("key len fail");
            break;
        }
        for ( i = 0; i < (len/2); i++)
        {
            char temp[3] = {0};
            // 提取两个字符作为临时字符串
            strncpy(temp, result + i * 2, 2);
            // 转换为十六进制数值（strtol支持大小写字母）
            self->update_key_aes[i] = (unsigned char)strtol(temp, NULL, 16);
        }
        self->update_key_len = 32;  
        break;
    }
    default:
        TRACE_EXCEPTION_PRINT("unknow algo");
        break;
    }
    // print_hex("updateKey", self->update_key_aes, self->update_key_len);
    // 关闭文件
    fclose(file);
    return 0;
}

int SecurityEX_getLastSndAasu(void *self, OBJ_ASDU_60870 *asdu)
{
    if((self == NULL) || (asdu == NULL))
        return -1;

    // security_t *self = (security_t *)self; 
    // if ((SecurityEX_is_key_asdu(self, asdu->type) == 1) && (asdu->type == self->rx_key_asdu.type))
    // {
    //     self->tx_key_asdu = *asdu;
    // }
    return 0;
}   

int SecurityEx_responseAsduSimple(void *self, Uint8 cot, Uint16 ca, OBJ_ASDU_60870 *asdu)
{
    // security_t *self = (security_t *)self;
    // struct asdu_ex exASDU;
    // asdu->val[0] = cot;

    // TRACE_DEBUG("send asdu cot[%d] ca[%d]", cot, ca);
    // makeASDU83_security_ex(self, 1, ASDU_COT_60870_AUTH, ca, &exASDU, asdu);
    // SecurityEX_send_asdu(self, &exASDU);
    return 0;
}

int SecurityEx_getARModeStatus(void *self)
{
    // security_t *self = (security_t *)self;
    // return self->AR_mode_activete;
}

void SecurityEX_connEvent(void *self)
{
    if(self == NULL) 
        return;

    // security_t *self = (security_t *)self;     
    // TRACE_EXCEPTION_PRINT("reset session status");

    // if((self->key_status == KS_KST_OK) && (self->flag_init == 0xAA)) 
    // {
    //     SecurityEX_set_session_Key_invalid(self, SESSION_KEY_INVALID_STATION_DISCONN);
    // }
    // else
    // {
    //     SecurityEX_set_session_Key_invalid(self, SESSION_KEY_INVALID_STATION_REINIT);
    // }
    // self->session_key_valid = 0;
}

void SecurityEX_incTotalSendAsdu(void *self)
{
    if(self == NULL)
        return;

    // security_t * = (security_t *)self;
    // self->totalMsgSendCnt++;
}

void SecurityEX_incTotalRecvedAsdu(void *self)
{
    if(self == NULL)
        return;

    // security_t *self = (security_t *)self;
    // self->totalMsgRecvCnt++;
}

static int SecurityEX_is_critical_asdu(security_v2_t *self, Uint8 typeID)
{
    Uint8 num = self->criticalAsduNum;

    if(num == 0) return 0;
    int i;
    for ( i = 0; i < num; i++)
    {
        /* code */
        if (self->criticalASDU[i] == typeID)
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

static void SecurityEX_send_asdu(security_v2_t *self, struct asdu_ex *asdu)
{
    Uint16 pos = 0;
    Uint16 offset = 0;
    OBJ_ASDU_60870   newasdu;
    QUEUE_ASDU_60870 *asduQueue = &self->app->queue_asdu;
    Uint8 one_frame = 1;
    Uint32 val = 0;
    Uint8 asc = 0;          //ASDU分段控制字段
    Uint8 segment_cnt = 0;  //分片发送数量
    int i;

    TRACE_EXCEPTION_PRINT("asdu->payload_len [%d]", asdu->payload_len);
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

        self->asn++;
        asc = ((self->asn & 0x3f) % 64);
        TRACE_EXCEPTION_PRINT("asc[%d]", asc);

        if ((asdu->payload_len - offset) > self->app->p_data->segment_len)        //需要分段传输
        {
            TRACE_EXCEPTION_PRINT("ASDU is sent in segments.");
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
                TRACE_EXCEPTION_PRINT("asc[0x%x]", asc);
                pushUINT32ToUINT8Buff(asc, &newasdu.val[pos-2], ASDU_EX_DEF_ATTR.ASC_sizeof);
                pos += ASDU_EX_DEF_ATTR.ASC_sizeof;
            }
            for ( i = 0; i < self->app->p_data->segment_len; i++)
            {
                newasdu.val[pos-2] = asdu->payload[i + offset];
                pos ++;
            }
            offset += self->app->p_data->segment_len;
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
                TRACE_EXCEPTION_PRINT("asc[0x%x]", asc);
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
        TRACE_EXCEPTION_PRINT("newasdu.len [%d] segment_cnt [%d]", newasdu.len, segment_cnt);
        // print_hex("asdu format >>", &newasdu.type, newasdu.len);
        switch (newasdu.type)
        {
        case S_CH_NA_1:
        {
            if(segment_cnt <= 1)    //第一帧
            {
                self->tx_challenge_msg_len = 0;
                memcpy(self->tx_challenge_msg, &newasdu.type, newasdu.len);      
                self->tx_challenge_msg_len = newasdu.len;
            }
            else
            {
                Uint8 pt = ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof + ASDU_EX_DEF_ATTR.ASC_sizeof;
                memcpy(&self->tx_challenge_msg[self->tx_challenge_msg_len], &newasdu.val[pt], newasdu.len - pt - 2);
                self->tx_challenge_msg_len += (newasdu.len - pt - 2);
            }
            break;
        }
        default:
            break;
        }
        newasdu.priority = APDU_PRIORITY_SA_PROC;
        
        TRACE_DEBUG("[ +++ TX ] typeID: %d  vsq: %d", newasdu.type, newasdu.vsq);
        print_hex("", &newasdu.val[0], newasdu.len - 2);
        pushAsduToSendQueue_60870(&newasdu, asduQueue);
    }
}

/**
 * 生成消息的 HMAC 值
 * key: 密钥
 * data: 原始数据
 * result: 存储结果的缓冲区（二进制格式）
 * result_len: 返回结果长度
 * 返回值：成功返回1，失败返回0
 */
static int generate_hmac(const unsigned char *key, int key_len,const unsigned char *data, int data_len,unsigned char *result, unsigned *result_len, Uint8  algorithm) 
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

// 对消息进行DSA签名
static unsigned char* dsa_sign(DSA *dsa, const unsigned char *msg, int msg_len, unsigned int *sig_len) 
{

    unsigned char *sig;

    if(dsa == NULL)
    {
        TRACE_EXCEPTION_PRINT("dsa is null");
        return NULL;
    }

    if(msg == NULL)
    {
        TRACE_EXCEPTION_PRINT("msg is null");
        return NULL;
    }

    // 分配签名缓冲区
    TRACE_EXCEPTION_PRINT("DSA MALLOC");
    if ((sig = (unsigned char*)malloc(DSA_size(dsa))) == NULL)
        // handleErrors();

    // 签名 - 使用FIPS-186-2指定的SHA-1哈希算法
    print_hex("msg", msg, msg_len);
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(msg, msg_len, hash);

    TRACE_EXCEPTION_PRINT("begin DSA sign");
    if (DSA_sign(0, hash, SHA_DIGEST_LENGTH, sig, sig_len, dsa) != 1) {
        TRACE_EXCEPTION_PRINT("DSA sign fail");
        free(sig);
        // handleErrors();
    }
    TRACE_EXCEPTION_PRINT("DSA sign succ");
    return sig;
}

static int SecurityEX_DUI_match(security_v2_t *self, OBJ_ASDU_60870 *asdu)
{
    Uint8 match = 0;
    Uint16 first_segment_cot,cot;
    
    Uint8 pt_cot = self->app->str_asdu.pt_cot;
    Uint8 len_cot = self->app->str_asdu.len_cot;
    first_segment_cot = getUINT32FromUINT8Buff(&self->asduBuff.asdu[0].val[pt_cot], len_cot);
    cot = getUINT32FromUINT8Buff(&asdu->val[pt_cot], len_cot);

    Uint8 pt_caa = self->app->str_asdu.pt_com_addr;
    Uint8 len_caa = self->app->str_asdu.len_com_addr;
    Uint32 first_segment_caa = getUINT32FromUINT8Buff(&self->asduBuff.asdu[0].val[pt_caa], len_caa);
    Uint32 cot_caa = getUINT32FromUINT8Buff(&asdu->val[pt_caa], len_caa);

    if ((self->asduBuff.asdu[0].type == asdu->type) && 
        (self->asduBuff.asdu[0].vsq == asdu->vsq) && 
        (first_segment_cot == cot) &&
        (first_segment_caa == cot_caa))
    {
        match = 1;
    }
    return match;
}

static int SecurityEX_asdu_same(OBJ_ASDU_60870 *asdu1, OBJ_ASDU_60870 *asdu2)
{
    int i;

    char *p1 = (char *)asdu1;
    char *p2 = (char *)asdu2;
    char asdu1Sum = getCheckSum(p1, asdu1->len);
    char asdu2Sum = getCheckSum(p2, asdu2->len);
    TRACE_DEBUG("asdu1Sum[0x%02x], asdu2Sum[0x%02x]", asdu1Sum, asdu2Sum);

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

static void SecurityEX_assembly_asdu(security_v2_t *self, struct asdu_ex *asdu)
{   
    struct asdu_ex *newAsdu = asdu;
    int i;
    Uint16 pos = 0;
    newAsdu->payload_len = 0;

    newAsdu->ti = self->asduBuff.asdu[0].type;
    TRACE_EXCEPTION_PRINT("ti[0x%02x]", newAsdu->ti);

    newAsdu->vsq = self->asduBuff.asdu[0].vsq;
    pos += ASDU_EX_DEF_ATTR.TI_sizeof;
    pos += ASDU_EX_DEF_ATTR.VSQ_sizeof;
    TRACE_EXCEPTION_PRINT("vsq[0x%02x]", newAsdu->vsq);

    newAsdu->cot = getUINT32FromUINT8Buff(&self->asduBuff.asdu[0].val[pos-2], ASDU_EX_DEF_ATTR.COT_sizeof);  //传送原因
    TRACE_EXCEPTION_PRINT("cot[0x%02x]", newAsdu->cot);

    pos += ASDU_EX_DEF_ATTR.COT_sizeof;
    newAsdu->ca = getUINT32FromUINT8Buff(&self->asduBuff.asdu[0].val[pos-2], ASDU_EX_DEF_ATTR.CA_sizeof);    //公共地址
    pos += ASDU_EX_DEF_ATTR.CA_sizeof;
    TRACE_EXCEPTION_PRINT("ca[0x%02x]", newAsdu->ca);

    newAsdu->segment = getUINT32FromUINT8Buff(&self->asduBuff.asdu[0].val[pos-2], ASDU_EX_DEF_ATTR.ASC_sizeof);    //分段控制
    pos += ASDU_EX_DEF_ATTR.ASC_sizeof;
    TRACE_EXCEPTION_PRINT("segment[0x%02x]", newAsdu->segment);

    Uint16 len;
    TRACE_EXCEPTION_PRINT("asduBuff.num[%d]", self->asduBuff.num);
    char prefix[32];
    for ( i = 0; i < self->asduBuff.num; i++)
    {
        len = self->asduBuff.asdu[i].len-7;   //减去7个字节的消息头
        sprintf(prefix, "segment%02d:", i);
        print_hex(prefix,&self->asduBuff.asdu[i].val[pos-2], len);
        memcpy(&newAsdu->payload[newAsdu->payload_len], &self->asduBuff.asdu[i].val[pos-2], len); //从分段控制字段后一个字节开始
        newAsdu->payload_len += len;
        newAsdu->payload_len %= MAX_LEN_PAYLOAD_DATA;
    }
}

static int SecurityEX_recv_asdu(security_v2_t *self, OBJ_ASDU_60870 *asdu, Uint8 status)
{
    Uint8 pos = 0;
    Uint8 asc = 0;        //分段控制字段
    Uint8 recv_fini = SEG_RECV_STATUS_WAIT;  
    Uint8 last_seq, cur_seq, seq_is_order;

    pos = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof + ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof;
    asc = asdu->val[pos - 2];
    TRACE_EXCEPTION_PRINT("asc[%d] \n", asc);

    /* code */
    TRACE_EXCEPTION_PRINT("cur_status[%d]", self->cur_status);
    switch (self->cur_status)
    {
    case IDLE:                  //空闲状态
    {
        if(CHECK_FIR(asc) == 0) //FIR错误，丢弃分段
        {
            TRACE_EXCEPTION_PRINT("FIR IS ZERO, discard segment");
            recv_fini = SEG_RECV_STATUS_INVALID;
        }
        else if ((CHECK_FIN(asc) == 0x80) && (CHECK_FIR(asc) == 0x40))    //仅一帧报文
        {
            TRACE_EXCEPTION_PRINT("Only one frame of message.");
            self->asduBuff.num = 0;   //清空asdu缓冲区
            self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区中
            recv_fini = SEG_RECV_STATUS_DONE;
        }
        else if ((CHECK_FIR(asc) == 0x40) && (CHECK_FIN(asc) == 0))    //第一帧报文
        {
            self->asduBuff.num = 0;   //清空asdu缓冲区
            self->asduBuff.asdu[self->asduBuff.num] = *asdu;  //收到的asdu存放到将缓冲区中
            self->asduBuff.num++;
            self->cur_status = ASSEMBLY;  //转换状态
            TRACE_EXCEPTION_PRINT("The first frame of message, entry ASSEMBLY STATUS");
        }
        break;
    }
    case ASSEMBLY:              //组装状态
    {
        TRACE_DEBUG("asdu_num: %d pos: %d  LAST ASC: %d", self->asduBuff.num, pos, self->asduBuff.asdu[self->asduBuff.num-1].val[pos-2]);
        last_seq = self->asduBuff.asdu[self->asduBuff.num-1].val[pos-2] & 0x3f;
        cur_seq = asc & 0x3f;
        TRACE_EXCEPTION_PRINT("last_seq[%d] cur_seq[%d] \n", last_seq, cur_seq);

        if((CHECK_FIR(asc) == 0x40) && (CHECK_FIN(asc) == 0))  /*如果在组装状态下再次收到FIR=1,则重新用这个作为第一个分片*/
        {
            self->asduBuff.num = 0;   //清空asdu缓冲区
            self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区中
            TRACE_DEBUG("Re-receive the first fragment.");
        }
        else if((CHECK_FIR(asc) == 0) && (CHECK_FIN(asc) == 0x80))      /*分片的最后一个段*/
        {   
            if(SecurityEX_DUI_match(self, asdu) != 1)
            {
                TRACE_EXCEPTION_PRINT("DUI not match, discard segment, entry IDLE STATUS \n");
                self->asduBuff.num = 0;
                self->cur_status = IDLE;
            }
            else if(SecurityEX_asdu_same(&self->asduBuff.asdu[self->asduBuff.num - 1], asdu) == 1)
            {
                TRACE_EXCEPTION_PRINT("asdu same, discard segment, continued \n");
                asdu->reserved = 0x44; //设置为无效帧
            }
            else if((SecurityEX_asdu_seq_is_order(last_seq,cur_seq) != 1) && (SecurityEX_asdu_same(&self->asduBuff.asdu[self->asduBuff.num - 1], asdu) == 0))
            {
                TRACE_EXCEPTION_PRINT("asdu seq not order and asdu not same, discard segment, entry IDLE STATUS\n");
                self->asduBuff.num = 0;
                self->cur_status = IDLE;
            }
            else
            {
                TRACE_EXCEPTION_PRINT("The last frame of message.");
                self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
                self->cur_status = IDLE;
                recv_fini = SEG_RECV_STATUS_DONE;
            }
        }
        else if ((CHECK_FIR(asc) == 0) && (CHECK_FIN(asc) == 0))   /*分片的中间段*/
        {
            TRACE_EXCEPTION_PRINT("The middle frame of message.");

            if(SecurityEX_DUI_match(self, asdu) != 1)
            {
                TRACE_EXCEPTION_PRINT("DUI not match, discard segment, entry IDLE STATUS \n");
                self->asduBuff.num = 0;
                self->cur_status = IDLE;
                recv_fini = SEG_RECV_STATUS_INVALID;
            }
            else if(SecurityEX_asdu_same(&self->asduBuff.asdu[self->asduBuff.num - 1], asdu) == 1)
            {
                TRACE_EXCEPTION_PRINT("asdu same, discard segment, continued \n");
                asdu->reserved = 0x44; //设置为无效帧
            }
            else if((SecurityEX_asdu_seq_is_order(last_seq,cur_seq) != 1) && (SecurityEX_asdu_same(&self->asduBuff.asdu[self->asduBuff.num - 1], asdu) == 0))
            {
                TRACE_EXCEPTION_PRINT("asdu seq not order and asdu not same, discard segment, entry IDLE STATUS\n");
                self->asduBuff.num = 0;
                self->cur_status = IDLE;
                recv_fini = SEG_RECV_STATUS_INVALID;
            }
            else
            {
                TRACE_DEBUG("append segment");
                if(self->asduBuff.num < 64)
                    self->asduBuff.asdu[self->asduBuff.num ++] = *asdu;
            }
        }
        else
        {
            TRACE_EXCEPTION_PRINT("asc type not support, discard segment \n");  
        }

#if 0
        if ((CHECK_FIR(asc) == 0) && (SecurityEX_DUI_match(self, asdu) != 1))
        {
            /* 如果不是多段中的第一个，并且和第一个段的DUI不匹配，则丢弃该段和之前的段，切换到空闲状态 */
            TRACE_EXCEPTION_PRINT("DUI not match, discard segment \n");
            self->asduBuff.num = 0;
            self->cur_status = IDLE;
        }
        else if ((CHECK_FIR(asc) == 0) && ((SecurityEX_asdu_same(&self->asduBuff.asdu[self->asduBuff.num - 1], asdu) == 0)))
        {
            /* FIR=0并且和上一帧报文不是完成相同，可能是来自另一个系列，丢弃该帧和之前的帧,并转换状态到空闲 */
            TRACE_EXCEPTION_PRINT("asdu not same, discard segment \n");
            self->asduBuff.num = 0;
            self->cur_status = IDLE;
        }
        else if ((CHECK_FIN(asc) == 0) && (CHECK_FIR(asc) == 0) && (SecurityEX_asdu_seq_is_order(last_seq,cur_seq) == 1))
        {
            /* FIR=0和FIN=0,并且分段序号是有序的，则放到asdu缓冲区，状态不变*/
            TRACE_EXCEPTION_PRINT("asdu seq is order, put into asduBuff \n");
            self->asduBuff.num %= 64;
            self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
        }
        else if ((CHECK_FIR(asc) == 0) && (CHECK_FIN(asc) != 0) && (SecurityEX_asdu_seq_is_order(last_seq,cur_seq) == 1))
        {
            /* FIR=0和FIN=1并且分段是有序的，这是最后一帧，切换状态到空闲 */
            TRACE_EXCEPTION_PRINT("asdu seq is order, put into asduBuff \n");
            self->asduBuff.num %= 64;
            self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
            self->cur_status = IDLE;
            recv_fini = 1;
        }
        else if ((CHECK_FIR(asc) == 0) && (SecurityEX_asdu_seq_is_order(last_seq,cur_seq) == 0))
        {
            /* ASN无序，丢弃该段和之前去全部段，切换状态到空闲 */
            TRACE_EXCEPTION_PRINT("asdu seq is not order, discard segment \n");
            self->asduBuff.num = 0;
            self->cur_status = IDLE;
        }
        else if ((CHECK_FIR(asc) == 1) && (CHECK_FIN(asc) == 0))
        {
            /* 多个片段中的第一个，清空原缓冲区，状态不变 */
            TRACE_EXCEPTION_PRINT("The first frame of message.");
            self->asduBuff.num = 0;
             self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
        }
        else if ((CHECK_FIN(asc) != 0) && (CHECK_FIR(asc) != 0))
        {
            /* 清空缓冲区，整个分段仅一个asdu,切换状态到空闲 */
            TRACE_EXCEPTION_PRINT("The last frame of message.");
            self->asduBuff.asdu[self->asduBuff.num++] = *asdu;  //收到的asdu存放到将缓冲区
            self->cur_status = IDLE;
            recv_fini = 1;
        }
        else
        {
            TRACE_EXCEPTION_PRINT("ase unknow");
        }
#endif
        break;
    }
    default:
        break;
    }

    return recv_fini;
}

static int procAsdu84_62351(security_v2_t *self, struct asdu_ex *asdu)
{   
    Uint8 rst = PROC_NOERR;
    Uint32 usr;
    Uint8 vsq;

    if(((asdu->vsq & 0x7f) != 1) || (asdu->vsq & 0x80))
    {
        return PROC_VSQ_FAIL;
    }
    TRACE_EXCEPTION_PRINT("cot[%d]", asdu->cot);
    switch (asdu->cot)
    {
    case ASDU_COT_60870_KEEP_SESSION_KEY:       //认证会话密钥
    {
        usr = getUINT32FromUINT8Buff(&asdu->payload[0], KEY_STATUS_MSG_DEF_ATTR.USR_sizeof);     //获取用户号
        TRACE_EXCEPTION_PRINT("usr[%d] self->usr[%d]", usr, self->usr); 
        if (usr != self->usr)
        {
            TRACE_EXCEPTION_PRINT("The user ID does not match."); 
            rst = PROC_USR_INVALID; 
            break;
        }
        self->usr = usr;
        self->ks_ksq ++;  
        vsq = 1;
        struct asdu_ex newASDU;
        //构造会话密钥状态
        makeASDU85_security_ex(self, vsq, ASDU_COT_60870_KEEP_SESSION_KEY, self->app->addr_device, &newASDU);      
        SecurityEX_send_asdu(self, &newASDU);  //分段发送ASDU
        break;
    }
    default:
        TRACE_EXCEPTION_PRINT("unknow COT");
        rst = PROC_COT_INVALID;
        asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT); 
        SecurityEX_send_asdu(self, asdu);
        break;
    }
    return rst;
}

static int procAsdu86_62351(security_v2_t *self, struct asdu_ex *asdu)
{
    Uint8 rst = PROC_NOERR;
    Uint16 pos, ksq, usr, kwa, kst, mal, wkl;

    TRACE_EXCEPTION_PRINT("asdu->vsq[%d]", asdu->vsq);
    if(asdu->vsq != 1)
    {
        TRACE_EXCEPTION_PRINT("vsq error");
        return -1;
    }
    self->last_kc_msg = *asdu; //保存密钥更改请求ASDU
    TRACE_EXCEPTION_PRINT("cot[%d]", asdu->cot);
    switch (asdu->cot)
    {
    case ASDU_COT_60870_KEEP_SESSION_KEY:
    {   
        ksq = getUINT32FromUINT8Buff(&asdu->payload[pos], KEY_CHANGE_MSG_DEF_ATTR.KSQ_sizeof);     //获取密钥变更序列号
        TRACE_EXCEPTION_PRINT("ksq[%d]  self->ks_ksq[%d]", ksq, self->ks_ksq);
        // if (ksq != self->ks_ksq)
        // {
        //     TRACE_EXCEPTION_PRINT("KSQ ERR");
        //     self->failSessionKeyChangesCnt++;
        //     rst = PROC_KSQ_INVALID;
        //     break;
        // }
        pos += KEY_CHANGE_MSG_DEF_ATTR.KSQ_sizeof;
        usr = getUINT32FromUINT8Buff(&asdu->payload[pos], KEY_CHANGE_MSG_DEF_ATTR.USR_sizeof);     //获取密钥变更序列号
        TRACE_EXCEPTION_PRINT("recved usr[%d] own usr[%d]", usr, self->usr);
        if (usr != self->usr)
        {
            TRACE_EXCEPTION_PRINT("USR ERR");
            self->failSessionKeyChangesCnt++;
            self->discardedMsgCnt ++;
            rst = PROC_USR_INVALID;
            break;
        }
        pos += KEY_CHANGE_MSG_DEF_ATTR.USR_sizeof;
        wkl = getUINT32FromUINT8Buff(&asdu->payload[pos], KEY_CHANGE_MSG_DEF_ATTR.WKL_sizeof);     //获取包装密钥数据长度
        TRACE_EXCEPTION_PRINT("WKL[%d]", wkl);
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
            if(key[i] != self->update_key_aes[i])
            {
                TRACE_EXCEPTION_PRINT("i=[%d] break", i);
                break;
            }
        }

        //密钥封装解密
        TRACE_DEBUG("unwrap parameter +++");
        print_hex("AES Key: ", self->update_key_aes, self->update_key_len);
        print_hex("ciphertext: ", &asdu->payload[pos], wkl);

        int rst = aes_key_unwrap_v2(self->update_key_aes, self->update_key_len * 8, &asdu->payload[pos], wkl, NULL, plaintext, &plaintext_len, NULL);     
        TRACE_EXCEPTION_PRINT("rst[%d]", rst);
        TRACE_EXCEPTION_PRINT("plaintext_len [%d] \n\t", plaintext_len);
        print_hex("plain text", plaintext, plaintext_len);

        //解析明文数据
        self->session_Key_len = getUINT32FromUINT8Buff(&plaintext[offset], 2);    //读取会话密钥长度，2字节
        TRACE_EXCEPTION_PRINT("self->session_Key_len[%d]", self->session_Key_len);
        if((self->session_Key_len > PRIVATE_KEY_LEN) || (self->session_Key_len == 0))
        {
            self->failSessionKeyChangesCnt++;
            return PROC_FRAME_ERR;
        }

        offset += 2;
        memset(self->C_session_key, 0, PRIVATE_KEY_LEN);
        memcpy(self->C_session_key, &plaintext[offset], self->session_Key_len);  //控制方向密钥
        print_hex("C_session_key", self->C_session_key, self->session_Key_len);
        offset += self->session_Key_len;

        memset(self->M_session_key, 0, PRIVATE_KEY_LEN);
        memcpy(self->M_session_key, &plaintext[offset], self->session_Key_len);  //监视方向密钥
        print_hex("M_session_key", self->M_session_key, self->session_Key_len);
        offset += self->session_Key_len;

        ksq = getUINT32FromUINT8Buff(&plaintext[offset], 4);    //获取密钥序列号
        offset+=4;
        TRACE_EXCEPTION_PRINT("ksq[%d]", ksq);

        usr = getUINT32FromUINT8Buff(&plaintext[offset], 2);    //获取用户号
        TRACE_EXCEPTION_PRINT("usr[%d]", usr);
        offset+=2;

        kwa = getUINT32FromUINT8Buff(&plaintext[offset], 1);    //获取密钥包装算法
        TRACE_EXCEPTION_PRINT("kwa[%d]", kwa);
        offset+=1;

        kst = getUINT32FromUINT8Buff(&plaintext[offset], 1);    //获取密钥状态
        TRACE_EXCEPTION_PRINT("kst[%d]", kst);
        offset+=1;

        mal = getUINT32FromUINT8Buff(&plaintext[offset], 1);    //获取MAC算法
        TRACE_EXCEPTION_PRINT("mal[%d]", mal);
        offset+=1;

        TRACE_DEBUG("self >> [usr: %d kwd_algp: %d key_status: %d HMAC_algo: %d]", self->usr, self->app->p_data->KWA_algo, self->key_status, self->app->p_data->HMAC_algo);
        if ((usr != self->usr) ||                         //(ksq != self->ks_ksq) || 
            (kwa != self->app->p_data->KWA_algo) ||
            (kst != self->key_status) ||
            (self->session_key_valid != 1)?(mal != 0):((mal != self->app->p_data->HMAC_algo)))
        {
            rst = PROC_WKD_INVALID;
            self->failSessionKeyChangesCnt++;
            self->key_status = KS_KST_AUTH_FAIL;  //认证错误
            TRACE_DEBUG("AUTU ERROR");
        }
        else
        {
            self->key_status = KS_KST_OK; //设置会话密钥状态
            self->session_key_valid = 1;  //会话密钥有效
            self->session_key_expried = 0; //会话密钥有效
            self->AR_mode_activete = 0;   //禁止主动认证模式
            self->authenFailCnt = 0;      //复位认证错误计数器
            TRACE_DEBUG("AUTH SUCCESS");
        }
        
        self->ks_ksq ++;
        struct asdu_ex newASDU;
        if(makeASDU85_security_ex(self, 1, ASDU_COT_60870_KEEP_SESSION_KEY, asdu->ca, &newASDU) == 0)
        {
            SecurityEX_send_asdu(self, &newASDU);  //分段发送ASDU
            self->sessionKeyChangesCnt++; //递增会话密钥变更
            self->session_key_update_startup = 1;  //启动会话密钥更改计时器
        }
        break;
    }
    default:
        TRACE_EXCEPTION_PRINT("unknow COT");
        // asdu->cot = ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT); 
        // SecurityEX_send_asdu(self, asdu);
        break;
    }
    return rst;
}

static int makeASDU81_security_ex(security_v2_t *self, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu)
{
    if((self == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;
    //DUI字段赋值
    pmsg->ti = S_CH_NA_1;
    pmsg->vsq = vsq;
    pmsg->cot = cot;
    pmsg->ca = ca;

    ++CSQ;
    
    Uint16 pos = 0;   //挑战消息起始位置
    //挑战序列号 
    TRACE_EXCEPTION_PRINT("CSQ[%d] peer_csq[%d]", CSQ, self->peer_csq);
    if (CSQ >= self->peer_csq)
    {
        pushUINT32ToUINT8Buff(CSQ, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof);
    }
    else
    {
        pushUINT32ToUINT8Buff(self->peer_csq + 1, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof);
        CSQ = self->peer_csq + 1;
    }
    pos += CHALLENGE_MSG_DEF_ATTR.CSQ_sizeof;

    //用户号
    if(self->flag_init == 0x55)
    {
        pushUINT32ToUINT8Buff(0, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.USR_sizeof);
    }
    else
    {
        pushUINT32ToUINT8Buff(self->usr, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.USR_sizeof);
    }
    pos += CHALLENGE_MSG_DEF_ATTR.USR_sizeof;
    
    //HMAC算法
    TRACE_EXCEPTION_PRINT("p_data->HMAC_algo[%d]", self->app->p_data->HMAC_algo);
    switch (self->app->p_data->HMAC_algo)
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
    pushUINT32ToUINT8Buff(self->rsc, &pmsg->payload[pos], CHALLENGE_MSG_DEF_ATTR.RSC_sizeof);
    pos += CHALLENGE_MSG_DEF_ATTR.RSC_sizeof;

    //伪随机挑战数据
    Uint16 sign_len = 0;  //数字签名长度

    Uint8 *sign = dsa_sign(self->dsa_priv_key, pmsg->payload, pos, &sign_len);   //对挑战消息数字签名
    TRACE_EXCEPTION_PRINT("raw sign_len[%d]", sign_len);
    if((4 <= self->app->p_data->AuthChallengeDataLength <= 64) && (self->app->p_data->AuthChallengeDataLength <= sign_len))
    {
        sign_len = self->app->p_data->AuthChallengeDataLength;
    }
    TRACE_EXCEPTION_PRINT("real sign len[%d]", sign_len);
    memcpy(&pmsg->payload[pos], &sign_len, CHALLENGE_MSG_DEF_ATTR.CLN_sizeof);   //挑战数据长度
    pos += CHALLENGE_MSG_DEF_ATTR.CLN_sizeof;
    memcpy(&pmsg->payload[pos], sign, sign_len);
    
    free(sign);
    pos += sign_len;    
    pmsg->payload_len = pos;
    TRACE_EXCEPTION_PRINT("switch_csq[%d]", switch_csq);
    TRACE_EXCEPTION_PRINT("payload_len = %d \n", pmsg->payload_len);
    return 0;
}

static int makeASDU82_security_ex(security_v2_t *self, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu, Uint8 hmacAlgo)
{
    if((self == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;
    //DUI字段赋值
    Uint8 offset = 0;
    pmsg->ti = S_RP_NA_1;
    pmsg->vsq = vsq;
    pmsg->cot = cot;
    pmsg->ca = ca;

    uint16_t pos = 0;
    
    //挑战序列号 
    pushUINT32ToUINT8Buff(self->peer_csq, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.CSQ_sizeof);
    pos += REPLY_MSG_DEF_ATTR.CSQ_sizeof;

    //用户号
    // if(self->flag_init != 0xaa)
    // {
    //     pushUINT32ToUINT8Buff(0, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
    //     pos += REPLY_MSG_DEF_ATTR.USR_sizeof;
    // }
    // else
    // {
    //     pushUINT32ToUINT8Buff(self->usr, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
    //     pos += REPLY_MSG_DEF_ATTR.USR_sizeof;
    // }
    pushUINT32ToUINT8Buff(self->usr, &pmsg->payload[pos], REPLY_MSG_DEF_ATTR.USR_sizeof);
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
    memcpy(&input_data[input_data_len], &(self->rx_challenge_msg[offset]), 6);   //挑战消息头
    input_data_len += 6;
    offset += 7;    //跳过挑战消息头和分片控制字段
    memcpy(&input_data[input_data_len], &(self->rx_challenge_msg[offset]), self->rx_challenge_msg_len - offset);   //挑战数据
    input_data_len += (self->rx_challenge_msg_len - offset);

    // pushUINT32ToUINT8Buff(ca, &input_data[input_data_len], ASDU_EX_DEF_ATTR.CA_sizeof);     //寻址信息，这里用公共地址
    // input_data_len += ASDU_EX_DEF_ATTR.CA_sizeof;

    //先前的整个受挑战的ASDU
    pushUINT32ToUINT8Buff(self->tx_key_asdu.type, &input_data[input_data_len], ASDU_EX_DEF_ATTR.TI_sizeof);  
    input_data_len += ASDU_EX_DEF_ATTR.TI_sizeof;
    
    pushUINT32ToUINT8Buff(self->tx_key_asdu.vsq, &input_data[input_data_len], ASDU_EX_DEF_ATTR.VSQ_sizeof);  
    input_data_len += ASDU_EX_DEF_ATTR.VSQ_sizeof;

    memcpy(&input_data[input_data_len], self->tx_key_asdu.val, self->tx_key_asdu.len-2);    
    input_data_len +=  self->tx_key_asdu.len-2;
    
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
        generate_hmac(self->M_session_key, self->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
        hmac_result_len = 8;
        break;
    }
    case HMAC_SHA_256_16BYTE:
    {
        generate_hmac(self->M_session_key, self->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
        hmac_result_len = 16;
        break;
    }
    case AES_GMAC:
    {
        Uint8 IV[12] = {0};
        Uint8 tag[12] = {0};
        TRACE_EXCEPTION_PRINT("switch_csq[%d]", switch_csq);
        uint8_t iv_len = aes_gmac_IV(1, self->usr, self->ks_ksq, switch_csq, IV);    //计算初始化向量
        print_hex("IV", IV, 12);
        aes_gmac(self->M_session_key, self->session_Key_len, IV, iv_len, input_data, input_data_len, tag, 12);
        print_hex("gmac tag ", tag, 12);
        memcpy(hmac_result, tag, 12);
        hmac_result_len = 12;
        break;
    }
    default:
        TRACE_EXCEPTION_PRINT("unknow hmac algo \n"); return -1;
    }
    
    //HMAC
    print_hex("hmac", hmac_result, hmac_result_len);
    memcpy(&pmsg->payload[pos], hmac_result, hmac_result_len);
    pos += hmac_result_len;

    if(self->flag_init == 0x55)
    {
        self->flag_init = 0xaa;
        self->AR_mode_activete = 1;   //激活侵略模式请求
        TRACE_DEBUG("securty init finish: AR_mode_activete = %d \n", self->AR_mode_activete);
    }

    pmsg->payload_len = pos;
    self->reply_cnt ++;
    TRACE_EXCEPTION_PRINT("payload_len = %d \n", pmsg->payload_len);
    return 0;
}

static int makeASDU85_security_ex(security_v2_t *self, Uint8 vsq, Uint8 cot, Uint16 ca, struct asdu_ex *asdu)
{
    if((self == NULL) || (asdu == NULL)) return -1;

    struct asdu_ex *pmsg = asdu;

    Uint8 offset = 0;
    Uint16 kcl; /*密钥状态挑战消息长度*/
    
    //DUI字段赋值
    pmsg->ti = S_KS_NA_1;
    pmsg->vsq = vsq;
    pmsg->cot = cot;
    pmsg->ca = ca;

    // Uint8 *pos = &pmsg->payload[offset];  
    uint16_t pos = 0;
    //密钥变更序列号
    pushUINT32ToUINT8Buff(self->ks_ksq, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.KSQ_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.KSQ_sizeof;
    //用户号
    pushUINT32ToUINT8Buff(self->usr, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.USR_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.USR_sizeof;
    //密钥封装算法
    pushUINT32ToUINT8Buff(self->app->p_data->KWA_algo, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.KWA_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.KWA_sizeof;
    //密钥状态
    pushUINT32ToUINT8Buff(self->key_status, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.KST_sizeof);
    pos += KEY_STATUS_MSG_DEF_ATTR.KST_sizeof;
    //HMAC算法
    TRACE_EXCEPTION_PRINT("session_key_valid[%d]", self->session_key_valid);
    if (self->session_key_valid == 1)
    {
        /* 会话密钥有效 */
        pushUINT32ToUINT8Buff(self->app->p_data->HMAC_algo, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.MAL_sizeof);
    }
    else
    {
        Uint8 hmac_algo = 0;  //会话密钥无效
        pushUINT32ToUINT8Buff(hmac_algo, &pmsg->payload[pos], KEY_STATUS_MSG_DEF_ATTR.MAL_sizeof);
    }
    pos += KEY_STATUS_MSG_DEF_ATTR.MAL_sizeof;

    TRACE_DEBUG("key_status: %d", self->key_status);
    if(self->key_status == KS_KST_OK) /*如果密钥状态=1，则包含伪随机挑战数据*/
    {
        //伪随机挑战数据
        Uint16 sign_len = 0;  //数字签名长度
        Uint8 *sign = dsa_sign(self->dsa_priv_key, pmsg->payload, pos, &sign_len);   //对挑战消息数字签名
        TRACE_EXCEPTION_PRINT("sign_len[%d]", sign_len);
        print_hex("sign", sign, sign_len);
        
        if((4 <= self->app->p_data->AuthChallengeDataLength <= 64) && (self->app->p_data->AuthChallengeDataLength <= sign_len))
        {
            sign_len = self->app->p_data->AuthChallengeDataLength;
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

    if (self->session_key_valid)
    {
        //计算HMAC
        Uint8 input_data[2048] = {0};
        Uint8 *input_pos = input_data;
        //填充上一次收到的密钥变更消息整个ASDU
        pushUINT32ToUINT8Buff(self->last_kc_msg.ti, input_pos, ASDU_EX_DEF_ATTR.TI_sizeof);   //类型标识符
        input_pos += ASDU_EX_DEF_ATTR.TI_sizeof;
        pushUINT32ToUINT8Buff(self->last_kc_msg.vsq, input_pos, ASDU_EX_DEF_ATTR.VSQ_sizeof);   //可变结构限定词
        input_pos += ASDU_EX_DEF_ATTR.VSQ_sizeof;
        pushUINT32ToUINT8Buff(self->last_kc_msg.cot, input_pos, ASDU_EX_DEF_ATTR.COT_sizeof);   //传送原因
        input_pos += ASDU_EX_DEF_ATTR.COT_sizeof;
        pushUINT32ToUINT8Buff(self->last_kc_msg.ca, input_pos, ASDU_EX_DEF_ATTR.CA_sizeof);   //公共地址
        input_pos += ASDU_EX_DEF_ATTR.CA_sizeof;
        // pushUINT32ToUINT8Buff(self->last_kc_msg.segment, input_pos, ASDU_EX_DEF_ATTR.ASC_sizeof);   //分段控制
        // input_pos += ASDU_EX_DEF_ATTR.ASC_sizeof;

        //负载数据
        memcpy(input_pos, self->last_kc_msg.payload, self->last_kc_msg.payload_len);    
        input_pos += self->last_kc_msg.payload_len;

        Uint16 input_data_len = input_pos - input_data;     //输入数据长度
        TRACE_EXCEPTION_PRINT("input_data_len [%d] \n\t", input_data_len);
        print_hex("input_data", input_data, input_data_len);

        Uint8 hmac_result[32] = {0};
        Uint8 hmac_result_len = 0;

        TRACE_EXCEPTION_PRINT("p_data->HMAC_algo[%d]", self->app->p_data->HMAC_algo);
        switch (self->app->p_data->HMAC_algo)
        {
        case HMAC_SHA_256_8BYTE:
        {
            generate_hmac(self->M_session_key, self->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
            print_hex("hmac_result", hmac_result, hmac_result_len);
            memcpy(&pmsg->payload[pos], hmac_result, 8);   
            pos += 8;
            break;
        }
        case HMAC_SHA_256_16BYTE:
        {
            generate_hmac(self->M_session_key, self->session_Key_len, input_data, input_data_len, hmac_result, &hmac_result_len, HMAC_SHA256);
            print_hex("hmac_result", hmac_result, hmac_result_len);
            memcpy(&pmsg->payload[pos], hmac_result, 16);   
            pos += 16;
            break;
        }
        case AES_GMAC:
        {
            // Uint8 IV[12] = {0};
            // Uint8 tag[12] = {0};
            // TRACE_EXCEPTION_PRINT("CSQ[%d] PEER_CSQ[%d] switch_csq[%d]  ar_csq[%d]", CSQ, self->peer_csq, switch_csq, self->ar_csq);
            // uint8_t iv_len = aes_gmac_IV(self->app->addr_device, self->usr, self->ks_ksq, switch_csq, IV);
            // print_hex("IV", IV, 12);
            // aes_gmac(self->M_session_key, self->session_Key_len, IV, iv_len, input_data, input_data_len, tag, sizeof(tag));
            // print_hex("gmac tag", tag, 12);
            // memcpy(&pmsg->payload[pos], tag, 12);
            // pos += 12;
            break;
        }
        default:
            TRACE_EXCEPTION_PRINT("unknow HMAC algo \n"); return -1;
        }
    }

    pmsg->payload_len = pos;
    
    TRACE_EXCEPTION_PRINT("payload_len = %d \n", pmsg->payload_len);
    return 0;
}


/*********************************  状态机定义 *********************************/

enum security_event     /**< 安全模块事件 */
{
    EV_SECURITY_INIT_FINISH = 0,                        /**< 安全模块初始化完成 */
    EV_SESSION_KEY_STATE_REQ = 1,                       /**< 会话密钥状态请求 */
    EV_SESSION_KEY_CHANGE = 2,                          /**< 会话密钥变更 */           
    EV_RECV_CRITICAL_ASDU = 3,                          /**< 收到关键ASDU */ 
    EV_CH_RP_MSG = 4,                                   /**< 挑战应答消息 */
    EV_CH_REQ_MSG = 6,                                  /**< 挑战请求消息 */
    EV_AR_REQ_MSG = 7                                   /**< 激进模式请求消息 */
};

static struct state State_securityReady;            /* 安全模块就绪状态 */
static struct state State_sessionKeyReady;          /* 会话密钥就绪状态 */
static struct state State_sessionKeyChanger;        /* 会话密钥变更状态 */
static struct state State_challengeMode;            /* 挑战模式状态 */
// static struct state State_challengeRequest;     /* 挑战请求状态 */
// static struct state State_challengeAckWait;     /* 挑战应答等待状态 */
// static struct state State_challengeInd;         /* 挑战指示状态 */
// static struct state State_challengeReply;       /* 挑战应答状态 */  
static struct state State_error;                /* 错误状态*/


/******************** 安全模块就绪状态 ********************/

void State_securityReadyEntryAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_securityReadyEntryAction");
}

void State_securityReadyExitAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_securityReadyExitAction");
}

static struct state State_securityReady = {
    .name = "State_securityReady",
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition []) 
    {
        //状态转换
        {
            .eventType = EV_SECURITY_INIT_FINISH,
            .condition = NULL,
            .guard = NULL,
            .action = NULL,
            .nextState = &State_sessionKeyReady
        }
    },
    .numTransitions = 1,
    .data = NULL,
    .entryAction = State_securityReadyEntryAction,
    .exitAction = State_securityReadyExitAction,
};



/******************** 会话密钥就绪状态 ********************/

void State_sessionKeyReadyEntryAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_sessionKeyReadyEntryAction");
}

void State_sessionKeyReadyExitAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_sessionKeyReadyExitAction");
}


bool State_sessionKeyReadyGuard_EV_SESSION_KEY_STATE_REQ( void *condition, struct event *event )
{
    struct asdu_ex asduEX;      //扩展ASDU
    int i;
    int rst = 0;
    
    security_v2_t *self = (security_v2_t *)event->data;
    OBJ_ASDU_60870 *recvAsdu = (OBJ_ASDU_60870 *)&self->recvOneASDU;

    asduEX.ti = recvAsdu->type;
    asduEX.vsq = recvAsdu->vsq;
    Uint16 pos = ASDU_EX_DEF_ATTR.TI_sizeof + ASDU_EX_DEF_ATTR.VSQ_sizeof;
    Uint32 cot = getUINT32FromUINT8Buff(&recvAsdu->val[pos-2], ASDU_EX_DEF_ATTR.COT_sizeof);        //获取传送原因
    pos += ASDU_EX_DEF_ATTR.COT_sizeof;
    Uint32 addr = getUINT32FromUINT8Buff(&recvAsdu->val[pos-2], ASDU_EX_DEF_ATTR.CA_sizeof);        //获取公共地址
    asduEX.cot = cot & 0xff;      
    asduEX.ca = addr;
    Uint16 payload_len = recvAsdu->len - (2 + ASDU_EX_DEF_ATTR.COT_sizeof + ASDU_EX_DEF_ATTR.CA_sizeof);
    for ( i = 0; i < payload_len; i++)
    {
        asduEX.payload[i] = recvAsdu->val[pos+i];
    }
    asduEX.payload_len = payload_len;
    rst = procAsdu84_62351(self, &asduEX);   //处理会话密钥请求
    TRACE_EXCEPTION_PRINT("rst[%d]", rst);
    return (rst == PROC_NOERR);
}

void State_sessionKeyReadyAction_EV_SESSION_KEY_STATE_REQ( void *currentStateData, struct event *event, void *newStateData )
{
}

static struct state State_sessionKeyReady = {
    .name = "State_sessionKeyReady",
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition []) 
    {
        //状态转换
        {
            .eventType = EV_SESSION_KEY_STATE_REQ,
            .condition = NULL,
            .guard = State_sessionKeyReadyGuard_EV_SESSION_KEY_STATE_REQ,
            .action = State_sessionKeyReadyAction_EV_SESSION_KEY_STATE_REQ,
            .nextState = &State_sessionKeyChanger
        }
    },
    .numTransitions = 1,
    .data = NULL,
    .entryAction = NULL,
    .exitAction = NULL,
};

/******************** 会话密钥变更状态 ********************/

void State_sessionKeyChangerEntryAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_sessionKeyChangerEntryAction");
}   

void State_sessionKeyChangerExitAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_sessionKeyChangerExitAction");
}

bool State_sessionKeyChangerGuard_EV_SESSION_KEY_CHANGE( void *condition, struct event *event )
{
    struct asdu_ex asduEX;      //扩展ASDU
    int i;
    int rst;

    security_v2_t *self = (security_v2_t *)event->data;
    OBJ_ASDU_60870 *recvAsdu = (OBJ_ASDU_60870 *)&self->recvOneASDU;

    memset(&asduEX, 0, sizeof(asduEX));

    /* 会话密钥更新 */
    self->session_updated_timestamp = local_sys_sec;      //设置会话密钥发生变更的时间戳
    self->session_updated_timestamp = local_sys_sec;
    self->session_updateing = 1;      //设置会话密钥更新中标志    
    if(SecurityEX_recv_asdu(self, recvAsdu, self->cur_status) != 1)     //分段接收
    {
        TRACE_EXCEPTION_PRINT("The data has not been fully received.");
        return false;
    }
    SecurityEX_assembly_asdu(self, &asduEX);  //组装
    TRACE_EXCEPTION_PRINT("Assemble the message");
    rst = procAsdu86_62351(self, &asduEX);
    TRACE_EXCEPTION_PRINT("rst[%d]", rst);
    return (rst == PROC_NOERR);
}   

void State_sessionKeyChangerAction_EV_SESSION_KEY_CHANGE( void *currentStateData, struct event *event, void *newStateData )
{

}


static struct state State_sessionKeyChanger = {
    .name = "State_sessionKeyChanger",
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition []) 
    {
        //状态转换
        {
            .eventType = EV_SESSION_KEY_CHANGE,
            .condition = NULL,
            .guard = State_sessionKeyChangerGuard_EV_SESSION_KEY_CHANGE,
            .action = State_sessionKeyChangerAction_EV_SESSION_KEY_CHANGE,
            .nextState = &State_challengeRequest
        }
    },
    .numTransitions = 1,
    .data = NULL,
    .entryAction = State_sessionKeyChangerEntryAction,
    .exitAction = State_sessionKeyChangerExitAction, 
};




#if 0
void State_challengeRequestEntryAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_challengeRequestEntryAction");
}

void State_challengeRequestExitAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_challengeRequestExitAction");
}

bool State_challengeRequestGuard_EV_CHALLENGE_REQUEST( void *condition, struct event *event )
{
    struct asdu_ex asduEX;      //扩展ASDU
    security_v2_t *self = (security_v2_t *)event->data;

    memset(&asduEX, 0, sizeof(asduEX));
    Uint8 offset = ASDU_EX_DEF_ATTR.COT_sizeof;
    Uint32 devaddr = getUINT32FromUINT8Buff(&self->recvOneASDU.val[offset], ASDU_EX_DEF_ATTR.CA_sizeof);
    
    self->rx_key_asdu = self->recvOneASDU;  //保存待认证ASDU
    self->key_asdu_valid = 1; 
    self->rsc = RSC_CRITIAL;  //设置挑战原因
    makeASDU81_security_ex(self, 1, ASDU_COT_60870_AUTH, devaddr, &asduEX);   /*发起挑战*/
    SecurityEX_send_asdu(self, &asduEX);
    self->reply_timer_interval = (self->app->p_data->auth_reply_timeout)/TIMER_TICK;    //重置回复超时间隔
    self->reply_timer_startup = 1;    //启动回复定时器
    TRACE_EXCEPTION_PRINT("reply timer startup");
    return true;
}

void State_challengeRequestAction_EV_CHALLENGE_REQUEST( void *currentStateData, struct event *event, void *newStateData )
{

}   

static struct state State_challengeRequest = {
    .name = "State_challengeRequest",
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition []) 
    {
        //状态转换
        {
            .eventType = EV_RECV_CRITICAL_ASDU,
            .condition = NULL,
            .guard = State_challengeRequestGuard_EV_CHALLENGE_REQUEST,
            .action = State_challengeRequestAction_EV_CHALLENGE_REQUEST,
            .nextState = &State_challengeAckWait
        }
    },
    .numTransitions = 1,
    .data = NULL,
    .entryAction = State_challengeRequestEntryAction,
    .exitAction = State_challengeRequestExitAction,
};

/******************** 挑战应答等待状态 ********************/

void State_challengeAckWaitEntryAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_challengeAckWaitEntryAction");
}   

void State_challengeAckWaitExitAction( void *stateData, struct event *event )
{
    TRACE_DEBUG("State_challengeAckWaitExitAction");
}   

bool State_challengeAckWaitGuard_EV_CHALLENGE_ACK( void *condition, struct event *event )
{
    struct asdu_ex asduEX;      //扩展ASDU
    Uint8 rst;
    security_v2_t *self = (security_v2_t *)event->data;

    memset(&asduEX, 0, sizeof(asduEX));

    /*处理应答事件*/
    if(SecurityEX_recv_asdu(self, &self->recvOneASDU, self->cur_status) != 1)     //分段接收
        break;
    SecurityEX_assembly_asdu(self, &asduEX);  //组装
    rst = procAsdu82_62351(self, &asduEX);    /*处理应答消息*/
    return (rst == PROC_NOERR);
}   

void State_challengeAckWaitAction_EV_CHALLENGE_ACK( void *currentStateData, struct event *event, void *newStateData )
{

}   


static struct state State_challengeAckWait = {
    .name = "State_challengeAckWait",
    .parentState = NULL,
    .entryState = NULL,
    .transitions = (struct transition []) 
    {
        //状态转换
        {
            .eventType = EV_CH_RP_MSG,
            .condition = NULL,
            .guard = State_challengeAckWaitGuard_EV_CHALLENGE_ACK,
            .action = State_challengeAckWaitAction_EV_CHALLENGE_ACK,
            .nextState = &State_challengeInd
        }
    },
    .numTransitions = 1,
    .data = NULL,
    .entryAction = State_challengeAckWaitEntryAction,
    .exitAction = State_challengeAckWaitExitAction, 
};

/******************** 挑战指示状态 ********************/
static struct state State_challengeInd = {
    .name = "State_challengeInd",
};

/******************** 挑战应答状态 ********************/
static struct state State_challengeReply = {
    .name = "State_challengeReply",
};

#endif


/******************** 错误状态 ********************/
static struct state State_error = {
    .name = "State_error",
};



static void securityV2_Task(void *args)
{
    security_v2_t *self = (security_v2_t *)args;
    struct event ev;

    while(self->is_active)
    {
        if(event_ringbuf_is_empty(&self->eventRingbuf) != 1)
        {
            event_ringbuf_dequeue(&self->eventRingbuf, &ev);
            if(stateM_handleEvent(&self->stateMachine, &ev) == stateM_stateChanged)
            {
                TRACE_DEBUG("state changed %s -> %s ", self->stateMachine.previousState->name, self->stateMachine.currentState->name);
            }
        }
        usleep(100000);    //100ms    
    }
}

security_v2_t* security_v2_new(APP_60870* app)
{
    int i;
    security_v2_t *self = (security_v2_t *)calloc(1, sizeof(struct security_v2));
    if(!self)
    {
        TRACE_DEBUG("security_v2_new fail");
        return NULL;
    }
    
    self->is_active = 1;
    self->usr = app->p_data->userID;                                        /**< 用户号 */
    security_reset(self);
    memcpy(self->priv_key_name, "TMWTestAuthorityDsa2048PrvKey.pem", sizeof("TMWTestAuthorityDsa2048PrvKey.pem"));
    memcpy(self->pub_key_name, "TMWTestAuthorityDsa2048PubKey.pem", sizeof("TMWTestAuthorityDsa2048PubKey.pem"));

    self->dsa_priv_key = load_dsa_private_key("TMWTestAuthorityDsa2048PrvKey.pem");
    self->dsa_pub_key = load_dsa_public_key("TMWTestAuthorityDsa2048PubKey.pem");
    if (self->dsa_priv_key && self->dsa_pub_key ) {
        printf("成功加载DSA1024密钥对\n");
    }
    else
    {
        TRACE_EXCEPTION_PRINT("load DSA1024 fail");
    }
    self->app = app;    //应用层对象句柄
    self->session_key_update_interval = (self->app->p_data->session_key_validity_period * 1000) / TIMER_TICK;
    self->criticalAsduNum = SecurityEX_parseCriticalASDU(self->app->p_data->Critical_ASDU, self->criticalASDU);   //解析关键asdu配置
    for ( i = 0; i < self->criticalAsduNum; i++)
    {
        printf("%02d ", self->criticalASDU[i]);
    }
    printf("\t\n");

    stateM_init(&self->stateMachine, &State_securityReady, &State_error);
    event_ringbuf_init(&self->eventRingbuf);

    /*发送安全模块初始化完成事件*/
    struct event ev = {
        .type = EV_SECURITY_INIT_FINISH,
        .data = &self
    };
    event_ringbuf_enqueue(&self->eventRingbuf, &ev);
    newThread(0,99,securityV2_Task, self);
    return self;  
}

int security_v2_handler(security_v2_t *self, OBJ_ASDU_60870 *recvedAsdu)
{   
    struct event ev;
    self->recvOneASDU = *recvedAsdu;

    if(SecurityEX_is_critical_asdu(self,recvedAsdu->type))
    {
        /*关键ASDU*/
        ev.type = EV_RECV_CRITICAL_ASDU;
        ev.data = &self;
        event_ringbuf_enqueue(&self->eventRingbuf, &ev);
    }
    else if(SecurityEX_is_ex_asdu(recvedAsdu->type))
    {
        /*扩展ASDU*/
        switch (recvedAsdu->type)
        {
        case S_CH_NA_1:
        {
            ev.type = EV_CH_REQ_MSG;
            ev.data = &self;
            break;
        }
        case S_RP_NA_1:
        {
            ev.type = EV_CH_RP_MSG;
            ev.data = &self;
            break;
        }
        case S_AR_NA_1:
        {
            ev.type = EV_AR_REQ_MSG;
            ev.data = &self;
            break;
        }
        case S_KR_NA_1:
        {
            ev.type = EV_SESSION_KEY_STATE_REQ;
            ev.data = &self;
            break;
        }
        case S_KC_NA_1:
        {
            ev.type = EV_SESSION_KEY_CHANGE;
            ev.data = &self;
            break;
        }
        default:
            break;
        }
        event_ringbuf_enqueue(&self->eventRingbuf, &ev);
    }
    else
    {
        /*非关键ASDU*/

    }
}














