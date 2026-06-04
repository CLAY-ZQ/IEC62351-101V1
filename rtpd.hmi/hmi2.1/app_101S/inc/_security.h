#ifndef _SECURITY_H_
#define _SECURITY_H_

#include <stdint.h>
#include <unistd.h>

#include <openssl/ssl.h>
// #include <openssl/fips.h>

/*HMAC算法类型*/
#define         HMAC_UNUSED                 0                        /**< 未使用 */
#define         HMAC_SHA_256_8BYTE          3                        /**< SHA-256,截断为8个八位位组 */
#define         HMAC_SHA_256_16BYTE         4                        /**< SHA-256,截断为16个八位位组 */
#define         AES_GMAC                    6                        

/*HMAC生成算法*/
#define         HMAC_SHA1                   0                         
#define         HMAC_SHA256                 1
#define         HMAC_SHA512                 2

/*请求原因码*/
#define         RSC_UNUSED                   0                        /**< 未使用 */
#define         RSC_CRITIAL                  1                        /**< 对关键功能码进行请求 */


/*ASDU分段控制状态机工作状态*/
#define         SECURITY_IDLE                   0                       /**< 空闲状态 */
#define         SECURITY_WAIT_FOR_REPLY         1                       /**< 等待应答状态 */

/*挑战者状态机工作状态*/
#define         CHALLENGE_SM_IDLE               0                       /**< 空闲 */
#define         CHALLENGE_SM_WAIT               1                       /**< 等待回复 */     

/* 类型标识符 */
#define         S_IT_TC_1                       41                      /**< 安全统计 */
#define         S_CH_NA_1                       81                      /**< 认证挑战 */
#define         S_RP_NA_1                       82                      /**< 认证应答 */
#define         S_AR_NA_1                       83                      /**< 攻击模式认证请求 */
#define         S_KR_NA_1                       84                      /**< 会话密钥状态请求 */
#define         S_KS_NA_1                       85                      /**< 会话密钥状态 */
#define         S_KC_NA_1                       86                      /**< 会话密钥变更 */
#define         S_ER_NA_1                       87                      /**< 认证错误 */
#define         S_US_NA_1                       90                      /**< 用户状态变更 */
#define         S_UQ_NA_1                       91                      /**< 更新密钥变更请求 */
#define         S_UR_NA_1                       92                      /**< 更新密钥变更应答 */
#define         S_UK_NA_1                       93                      /**< 更新密钥变更对称 */
#define         S_UA_NA_1                       94                      /**< 更新密钥变化非对称 */
#define         S_UC_NA_1                       95                      /**< 更新密钥变更确认 */


/*传输原因*/
#define         ASDU_COT_60870_AUTH                 14                      /**< 认证 */
#define         ASDU_COT_60870_KEEP_SESSION_KEY     15                      /**< 保持会话密钥 */
#define         ASDU_COT_60870_UPDATE_KEY           16                      /**< 维护用户角色和更新密钥 */

/*安全组件处理返回码*/
#define         RET_SELF_PROCESS                    0                       /**< 安全组件处理 */
#define         RET_NON_CRITICAL_ASDU               1                       /**< 不是关键ASDU,也不是扩展asdu,标准协议处理 */
#define         RET_CHALLENGE_AUTU_PASS             2                       /**< 挑战认证通过，标准协议响应 */
#define         RET_AR_AUTH_PASS                    3                       /**< 侵略认证通过，标准协议响应 */
#define         RET_DO_NOT_PROCESS                  4                       /**< 丢弃消息，不处理 */
#define         RET_WAIT_SECURITY_REPLY             5                       /**< 等待安全应答 */
#define         RET_BASE_PROTO_PROCESS              6                       /**< 基础协议消息处理 */


