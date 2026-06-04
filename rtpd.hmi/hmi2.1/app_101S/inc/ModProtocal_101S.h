#ifndef _MOD_PROTOCAL_101S_
#define _MOD_PROTOCAL_101S_


#define  ENABLE_DEBUG_PROTOCAL_101S         (0)
#define  CTRL_DIR_REV_101

#define  MAX_LEN_APDU_101       259
#define  NUM_APCI_IN_QUEUE_101  128

#define  LPCI_DIR_S(x)            (x | 0x80)
#define  LPCI_PRM_S(x)            (x | 0x40)
#define  LPCI_FCB_S(x)            (x | 0x20)
#define  LPCI_FCV_S(x)            (x | 0x10)

#define  LPCI_ACD_S(x)            (x | 0x20)
#define  LPCI_DFC_S(x)            (x | 0x10)

#define  LPCI_ACD_C(x)            (x & (~0x20))

#define  LPCI_FCB_C(x)            (x & (~0x20))

#define PROT_B101S         4  /**< 平衡101 */
#define PROT_U101S         5  /**< 非平衡101 */



/* 101s控制域操作 */
#define CTRL_AREA_DIR_POS           (7)
#define CTRL_AREA_PRM_POS           (6)
#define CTRL_AREA_FCB_POS           (5)
#define CTRL_AREA_FCV_POS           (4)
#define CTRL_AREA_ACD_POS           (5)
#define CTRL_AREA_DFC_POS           (4)

#define CHECK_BIT(var,pos)          ((var >> pos) & 0x01)       // 检查位是否为1
#define CHECK_FUNC(var)             (var & 0x0f)


typedef struct
{
    UINT8                   head;
    UINT8                   ctrl;
    UINT8                   addr[2];
    UINT8                   crc;
    UINT8                   tail;
} OBJ_FIX_APDU_101;

typedef struct
{
    UINT8                   head_1;    /**< 起始字符 */
    UINT8                   length_1;  /**< 长度 */
    UINT8                   length_2;  /**< 重复长度 */
    UINT8                   head_2;    /**< 重复起始字符 */
    UINT8                   ctrl;      /**< 控制域 */
    UINT8                   addr[2];   /**< 地址域 */
} OBJ_LPCI_HEAD_101;

typedef struct
{
    OBJ_LPCI_HEAD_101       apci;
    OBJ_ASDU_60870          asdu;
} OBJ_APDU_101;

typedef struct
{
    OBJ_APDU_101            apdu[NUM_ASDU_IN_QUEUE_60870];
    int                     pt_in;
    int                     pt_out;
} OBJ_QUEUE_APDU_101;

typedef struct
{
    OBJ_FIX_APDU_101        apci[NUM_APCI_IN_QUEUE_101];
    int                     pt_in;
    int                     pt_out;
} OBJ_QUEUE_APCI_101;

typedef struct
{
    INT32                   fd_uart;                        /**< 串口号 */
    UINT16                  addr_device;                    /**< 链路层地址 */
    UINT16                  CAA;                            /**< 公共地址 */
    UINT8                   flag_init_double;               //
    UINT8                   len_addr;                       // 链路层地址字段长度

    UINT8                   fcb_recv;                       /**< FCB接收 */
    UINT8                   fcb_send;                       /**< FCV发送 */
    UINT8                   flag_connect;                   /**< 连接标志字 */
    UINT8                   flag_wait_ack;                  /**< 等待确认标志 */
    UINT32                  cnt_wait_ack;                  
    UINT32                  dly_wait_ack;                   
    UINT32                  cnt_resend;                     /**< 重发计数器 */
    UINT32                  max_resend;                     /**< 最大重发次数 */

    RECV_BUFF_60870         buff_recv;                      /**< 原始数据接收缓冲区 */
    //OBJ_RECV_BUFF_60870     buff_recv_raw;                 
    QUEUE_ASDU_60870        queue_asdu;                     /**< 可变帧长接收队列 */

    QUEUE_ASDU_60870        queue_asdu_r1;                  /**< 一级用户数据队列 */
    QUEUE_ASDU_60870        queue_asdu_r2;                  /**< 二级用户数据队列 */

    OBJ_APDU_101            apdu_send;                      /*上一次发送的apdu,用于重发*/
    OBJ_FIX_APDU_101        fix_apdu_send;                  /**< 上一次发送的固定帧 */

    UINT32                  cnt_connect;                    /**< 连接时间戳 */           

    UINT32                  port_protocol;                 

    time_t                  recvFrameTimestamp;             /**< 收到帧时的时间戳 */   
    int                     recving_flag;                   /**< 正在接收标志位 */
    int                     elapse_ms;                      /**< 消逝时间 */
    UINT8                   flag_no_data;                   /**< 无数据标志位 */
    UINT8                   serial_wait;                    /**< 串口等待时间 */      
    UINT8                   serial_resend_flag;               /**< 串口重发标志位 */
} LINK_101S;

typedef struct
{
    #include "BaseComponent.h"
    LINK_101S              layer_link;
    APP_60870              layer_app;
    MOD_DATAMANAGE_60870    *p_data;
}MOD_PROTOCAL_101S;


extern UINT8                  flag_comm[2];

extern MOD_PROTOCAL_101S g_MOD_PROTOCAL_101S[2];

extern int initModProtocal_101S(MOD_PROTOCAL_101S *dp,int fd);
extern void * runLayerApp_101S(void *args);
extern MOD_PROTOCAL_101S * newModProtocal_101S(MOD_PROTOCAL_101S *dp,Component *Parent,const char *Name,int idx);
#endif // _MOD_PROTOCAL_101S_SUB_