/*asdu处理器错误码*/
enum ASDU_PROC_ERR {
    PROC_NOERR = 0,                          /**< 无错误 */
    PROC_USR_INVALID = 1,                   /**< 无效的用户 */
    PROC_MAC_INVALID = 2,                   /**< 无效的MAC */
    PROC_WKD_INVALID = 3,                   /**< 无效的WKD */
    PROC_CSQ_NOT_MATCH = 4,                 /**< CSQ不匹配 */
    PROC_CH_REPLY_BY_KEYASDU = 5,           /**< 挑战使用关键asud响应 */
    PROC_CH_REPLY_BY_ER = 6,                /**< 挑战使用错误消息响应 */
    PROC_REPLY_TIMEOUT = 7,                 /**< 回复超时 */
    PROC_RSC_NOT_RECOGNIZED = 8,            /**< RSC无法识别 */
    PROC_INVALID_MAL = 9,                   /**< 无效的mac算法 */
    PROC_INVALID_KEY_STATUS = 10,            /**< 会话密钥状态不是OK */
    PROC_FRAME_ERR = 11,                     /**< 帧错误 */
    PROC_VERI_FAIL = 12,                     /**< 验签失败 */
    PROC_KSQ_INVALID = 13,                    /**< ksq无效 */
    PROC_COT_INVALID = 14,                  /**< 无效的传输原因 */
    PROC_VSQ_FAIL = 15,                     /**< 可变结构限定词错误 */
    PROC_INVALID_CRITICAL_ASDU = 16,      /**< 无效的关键ASDU */
    PROC_INVALID_EXT_ASDU = 17,           /**< 无效的扩展ASDU */
};


/**/

struct ASDU_PROC_ACtI {
    enum ASDU_PROC_ERR  errcode;
    void (*action)(void *ctx);
};


/*分段控制宏定义*/
#define         SET_FIR(X)      (X |= 0x40)
#define         SET_FIN(X)      (X |= 0x80)
#define         RESET_FIR(X)    (X &= (~0x40))
#define         RESET_FIN(X)    (X &= (~0x80))
#define         CHECK_FIR(X)    (X & 0x40)
#define         CHECK_FIN(X)    (X & 0x80)


/*密钥*/
#define         PRIVATE_KEY_LEN                 32                      /**<会话密钥长度 */ 


/*杂项*/
#define         TIMER_TICK                      100                      /**< 定时器定时周期100ms */
#define         MIRROR_ORIGI_ADDR                                       /**< 镜像原地址 */

typedef struct security security_t;     //前置声明

/**
 * @brief   滑动时间窗口
 */       
typedef struct slid_time_window {
    UINT8  alloc;               /** 时间戳队列容量 */
    Uint8  free;                /** 空闲数量 */
    UINT8  head;
    UINT8  tail;
    time_t Tbuf[]               /**< 时间戳队列 */
}slid_time_window_t;


slid_time_window_t *slid_tw_create(UINT8 capacity);
void slid_tw_destroy(slid_time_window_t *win);
void slid_tw_clear_expired(slid_time_window_t *win, time_t now, time_t window_s);
UINT8 slid_tw_add(slid_time_window_t *win, time_t now, time_t window_s);
UINT8 slid_tw_get_count(slid_time_window_t *win);
void slid_tw_reset(slid_time_window_t *win);
UINT8 slid_tw_check_span_less(slid_time_window_t *win, time_t interval_s);


/*扩展ASDU属性*/
struct asdu_ex_attr {
    Uint8     TI_sizeof;              /**< 类型标识符大小 */
    Uint8     VSQ_sizeof;             /**< 可变结构限定词大小 */
    Uint8     COT_sizeof;             /**< 传输原因大小 */
    Uint8     CA_sizeof;              /**< 公共地址大小 */
    Uint8     ASC_sizeof;             /**< 分段控制大小 */
};

/*扩展ASDU*/
#define     MAX_LEN_PAYLOAD_DATA       512
struct asdu_ex {
    /* data */
    Uint8     ti;
    Uint8     vsq;
    Uint16    cot;
    Uint16    ca;
    uint8_t   segment;          
    Uint16    payload_len;                                /**< 负载数据长度 */
    Uint8     payload[MAX_LEN_PAYLOAD_DATA];              /**< 负载数据,从消息结构的第一个字节开始 */
};


/* 挑战消息属性 */
struct challenge_msg_attr
{
    Uint8     CSQ_sizeof;            /**< 请求序列号大小 */
    Uint8     USR_sizeof;            /**< 用户号大小 */
    Uint8     HAL_sizeof;            /**< HMAC算法大小 */
    Uint8     RSC_sizeof;            /**< 请求原因码大小 */
    Uint8     CLN_sizeof;            /**< 请求数据大小 */
    Uint8     PRD_sizeof;            /**< 伪随机数大小 */
};

/*挑战消息数据结构*/
struct challenge_msg_stru {
    Uint8     type;                   /**< 类型标识符 */
    Uint8     vsq;                    /**< 可变结构限定词 */
    Uint8     cot;                    /**< 传送原因 */
    Uint16    length;                 /**< 挑战消息长度 */
    Uint8     payload[256];           /**< 挑战消息数据 */
};


/* 应答消息属性 */
struct reply_msg_attr
{
    /* data */
    Uint8     CSQ_sizeof;            /**< 请求序列号大小 */
    Uint8     USR_sizeof;            /**< 用户号大小 */
    Uint8     HLN_sizeof;            /**< HMAC长度大小 */
};

/*应答消息数据结构*/
struct reply_msg_stru {
    Uint8     type;                   /**< 类型标识符 */
    Uint8     vsq;                    /**< 可变结构限定词 */
    Uint8     cot;                    /**< 传送原因 */
    Uint16    length;                 /**< 应答消息长度 */
    Uint8 payload[256];               /**< 应答消息数据 */
};


#define AMR_USR_UNUSED                  /**< 主动认证USR, 本消息未使用 */
#define ARM_USR_DEF                     /**< 主动认证USR, 缺省 */

/* 主动认证消息属性 */
struct amr_msg_attr
{
    /* data */
    Uint8     CSQ_sizeof;            /**< 请求序列号大小 */
    Uint8     USR_sizeof;            /**< 用户号大小 */
};

/*主动认证消息数据结构 */
struct amr_msg_stru {
    Uint8     type;                /**< 类型标识符 */
    Uint8     vsq;                 /**< 可变结构限定词 */
    Uint8     cot;                 /**< 传送原因 */
    Uint16 length;                 /**< 消息长度 */
    Uint8  payload[256];           /**< 消息数据 */   
};


/*密钥状态请求*/
struct ksr_msg_attr
{
    /* data */
    Uint8     USR_sizeof;            /**< 用户号大小 */
};

/*密钥状态*/
#define     KS_KST_UNUSED               0   /**< 未使用 */
#define     KS_KST_OK                   1   /**< 会话密钥有效 */
#define     KS_KST_NOT_INIT             2   /**< 被控站重启以后没有收到key changer消息，会话密钥无效 */
#define     KS_KST_COMM_FAIL            3   /**< 通讯失败，会话密钥无效 */
#define     KS_KST_AUTH_FAIL            4   /**< 被控主站收到不可信的key changer消息，会话密钥无效 */

/*密钥封装算法*/
#define     KWA_AES_128                 1
#define     KWA_AES_256                 2

/*
 * Error codes and meanings used within this module
 */
#define AESKW_OK             0
#define AESKW_BAD_PARAM      1
#define AESKW_CIPHER_FAIL    2
#define AESKW_INTEGRITY_FAIL 3

/*
 * Define module-level global constants
 */
static const unsigned char AES_Key_Wrap_Default_IV[] = /* The default IV    */
{
    0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6, 0xA6
};


/* 密钥状态消息 */
struct ks_msg_attr
{
    /* data */
    Uint8     KSQ_sizeof;             /**< 密钥变更序列号大小 */
    Uint8     USR_sizeof;             /**< 用户编号大小 */
    Uint8     KWA_sizeof;             /**< 密钥包装算法 */
    Uint8     KST_sizeof;             /**< 密钥状态 */
    Uint8     MAL_sizeof;             /**< HMAC算法大小 */
    Uint8     KCL_sizeof;             /**< 密钥状态挑战数据长度大小 */
};

/*密钥状态数据结构*/
struct ks_msg_stru {
    Uint8     type;                /**< 类型标识符 */
    Uint8     vsq;                 /**< 可变结构限定词 */
    Uint8     cot;                 /**< 传送原因 */
    Uint16 length;                 /**< 消息长度 */
    Uint8  payload[256];           /**< 消息数据 */  
};


/*会话密钥改变消息*/
struct kc_msg_attr
{
    /* data */
    Uint8     KSQ_sizeof;             /**< 密钥改变序列号大小 */
    Uint8     USR_sizeof;             /**< 用户号大小 */
    Uint8     WKL_sizeof;             /**< 加密密钥数据长度大小 */
};

struct kc_msg_stru {
    Uint8     type;                /**< 类型标识符 */
    Uint8     vsq;                 /**< 可变结构限定词 */
    Uint8     cot;                 /**< 传送原因 */
    Uint16 length;                 /**< 消息长度 */
    Uint8  payload[256];           /**< 消息数据 */  
};


/*错误消息*/
#define         ERROR_UNUSED                                0           /**< 未使用 */
#define         ERROR_AUTH_FAIL                             1           /**< 认证失败 */
#define         ERROR_UNEXPE_REPLY_MSG                      2           /**< 预期之外的回复 */
#define         ERROR_NOT_REPLY_MSG                         3           /**< 无回复 */
#define         ERROR_NOT_ALLOW_ARM                         4           /**< 不允许侵略认证模式 */
#define         ERROR_NOT_ALLOW_KEY_ENCRY_ALGORITHM         6           /**< 不允许的密钥加密算法 */
#define         ERROR_NOT_ALLOW_HMAC_ALGORITHM              5           /**< 不允许的HMAC算法 */
#define         ERROR_AUTHOR_FAIL                           7           /**< 授权失败 */
#define         ERROR_NOT_ALLOW_OPTHION                     8           /**< 更新密钥变更方法不允许 */
#define         ERROR_INVALID_SIGNATURE                     9           /**< 无效签名 */
#define         ERROR_INVALID_AUTU_DATA                     10          /**< 无效认证数据 */
#define         ERROR_UNKNOW_USER                           11          /**< 未知用户 */

struct error_msg_attr
{
    /* data */
    Uint8     KSQ_sizeof;             /**< 请求序列号大小 */
    Uint8     USR_sizeof;             /**< 用户号大小 */
    Uint8     AID_sizeof;             /**< 关联ID大小 */
    Uint8     ERR_sizeof;             /**< 错误码大小 */
    Uint8     EMT_sizeof;             /**< 错误时间戳大小 */
    Uint8     ELN_sizeof;             /**< 错误文本长度大小 */
};

struct error_msg {
    Uint8     errcode;                /**< 错误码 */
    OBJ_TIME    CP56;                   /**< 错误时间戳 */
    Uint16    errlen;                 /**< 错误长度 */
    Uint8     *errtext;               /**< 错误文本 */    
};

/*用于分段控制控制的asdu缓冲区*/
struct ASDU_BUFF {
    Uint8 num;                        /**< 缓冲区中asdu数量*/
    OBJ_ASDU_60870  asdu[64];         /**< 缓冲区 */
};

// 定义CP56Time2a解析后的时间结构体
typedef struct {
    Uint16 milliseconds;  // 0-999
    Uint8 seconds;        // 0-59
    Uint8 minutes;        // 0-59
    Uint8 hours;          // 0-23
    Uint8 day;            // 1-31
    Uint8 month;          // 1-12
    Uint8 year;           // 0-99 (表示2000-2099年)
    Uint8 valid;          // 1:有效, 0:无效
    Uint8 summer_time;    // 1:夏令时, 0:标准时
} CP56Time;

// 定义CP56Time2a结构体（7字节）
typedef struct {
    unsigned char bytes[7];
} CP56Time2a;


/**
 * 顺序记法（Sequence notation）：8位结构，包含SQ、CY、CA、IV
 */

typedef union 
{
    Uint8 all;
    struct 
    {
        Uint8 sq   : 5;  // 顺序号（5位，bit0~bit4）
        Uint8 cy   : 1;  // 进位标志（1位，bit5）
        Uint8 ca   : 1;  // 计数量调整标志（1位，bit6）
        Uint8 iv   : 1;  // 无效标志（1位，bit7）
    }bit;
}SequenceNotation;

/**
 * 二进计数量读数（BCR）：包含计数量读数和顺序记法
 */
typedef struct {
    Uint32           counter_reading;    // 32位计数量读数
    SequenceNotation sequence_notation; // 8位顺序记法
} BCR;

/*安全统计信息体对象*/
typedef struct {
    Uint32      IOA;
    Uint16      AID;
    BCR         bcr;
    CP56Time2a  cp56;
}SecurityStatInfo;

//集成总计的统计地址
#define UNEXPECTED_MSG_ADDR                             0x06            /**< 意外消息 */
#define AUTH_FAIL_ADDR                                  0x00            /**< 认证失败 */
#define REPLY_TIMEOUT_ADDR                              0x07            /**< 回复超时 */
#define REKEY_DUO_TO_AUTH_FAIL_ADDR                     0x01            /**< 因认证失败导致的更新密钥 */
#define TOTAL_MSG_SEND_ADDR                             0x08            /**< 总的发送消息数 */
#define TOTAL_MSG_RECV_ADDR                             0x09            /**< 总的接收消息数 */
#define CITICAL_MSG_SEND_ADDR                           0x0a            /**< 关键asdu发送数 */
#define CITICAL_MSG_RECV_ADDR                           0x0b            /**< 关键asdu接收数 */
#define DISCARDED_MSG_ADDR                              0x0c            /**< 丢弃消息 */
#define ERR_MSG_SEND_ADDR                               0x0d            /**< 错误消息发送 */
#define ERR_MSG_RECV_ADDR                               0x11            /**< 错误消息接收 */
#define SUCC_AUTH_ADDR                                  0x0f            /**< 成功认证 */
#define SESSION_KEY_UPDATE_ADDR                         0x05            /**< 会话密钥变更 */
#define FAIL_SESSION_KEY_UPDATE_ADDR                    0x0e            /**< 会话密钥变更失败 */


/*有限状态机*/
typedef enum {          //事件类型
    EV_SESSION_KEY_STATUS_REQ = 0,                                              /**< 会话密钥状态请求事件 */
    EV_SESSION_KEY_UPDATE = 1,                                                  /**< 会话密钥变更事件 */                                               
    EV_SESSION_KEY_USR_INVALID = 2,                                             /**< 无效用户的密钥状态请求事件 */
    EV_SESSION_KEY_WKD_INVALID = 3,                                             /**< 无效WKD(包装密钥数据)密钥更改事件 */
    EV_SESSION_KEY_USR_NOT_MATCH = 4,                                           /**< 用户不匹配事件 */
    EV_RECV_KEY_ASDU = 5,                                                       /**< 接收到关键ASDU事件 */
    EV_RECV_NON_KEY_ASDU = 6,                                                   /**< 接收到非关键asdu事件 */
    EV_RECV_RP_REPORT = 7,                                                      /**< 收到应答消息事件 */
    EV_RECV_CH_REPORT = 8,                                                      /**< 收到挑战消息事件 */
    EV_RECV_ER_REPORT = 9,                                                      /**< 收到错误消息事件 */
    EV_RECV_AR_REPORT = 10,                                                      /**< 收到激进请求消息事件 */
    EV_REPLY_TIMEOUT = 11,                                                       /**< 回复超时事件 */
    EV_REPLY_TIMEOUT_OVER = 12,                                                  /**< 回复超时次数越限事件 */   
    EV_SESSION_UPDATE_TIMEOUT = 13,                                             /**< 会话密钥更新超时事件 */
    EV_MAX
}EventType;


/*安全扩展分段接收器返回值*/
enum SEG_RECV_STATUS {
    SEG_RECV_STATUS_WAIT = 0,               /*等待分段接收完成*/
    SEG_RECV_STATUS_DONE = 1,               /*分段接收完成*/
    SEG_RECV_STATUS_INVALID = 2             /*无效分段接收*/
}SegRecvStatus;




typedef struct {
    EventType type;
}Event;

/*会话密钥维护状态*/
enum {
    SESSION_KEY_IDLE,                   /**< 空闲状态 */
    SESSION_KEY_WAIT_UPDATE            /**< 等待密钥更新状态 */
};


//挑战-应答状态
enum {
    CN_RP_IDLE,                     /**< 空闲状态 */
    CN_RP_WAIT_RP,                  /**< 等待应答状态 */
    CN_RE_WAIT_CH                  /**< 等待挑战状态 */
};

/*激进模式状态*/
enum {
    AGGRESSIVE_MODE_IDLE            /**< 空闲状态 */

};


/********************   用户状态变更 ****************/

enum eKCM {     /*密钥变更方法枚举*/
    RES1 = 1,                  
    RES2 = 2,                   
    RES3 = 3,                  
    AES128_HMAC_SHA1 = 4,       
    AE256_HMAC_SHA256 = 5,
    AES256_AES_GMAC = 6
};

enum eOPR {     /*指定如何更改用户状态*/  
    UNUSED = 0,         
    ADD = 1,
    DELET = 2,
    CHANGER = 3
};

/**
 * @brief   会话密钥失效条件枚举
 */
enum eSessionKeyInvalidCondition {     /*会话密钥失效条件枚举*/
    SESSION_KEY_INVALID_STATION_REINIT = 0,     /**< 站端重新初始化 */
    SESSION_KEY_INVALID_STATION_DISCONN = 1,    /**< 站端断开连接 */
     SESSION_KEY_INVALID_SESSION_KEY_CHANGE_TIMEOUT = 2, /**< 会话密钥变更超时 */
    SESSION_KEY_INVALID_SESSION_KEY_CHANGE_EXCEED = 3, /**< 会话密钥变更次数超限 */
};

/**
 * @brief   安全扩展asdu消息头属性
 */
extern void SecurityEX_set_asdu_header_parameter(Uint8 cotSizeof, Uint8 caaSizeof);

/**
 * @brief   设置会话密钥失效
 * @param   condition 会话密钥失效条件
 */
extern void SecurityEX_set_session_Key_invalid(void *self, enum eSessionKeyInvalidCondition condition); 

/*API BEGIN*/
/**
 * @brief   创建安全组件
 * @param   组件
 * @param   父组件
 * @param   组件名称
 */
extern security_t* security_new(APP_60870 *app);

/**
 * @brief   初始化安全扩展模块
 * @param   安全扩展对象实例
 */
extern int security_init(APP_60870 *app);

/**
 * @brief   复位安全扩展模块
 */
extern void security_reset(security_t *dp);

/**
 * @brief   安全扩展处理主入口
 * @param   安全扩展对象实例
 */
extern int Security_handle(security_t *dp, OBJ_ASDU_60870 *recvAsdu, QUEUE_ASDU_60870 *sendAsdu, Uint8 flag_init);

/**
 * @brief   获取认证挑战ASDU
 */
extern OBJ_ASDU_60870* Security_GetChallengeASDU(void *self);

/**
 * @brief   获取非关键ASDU
 */
extern OBJ_ASDU_60870* Security_GetNonKeyASDU(void *self);

/**
 * @brief   设置新的更新密钥
 * @param   新的密钥
 * @param   密钥类型
 */
extern void Security_SetUpdataKey(void *self, Uint8 *newkey, Uint8 type);

/**
 * @brief   从文件中读取更新密钥
 */
extern int SecurityEX_readUpdatekey(void *self, const char *filename, uint8_t algo);

/**
 * @brief   获取最近一个发送的asdu
 */
extern int SecurityEX_getLastSndAasu(void *self, OBJ_ASDU_60870 *asdu);

/**
 * @brief   递增会话密钥变更次数
 */
extern void SecurityEX_increaseSessionKeyChangesCnt(void *self);

/**
 * @brief   使用主送模式响应关键asdu
 * @param   asdu 封装在安全扩展帧中标准asdu
 */
extern int SecurityEx_responseAsduSimple(void *self, Uint8 cot, Uint16 ca, OBJ_ASDU_60870 *asdu);

/**
 * @brief   获取激活模式状态
 */
extern int SecurityEx_getARModeStatus(void *self);

/**
 * 连接事件处理
 */
extern void SecurityEX_connEvent(void *self);

/**
 * @brief   递增总的发送ASDU
 */
extern void SecurityEX_incTotalSendAsdu(void *self);

/**
 * @brief   递增总的接收ASDU
 */
extern void SecurityEX_incTotalRecvedAsdu(void *self);

/*API END*/

/**
 * @brief   获取重发时间戳
 * @param   时间戳
 */
extern void SecurityEX_setTimestampResend(void *self, time_t ms);

/**
 * @brief   启动挑战应答定时器
 */
extern void SecurityEX_startChangerReplyTimer(void *self);


#endif /* _SECURITY_H_ */