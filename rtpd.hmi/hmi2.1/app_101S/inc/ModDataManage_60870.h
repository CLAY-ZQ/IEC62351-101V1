#ifndef _MOD_DATAMANAGE_60870_
#define _MOD_DATAMANAGE_60870_


#include <time.h>

#define ENABLE_DEBUG        0     


#define TRACE_DEBUG(fmt, ...) do  { \
    if (ENABLE_DEBUG) printf("%s Line%d,%s "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##__VA_ARGS__); \
} while (0)

//#define IEC104_COMM_ID      6
//#define IEC101_COMM_ID      7
#define MAX_NUM_YS                          30

#define NAME_DB_CFG        "/home/wave/cfg.db"                                 //���ÿ�
//���ÿ����
#define NAME_TBL_60870S_MX                     "tbl_60870S_MX"
#define NAME_TBL_60870S_ST                     "tbl_60870S_ST"
#define NAME_TBL_60870S_SG                     "tbl_60870S_SG"
#define NAME_TBL_60870S_CO                     "tbl_60870S_CO"
#define NAME_TBL_60870S_ENER                   "tbl_60870S_ENER"
#define NAME_TBL_60870S_COUNT_FIX              "tbl_60870S_count_fix"
#define NAME_TBL_60870S_COUNT_MAX              "tbl_60870S_count_max"
#define NAME_TBL_60870S_COUNT_MIN              "tbl_60870S_count_min"
#define NAME_TBL_60870S_EVENT_MX               "tbl_60870S_event_MX"
#define NAME_TBL_60870S_EVENT_ST               "tbl_60870S_event_ST"
#define NAME_TBL_60870S_SOE                    "tbl_60870S_soe"



#define  NUM_OBJ_DATA_60870                512
#define  NUM_OBJ_ST_60870                  128
#define  NUM_OBJ_SG_60870                  64
#define  NUM_OBJ_SOE_60870                 256
#define  NUM_OBJ_EVENT_60870               32
#define  NUM_OBJ_LINK_YT_60870             32

#define TYPE_REFER_INDEX0 0
#define TYPE_REFER_INDEX1 1
#define TYPE_REFER_INDEX2 2
#define TYPE_REFER_INDEX3 3
#define TYPE_REFER_INDEX4 4
#define TYPE_REFER_INDEX5 5


#define  PROTOCAL_TYPE_60870_101           101
#define  PROTOCAL_TYPE_60870_103           103
#define  PROTOCAL_TYPE_60870_104           104

//60870�������Ͷ���
#define  DT_60870_NULL            0
#define  DT_60870_BOOL            1
#define  DT_60870_INT8            43
#define  DT_60870_UINT8           32
#define  DT_60870_INT16           33
#define  DT_60870_UINT16          45
#define  DT_60870_INT32           2
#define  DT_60870_UINT32          35
#define  DT_60870_INT64           36
#define  DT_60870_UINT64          37
#define  DT_60870_FLOAT32         38
#define  DT_60870_FLOAT64         39
#define  DT_60870_OCTER_STRING    4
#define  DT_60870_STRING          4

#define  NUM_DATA_IN_QUEUE_60870           256

#define  NUM_OBJ_DATA_60870                  512
#define  NUM_OBJ_ST_60870                  128
#define  NUM_OBJ_SG_60870                  64
#define  NUM_OBJ_SOE_60870                 256
#define  NUM_OBJ_EVENT_60870               32

#define  START_ADDR_60870_ST               0x0001
#define  START_ADDR_60870_MX               0x4001
#define  START_ADDR_60870_CO               0x6001
#define  START_ADDR_60870_ENER             0x6401
#define  START_ADDR_60870_SG               0x8001

#define  START_ADDR_60870_SG_DEV           0x8001  
#define  START_ADDR_60870_SG_RUN           0x8020
#define  START_ADDR_60870_SG_SET           0x8220


#define  MAX_NUM_ST_ASDU1_SQ        60     // 信息体对象连续: 最大支持250个
#define  MAX_NUM_ST_ASDU1_NO_SQ     83      // 信息体对象不连续: 最大支持83个
#define  MAX_NUM_MX_ASDU9_SQ        80     //
#define  MAX_NUM_MX_ASDU9_NO_SQ     48      // 
#define  MAX_NUM_MX_ASDU13_SQ       48      // 信息体对象连续: 最大支持61个 
#define  MAX_NUM_MX_ASDU13_NO_SQ    34      // 信息体对象不连续：最大支持40个
#define  MAX_NUM_SOE_ASDU30_SQ      31      // 信息体对象连续: 最大支持31个
#define  MAX_NUM_SOE_ASDU30_NO_SQ   25      // 信息体对象不连续：最大支持25个
#define  MAX_NUM_ENER_ASDU206_SQ    40      // 
#define  MAX_NUM_ENER_ASDU206_NO_SQ 25      //
#define  MAX_NUM_ENER_ASDU207_SQ    20      //
#define  MAX_NUM_ENER_ASDU207_NO_SQ 16      // 


#define LINK_CTRL_DIR                0x80	// 
#define LINK_CTRL_PRM                0x40	/**< 数据帧方向【0: 响应帧 1: 发送帧】 */
// ���Ʒ���
#define LINK_CTRL_C_FCB              0x20	// Frame Count Bit
#define LINK_CTRL_C_FCV              0x10	// Frame Count Valid
// ���ӷ���
#define LINK_CTRL_M_ACD              0x20	// Ҫ�����λ
#define LINK_CTRL_M_DFC              0x10	// Data Flow Control


#define FUN_CODE_C_RESTART           0x00       /*< 复位链路    */
#define FUN_CODE_C_TEST_LINK         0x02       /*< 测试链路       */
#define FUN_CODE_C_RESET_PROC        0x01       /*< 复位用户进程   */
#define FUN_CODE_C_RESET_FCB         0x07       
#define FUN_CODE_C_CALL_REQ          0x08       /**< 响应帧说明访问要求 */
#define FUN_CODE_C_CALL_LINK_STA     0x09       /*<  召唤链路状态   */    
#define FUN_CODE_C_CALL_DATA1        0x0A       /*<  召唤一级用户数据*/
#define FUN_CODE_C_CALL_DATA2        0x0B       /*<  召唤二级用户数据*/
// �ɱ�֡
#define FUN_CODE_C_SENDDATA          0x03       /*< 传送数据*/
#define FUN_CODE_C_SENDDATA_NACK     0x04

// 响应帧链路层功能码
#define FUN_CODE_M_CON_CONFIRM       0x00       /*< 确认帧  */
#define FUN_CODE_M_CON_BUSY          0x01       /*< 链路忙 */
#define FUN_CODE_M_RESP_NO_DATA      0x09       /*< 无所召唤的数据*/
#define FUN_CODE_M_RESP_LINK_STA     0x0B       /*< 链路状态   */
#define FUNC_CODE_M_NO_LINK_SRV      0x0f       /*< 无链路服务*/

#define FUN_CODE_M_RESP_DATA         0x08

// ----�������ܺ�-----
#define LINK_GET_FUN_CODE(C) 		(C & 0x0F)
#define LINK_SET_ACD(C) 			(C | LINK_CTRL_M_ACD)

// ----ASDU TYPE�������----
#define ASDU_TYPE_60870_SIQ_NO_STAMP	    1		/*单点遥信             ASDU1*/
#define ASDU_TYPE_60870_DIQ_NO_STAMP	    3		/*双点遥信             ASDU3*/
#define ASDU_TYPE_60870_MEASUER_NORM_VAL    9		/*        ASDU9*/
#define ASDU_TYPE_60870_MEASUER_SCALE_VAL   11		/*        ASDU11*/
#define ASDU_TYPE_60870_MEASUER_FLOAT_VAL   13		/*        ASDU13*/
#define ASDU_TYPE_60870_SIQ_WITH_STAMP      30		/*          ASDU30*/
#define ASDU_TYPE_60870_DIQ_WITH_STAMP      31		/*          ASDU31*/
#define ASDU_TYPE_60870_EVENT_FAULT         42		/*                  ASDU42*/
#define ASDU_TYPE_60870_CMD_SP              45		/*                       ASDU45*/
#define ASDU_TYPE_60870_CMD_DP              46		/*                       ASDU46*/
#define ASDU_TYPE_60870_CMD_NORM            48		/*                ASDU48*/
#define ASDU_TYPE_60870_CMD_FLOAT           50		/*                ASDU50*/
#define ASDU_TYPE_60870_INIT_FINISHED       70		/*                     ASDU70*/
#define ASDU_TYPE_60870_CALL_ALL            100		/*                         ASDU100*/
#define ASDU_TYPE_60870_COUNTER_CALL        101		/*                 ASDU101*/
#define ASDU_TYPE_60870_TIME_SYNC           103		/*                     ASDU103*/
#define ASDU_TYPE_60870_TEST                104		/*                       ASDU104*/
#define ASDU_TYPE_60870_RESET_PROG          105		/**< 复位进程命令 */ 
#define ASDU_TYPE_60870_CALL_DIR            122     /*                    ASDU122*/
#define ASDU_TYPE_60870_RESPONSE_DIR        126     /*                       ASDU126*/
#define ASDU_TYPE_60870_CHG_SET_GRP         200		/*                    ASDU200*/
#define ASDU_TYPE_60870_READ_SET_GRP        201		/*                      ASDU201*/
#define ASDU_TYPE_60870_READ_SET            202		/*                 ASDU202*/
#define ASDU_TYPE_60870_WRITE_SET           203		/*                 ASDU203*/
#define ASDU_TYPE_60870_CUM_FLOAT_NS	    206  	/*     ASDU206*/
#define ASDU_TYPE_60870_CUM_FLOAT_WS	    207  	/*       ASDU207*/
#define ASDU_TYPE_60870_TRANS_FILES         210		/*                   ASDU210*/
#define ASDU_TYPE_60870_UPDATE_PROG         211		/*                    ASDU211*/


#define ASDU_COT_T(x)                       (0x80|x)
#define ASDU_COT_N(x)                       (0x40|x)


#define ASDU_COT_60870_C_REQUEST   		    5		
#define ASDU_COT_60870_C_ACT       		    6		/*激活  */
#define ASDU_COT_60870_C_STOP_ACT  		    8		/*ֹͣ停止激活  */

/*传送原因*/
#define ASDU_COT_60870_M_NULL       		0		/**/
#define ASDU_COT_60870_M_PERIOD      		1		/*周期上送*/
#define ASDU_COT_60870_M_SCAN       		2		/*背景扫描*/
#define ASDU_COT_60870_M_SPON       		3		/*突发*/
#define ASDU_COT_60870_M_INIT       		4		/*初始化*/
#define ASDU_COT_60870_M_ACT_CONFIRM        7		/**< 确认应答 */
#define ASDU_COT_60870_M_STOP_ACT_CONFIRM   9		/*ͣ*< 取消应答*/
#define ASDU_COT_60870_M_ACT_END   		    10		/**< 应答结束 */
#define ASDU_COT_60870_M_FILE_TRANS		    13		/*�ļ�����*/
#define ASDU_COT_60870_M_INTROGEN 		    20		/**< 响应站召唤 */
#define ASDU_COT_60870_M_INRO1 		        21		/*��Ӧ��1���ٻ�*/
#define ASDU_COT_60870_M_INRO2 		        22		/*��Ӧ��2���ٻ�*/
#define ASDU_COT_60870_M_INRO3 		        23		/*��Ӧ��3���ٻ�*/
#define ASDU_COT_60870_M_INRO4 		        24		/*��Ӧ��4���ٻ�*/
#define ASDU_COT_60870_M_INRO5 		        25		/*��Ӧ��5���ٻ�*/
#define ASDU_COT_60870_M_INRO6 		        26		/*��Ӧ��6���ٻ�*/
#define ASDU_COT_60870_M_INRO7 		        27		/*��Ӧ��7���ٻ�*/
#define ASDU_COT_60870_M_INRO8 		        28		/*��Ӧ��8���ٻ�*/
#define ASDU_COT_60870_M_INRO9 		        29		/*��Ӧ��9���ٻ�*/
#define ASDU_COT_60870_M_INRO10 		    30		/*��Ӧ��10���ٻ�*/
#define ASDU_COT_60870_M_INRO11 		    31		/*��Ӧ��11���ٻ�*/
#define ASDU_COT_60870_M_INRO12 		    32		/*��Ӧ��12���ٻ�*/
#define ASDU_COT_60870_M_INRO13 		    33		/*��Ӧ��13���ٻ�*/
#define ASDU_COT_60870_M_INRO14 		    34		/*��Ӧ��14���ٻ�*/
#define ASDU_COT_60870_M_INRO15 		    35		/*��Ӧ��15���ٻ�*/
#define ASDU_COT_60870_M_INRO16 		    36		/*��Ӧ��16���ٻ�*/
#define ASDU_COT_60870_M_UNKOWN_TYPE 		44		/**< 未知asdu类型 */
#define ASDU_COT_60870_M_UNKOWN_COT 		45		/**< 未知的传送原因 */
#define ASDU_COT_60870_M_UNKOWN_ADDR 		46		/**< 未知公共地址 */
#define ASDU_COT_60870_M_UNKOWN_INF_ADDR 	47		/**< 未知的信息体对象地址 */
#define ASDU_COT_60870_M_ERR_YK_RYB     	48		/*ң��ִ����ѹ��״̬����*/
#define ASDU_COT_60870_M_ERR_YK_STAMP    	49		/*ң��ִ��ʱ�������*/
#define ASDU_COT_60870_M_ERR_YK_AUTH     	50		/*ң��ִ������ǩ����֤����*/

#define ASDU_COT_60870_M_REQCOGEN 	        37		/*��Ӧ���������ٻ�*/
#define ASDU_COT_60870_M_REQCO1 		    38		/*��Ӧ��1��������ٻ�*/
#define ASDU_COT_60870_M_REQCO2 		    39		/*��Ӧ��2��������ٻ�*/
#define ASDU_COT_60870_M_REQCO3 		    40		/*��Ӧ��3��������ٻ�*/
#define ASDU_COT_60870_M_REQCO4 		    41		/*��Ӧ��4��������ٻ�*/

// ----ASDU 100 ���б�����Ϣ----
#define ASDU100_QOI_60870_INTROGEN	    20		// ��վ�ٻ�
#define ASDU100_QOI_60870_INTRO_GRP1	21		// ��1���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP2	22		// ��2���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP3	23		// ��3���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP4	24		// ��4���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP5	25		// ��5���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP6	26		// ��6���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP7	27		// ��7���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP8	28		// ��8���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP9	29		// ��9���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP10	30		// ��10���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP11	31		// ��11���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP12	32		// ��12���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP13	33		// ��13���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP14	34		// ��14���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP15	35		// ��15���ٻ�
#define ASDU100_QOI_60870_INTRO_GRP16	36		// ��16���ٻ�

// ----ASDU 101 ���ܼ������б�����Ϣ----
#define ASDU101_QCC_60870_RQT_1		1		// �����������1��
#define ASDU101_QCC_60870_RQT_2		2		// �����������2��
#define ASDU101_QCC_60870_RQT_3		3		// �����������3��
#define ASDU101_QCC_60870_RQT_4		4		// �����������4��
#define ASDU101_QCC_60870_RQT_GEN	5		// �ܵ����������
#define ASDU101_QCC_60870_FRZ_0		0		// ��(�޶����λ��
#define ASDU101_QCC_60870_FRZ_1		1		// ���������᲻����λ���������ֵΪ�ۼ�����
#define ASDU101_QCC_60870_FRZ_2		2		// �������������λ���������ֵΪ������Ϣ��
#define ASDU101_QCC_60870_FRZ_3		3		// ��������λ


//asdu优先级
#define APDU_PRIORITY_LINK          0       // 
#define APDU_PRIORITY_INIT_FINISHED 1       // 
#define APDU_PRIORITY_SA_PROC       2      //安全认证 
#define APDU_PRIORITY_ST_CHG        3       // 
#define APDU_PRIORITY_MX_CHG        3       //
#define APDU_PRIORITY_CALL_ALL_INIT 5       //
#define APDU_PRIORITY_REMOTE_CTRL   6       // 
#define APDU_PRIORITY_CALL_ALL      7       // 
#define APDU_PRIORITY_EVENT_FAULT   8       // 
#define APDU_PRIORITY_TIME_SYNC     9       // 
#define APDU_PRIORITY_MX_PERIOD     10       // 
#define APDU_PRIORITY_RESET_PROG    11       // 
#define APDU_PRIORITY_CALL_FILES    12      //
#define APDU_PRIORITY_TRANS_FILES   13      // 
#define APDU_PRIORITY_CALL_ENER     14      // 
#define APDU_PRIORITY_SG_PROC       15      // 


//ң��״̬
#define APDU_REMOTE_CTRL_NULL           0       // 无遥控
#define APDU_REMOTE_CTRL_SEL            1       // 遥控选择
#define APDU_REMOTE_CTRL_EXE            2       // 遥控执行
#define APDU_REMOTE_CTRL_CANSEL         3       // 遥控取消
#define APDU_REMOTE_CTRL_SIGNAL_RESET   4       //信号复归  add by clay

#define APDU_SCO_OPEN               0       // ����ң�أ���
#define APDU_SCO_CLOSE              1       // ����ң�أ���

#define APDU_DCO_ERR_1              0       // ˫��ң�أ���Ч
#define APDU_DCO_OPEN               1       // ˫��ң�أ���
#define APDU_DCO_CLOSE              2       // ˫��ң�أ���
#define APDU_DCO_ERR_2              3       // ˫��ң�أ���Ч

#define APDU_REMOTE_CTRL_TIME_OUT   60      /**< 遥控超时时间60s */

//��ֵ�޸�״̬
#define APDU_MODIFY_SET_NULL        0       // ��
#define APDU_MODIFY_SET_SEL         1       // Ԥ��
#define APDU_MODIFY_SET_TIME_OUT    60      // ��ֵԤ�ó�ʱʱ��

//����������ʶ
#define APDU_PI_CONT(x)            (x & 0x01)
#define APDU_PI_CR(x)              (x & 0x40)
#define APDU_PI_SE(x)              (x & 0x80)

//�ļ����������ʶ
#define APDU_FOID_NULL                     0   // ��
#define APDU_FOID_DIR_R                    1   // ��Ŀ¼
#define APDU_FOID_DIR_R_CONFIRM            2   // ��Ŀ¼ȷ��
#define APDU_FOID_FILE_R_ACT               3   // ���ļ�����
#define APDU_FOID_FILE_R_ACT_CONFIRM       4   // ���ļ�����ȷ��
#define APDU_FOID_FILE_R_TRANS             5   // ���ļ����ݴ���
#define APDU_FOID_FILE_R_TRANS_CONFIRM     6   // ���ļ����ݴ���ȷ��
#define APDU_FOID_FILE_W_ACT               7   // д�ļ�����
#define APDU_FOID_FILE_W_ACT_CONFIRM       8   // д�ļ�����ȷ��
#define APDU_FOID_FILE_W_TRANS             9   // д�ļ����ݴ���
#define APDU_FOID_FILE_W_TRANS_CONFIRM     10  // д�ļ����ݴ���ȷ��

#define APDU_FOID_SUCCESS                 0
#define APDU_FOID_FAILURE                 1

#define APDU_DEF_PATH                     "./"

#define NUM_ASDU_IN_QUEUE_60870     128

#define MX_TYPE_NAV_RATE            100     // ��һ��ң��ֵ�ķŴ��� 100��

#define MAX_NUM_TRANS_FILES         260
#define MAX_FILE_TRANS_LEN          220

#define UPDATE_60870_NULL           0
#define UPDATE_60870_ACTIVE         1
#define UPDATE_60870_TRANS          2
#define UPDATE_60870_TRANS_FIN      3
#define UPDATE_60870_EXEC           4

#define Num_Fact_Do    8
#define  FACT_NUM_SW   (Num_Fact_Do >> 1)

#define NAME_60870_CO_SEL           "select"
#define NAME_60870_CO_EXE           "oper"
#define NAME_60870_CO_CANCEL        "cansel"
#define NAME_60870_CO_NULL          "null"

#define DESC_60870_CO_SEL           "ѡ��"
#define DESC_60870_CO_EXE           "ִ��"
#define DESC_60870_CO_CANCEL        "����"
#define DESC_60870_CO_NULL          "��"

#define  SET_TIMEOUT_T0      30
#define  SET_TIMEOUT_T1      15//15
#define  SET_TIMEOUT_T2      10
#define  SET_TIMEOUT_T3      20

typedef struct
{
    int len_cot;
    int len_com_addr;
    int len_msg_addr;
    int pt_cot;
    int pt_com_addr;
    int pt_msg;
} STR_ASDU_60870;

typedef struct
{
    UINT8                   type;           /**< 类型标识符 */
    UINT8                   vsq;            /**< 可变结构限定词 */
    UINT8                   val[247];       
    INT8                    priority;       /**< 优先级 */
    INT8                    len;            /**< asdu长度 */
    INT8                    reserved;
}  OBJ_ASDU_60870;

typedef struct
{
    OBJ_ASDU_60870          asdu[NUM_ASDU_IN_QUEUE_60870];              /**< 数据缓冲区 */
    int                     pt_in;                                      /**< 数据输入 */
    int                     pt_out;                                     /**< 数据输出 */
} QUEUE_ASDU_60870;

typedef struct
{
    UINT8                   flag_remote_ctrl;     /**< 遥控标志 */
    int                     idx_obj_co;           /**< 遥控点号 */
    UINT32                  cnt_remote_ctrl;      /**< 记录遥控时间戳 */
    OBJ_ASDU_60870          asdu_remote_ctrl;     // ASDU
} OBJ_CTRL_60870;

typedef struct
{
    UINT8                   flag_modify_sg;     // ��־����ֵ�޸�״̬
    UINT32                  cnt_modify_sg;      // ������������Ԥ��
    int                     grp_prefix;         // ��ֵ��ţ�Ԥ��
} OBJ_RW_SG_60870;

typedef struct
{
    INT8                    name[MAX_NAME_LEN];
    UINT8                   attr;
    VAL_4B                  size;
    OBJ_TIME                time;
} OBJ_FILE_60870;

typedef struct
{
    char                    path_dir[128];           // ·����Ŀ¼
    char                    path_file[128];          // ·�����ļ�
    int                     foid;               // ������ʶ
    OBJ_FILE_60870          obj_file;           // �ļ�����
    VAL_4B                  pt_trans;           // �ļ�����ָ��
    VAL_4B                  size_trans;         // �ļ����͵Ĵ�С
    int                     fd;                 // �ļ����
    unsigned int            time_last;          // �ϴ��ļ�����ʱ��
} OBJ_RW_FILE_60870;


typedef union SIQ
{
    UINT8 siq_all;
    struct SIQ_BitField
    {
        UINT8 spi : 1;              //单点信息
        UINT8 RES : 3;              //保留位
        UINT8 BL  : 1;              //封锁位
        UINT8 SB  : 1;              //取代位
        UINT8 NT  : 1;              //当前值
        UINT8 IV  : 1;              //有效位
    }siq_bit;
}SIQ_t;


typedef union DIQ
{
    UINT8 diq_all;
    struct DIQ_BitField
    {
        UINT8 dpi : 2;              //双点信息
        UINT8 RES : 2;              //保留位
        UINT8 BL  : 1;              //封锁位
        UINT8 SB  : 1;              //取代位
        UINT8 NT  : 1;              //当前值
        UINT8 IV  : 1;              //有效位
    }diq_bit;
}DIQ_t;

typedef union QDS
{
    UINT8 qds_all;
    struct QDS_BitField {
        UINT8 OV :  1;               //溢出位
        UINT8 RES : 3;              //保留位
        UINT8 BL  : 1;              //封锁位
        UINT8 SB  : 1;              //取代位
        UINT8 NT  : 1;              //当前值
        UINT8 IV  : 1;              //有效位
    }qds_bit;
}QDS_t;



#define LEN_NAME_STRING                    128

#define MAX_EVENT_TYPE_NUM_60870                  64

#define MAX_DEAD_ZONE_NUM                   6
#define DEAD_ZONE_I                         0
#define DEAD_ZONE_U_AC                      1
#define DEAD_ZONE_U_DC                      2
#define DEAD_ZONE_POWER                     3
#define DEAD_ZONE_FREQ                      4
#define DEAD_ZONE_COS                       5

#define DEV_NO_CO_NO_SW                     1
#define ID_CO_ONOFF_CTRL                    2
#define SADDR_ONOFF_CTRL                    11

#define MAX_TRIP_ITEM                       16
#define MASK_TRIP_NUM                       0x0f

#define MAX_FAULT_INFO                      16
#define MASK_FAULT_NUM                      0x0f

#define MAX_MX_NUM_OF_EVENT                 MAX_FAULT_INFO

#define PT_COUNT_15                          8
#define PT_COUNT_DAY                         16
#define PT_COUNT_REV                         24

#define TYPE_CO_REFER_INDEX0 0
#define TYPE_CO_REFER_INDEX1 1
#define TYPE_CO_REFER_INDEX2 2

#define CO_NO_RESET          0xffff

typedef struct
{
    int           num_trip;
    OBJ_DATA      array_trip[MAX_TRIP_ITEM];
    int           num_fault;
    OBJ_DATA        array_fault[MAX_FAULT_INFO];
} ONE_EVENT;

typedef struct 
{
    int gin;
    struct timeval t_val;
    UINT32 common_addr;
    STR_ASDU_60870 asdu_str;
    UINT8 dt_val;
    UINT8 no_send;
    OBJ_TIME time;
    int index1,index2;
    OBJ_DATA ddata;
} OBJ_SOE_D_DATA;

typedef struct
{
    //���ڵ���Ϣ
    #include "BaseComponent.h"
    UINT8          *in_remote_ctrl;
    UINT8          *extern_set_time_enable;
    
    //平台接口
    EVENT_FILE     *soe_file;                   //变位引用表
    REFPARAMETER   *soe_refer_table;
    UINT16         soe_rpt_addr_gs;            

    EVENT_FILE     *self_file;                  //自检引用表
    REFPARAMETER   *self_refer_table;
    UINT16         self_rpt_addr_gs;

    REFPARAMETER   *trip_refer_table;           //动作引用表
    EVENT_FILE     *trip_file;  
    UINT16         trip_rpt_addr_gs;

    //�����¼��ӿ�
    UINT16         wave_addr_gs;
    WAVE_FILE      *sram_wave_file;
    HDR_TRIPINFO   *hdr_trip_info;
	HDR_FAULTINFO  *hdr_fault_info;
	// REFPARAMETER   *trip_refer_table;           //动作引用表
	REFPARAMETER   *fault_info_refer_table;     //故障信息引用表

    DESCRIPTION    **mx_description;
    DESCRIPTION    **ener_description;

    REFPARAMETER   *mx_refer_table;         //遥测引用表
    REFPARAMETER   *st_refer_table;         //遥信引用表
    REFPARAMETER   *ener_refer_table;       //遥脉引用表
    REFPARAMETER   *co_refer_table;         //遥控引用表
    REFPARAMETER   *sg_refer_table;         /**< 定值引用表 */
    REFPARAMETER   *mx_quality_refer_table;
    REFPARAMETER   *st_quality_refer_table;

    SIGNAL_VALUE** mx_quality_value_ptr;
    SIGNAL_VALUE** st_quality_value_ptr;

    int            num_obj_allst_quality;
    int            num_obj_mx_quality;

    //�Լ�
    // REFPARAMETER   *self_refer_table;       //自检引用表
    SIGNAL_VALUE** self_value_ptr;

    SIGNAL_VALUE** mx_value_ptr;
    SIGNAL_VALUE** st_value_ptr;
    SIGNAL_VALUE** ener_value_ptr;
    SIGNAL_VALUE** trip_value_ptr;
    SIGNAL_VALUE** soe_value_ptr;

    LOGIC2COMM     *co_logic2comm;
    LOGIC2COMM     *yt_logic2comm;
    UINT32         *co_type;
    int32          pt_reset_in_co_refer;
    int32          num_co_in_co_refer;


    OBJ_DATA        *obj_mx;
    OBJ_DATA      *obj_st;
    OBJ_DATA      *obj_ener;
    OBJ_CO        *obj_co;
    OBJ_SG        *obj_sg;
    OBJ_DATA      *obj_cfg_soe;
    OBJ_DATA      *obj_cfg_trip;
    OBJ_DATA      *obj_cfg_fault;
    OBJ_YT        *obj_yt;


    //ONE_EVENT     obj_cfg_event;//�¼���Ҫ��ң�⡢ң�ŵ�ֵ��ָ��ptr���浽val�У���Ϊָ����ָ���ֵ���ܻ����ڴ��б仯��

//    OBJ_DATA                *obj_mx;    // ���ݶ��� ң��
//    OBJ_DATA                *obj_st;    // ���ݶ��� ң��
//    OBJ_SG                  *obj_sg;    // ���ݶ��� ��ֵ
//    OBJ_DATA                *obj_co;    // ���ݶ��� ң��
//    OBJ_DATA                *obj_ener;  // ���ݶ��� ������

//    OBJ_DATA                *obj_msg;
//    int                     num_obj_msg;

    FLOAT32     common_yt[MAX_NUM_YS];
    UINT32 common_yt_cnt[MAX_NUM_YS];

    Uint16                  comm_yt_gin[NUM_OBJ_LINK_YT_60870];
    Uint16                  comm_yt_cnt_gin[NUM_OBJ_LINK_YT_60870];



    int                     num_obj_mx;     /*< ң��������    */
    int                     num_obj_st;     /*< 遥信点个数，单点遥信+双点遥信 */
    int                     num_obj_sg;     /*< 引用表定值数    */
    int                     num_obj_yt;
    int                     num_obj_link_yt_val;
    int                     num_obj_link_yt_cnt;
    int                     num_obj_co;
    int                     num_obj_ener;
    int                     num_obj_cfg_soe;
    int                     num_obj_cfg_trip;
    int                     num_obj_cfg_fault;
    int                     num_obj_allst;          /**< 全部遥信个数 */

    OBJ_DATA                *obj_allst;             /**< 存放全部遥信点对象 */

    UINT32                  start_addr_mx;
    UINT32                  start_addr_st;
    UINT32                  start_addr_sg;
    UINT32                  start_addr_co;
    UINT32                  start_addr_ener;
    UINT32                  start_addr_yt;


//    int                     num_obj_sg_dev;
//    UINT32                  start_addr_sg_dev;
//    int                     num_obj_sg_run;
//    UINT32                  start_addr_sg_run;
//    int                     num_obj_sg_set;
//    UINT32                  start_addr_sg_set;

    OBJ_DATA                obj_soe[NUM_OBJ_SOE_60870];
    int                     num_obj_soe;    /*soe数量*/
    int                     pt_obj_soe;     /*soe索引*/
    OBJ_TIME                time_last_read_soe;

    ONE_EVENT               obj_event[NUM_OBJ_EVENT_60870];
    int                     num_obj_event;
    int                     pt_obj_event;
    OBJ_TIME                time_last_read_event;

    //OBJ_DATA                *obj_mx_gs;
    OBJ_DATA                obj_mx_chg[NUM_OBJ_DATA_60870];
    int                     num_obj_mx_chg;     /**< 变化遥测数量 */
    int                     pt_obj_mx_chg;      /**< 变化遥测最新索引 */

    UINT8                   type_mx;              // ң�����ͣ�0:��һ�� 1��������
    UINT8                   reset_cause;          // ��λԭ��
    UINT8                   flag_reset;           // ��λ��־
    UINT8                   onoff_ctrl;           // ң����ѹ��
    UINT32                  period_check_MX;      // �仯ң��������
    UINT32                  cnt_check_MX;
    UINT8                   signal_reset_out;       //信号复归
    UINT8                   ucCommTest;             //通讯测试
    UINT8                   ucWithQS;               //支持品质描述词

    OBJ_SG                  obj_section;
    UINT32                  max_section;

    FLOAT32                 dead_zone[MAX_DEAD_ZONE_NUM];
    FLOAT32                 zero_zone[MAX_DEAD_ZONE_NUM];
    //FLOAT32                 dz_abs[MAX_DEAD_ZONE_NUM];

    FLOAT32                 set_i_snd;
    FLOAT32                 set_u_snd;
    FLOAT32                 set_p_snd;

    INT8                    Dev_TYPE[32];     //�ն�����
    INT8                    Dev_ID[32];       //�ն�ID
    INT8                    Dev_OS[32];       //�ն˲���ϵͳ
    INT8                    Dev_MFR[32];      //�ն�������
    INT8                    Dev_Hard_Ver[32]; //�ն�Ӳ���汾
    INT8                    Dev_Soft_Ver[32]; //�ն������汾
    INT8                    Dev_Soft_CHK[32]; //�ն������汾У����
    INT8                    Dev_Ptl_Type[32]; //�ն˹�Լ����
    INT8                    Dev_Model[32];    //�ն˳����ͺ�
    INT8                    Dev_Mac_Addr[32]; //�ն�����MAC��ַ

    UINT8                   out_reset;
    UINT8                   bak_set_b;
    UINT16                  bak_set_us;
    FLOAT32                 bak_set_f;
    INT32                   bak_set_i;
    UINT32                  bak_set_ui;

    int                     set_type_60870;                 
    UINT32                  set_time_count;

    UINT8                   ctrl_sel_behavior;           //记录遥控选择行为
    time_t                  ctrl_sel_tv;                 //遙控选择时间
    UINT32                  ctrl_timeout;                //遥控超时时间
    UINT8                   gi_busy;
    UINT8                   gi_soe_data_sec;

    UINT8                   IOA_continue;                //信息体是否连续 【0: 信息体不连续 1: 信息体连续】
    UINT8                   ucClockSyncFini;             //时钟同步完成
    UINT8                   ucClockSyncExpired;          //时钟同步过期
    time_t                  ulClockSyncTimestamp;        //时间同步时间戳
    UINT16                  usClockSyncInterval;         //时间同步间隔(定值)
    UINT16                  usCAA;                       //公共地址
    UINT32                  soe_invalid_jtime;


    //IEC62351-5相关开始
    //add by zq
    UINT8                   enable_security_ex;                                         /**< 安全扩展 */
    UINT8                   userID;                                                     /**< 用户号 */
    char                    controlledName[64];                                         /**< 被控站用户名 */
    UINT8                   AR_mode_enable;                                             /**< 侵略认证模式开启 */
    UINT8                   HMAC_algo;                                                  /**< HMAC算法 */
    UINT8                   KWA_algo;                                                   /**< 密钥封装算法 */
    UINT8                   KCM;                                                        /**< 密钥变更方法 */
    UINT16                  auth_reply_timeout;                                         /**< 认证回复超时时间 AuthReplyTimeout*/
    UINT32                  session_key_update_timeout;                                 /**< 会话密钥更新超时时间 */ 
    UINT32                  session_key_validity_period;                                 /**< 会话密钥有效期 */   
    UINT8                   err_msg_enable;                                             /**< 错误消息使能 */       
    UINT8                   session_key_update_enable;                                  /**< 会话密钥变更间隔使能标志 */
    UINT8                   AuthChallengeDataLength;                                    /**< 挑战消息长度 */
    char                    Critical_ASDU[128];                                         /**< 关键ASDU,用逗号分割asduTypeID */
    UINT8                   segment_len;                                                /**< 最大分段长度 */
    UINT8                   max_session_status_count;                                   /**< 最大会话密钥状态计数 */
    FILE                    *fp;                                                        /**<日志 */
    
    //统计值
    UINT16                  unexpected_msg_threshold;                                   /**< 意外消息阈值 AuthStatUnexpectedMsgsThreshold*/
    UINT16                  auth_fail_threshold;                                        /**< 认证失败阈值 AuthStatAuthentFailThreshold*/
    UINT16                  reply_timeout_threshold;                                    /**< 回复超时阈值 AuthStatRepluTimeoutThreshold*/
    UINT16                  auth_fail_update_key_threshold;                             /**< 因身份验证失败更新会话密钥阈值 */
    UINT16                  total_snd_msg_threshold;                                    /**< 总的发送消息数阈值 AuthStatTotalMsgsSendThreshold*/
    UINT16                  total_rcv_msg_threshold;                                    /**< 总的接收消息数阈值 AuthStatTotalMsgsRecvdThreshold*/
    UINT16                  snd_key_asdu_threshold;                                     /**< 发送关键消息阈值 AuthStatCriticaMsgSendThreshold*/
    UINT16                  rcv_key_asdu_threshold;                                     /**< 接收关键消息阈值 AuthStatCriticaMsgRecvdThreshold*/
    UINT16                  discard_msg_threshold;                                      /**< 丢弃消息阈值 AuthStatDiscadedMsgsThreshold*/
    UINT16                  snd_err_msg_threshold;                                      /**< 发送错误消息阈值 AuthStatErrorMsgsSendThreshold*/
    UINT16                  rcv_err_msg_threshold;                                      /**< 接收错误消息阈值 AuthStatErrorMsgsRecvdThreshold*/
    UINT16                  auth_pass_threshold;                                        /**< 认证通过阈值 AuthStatSuccessAuthentThreshold*/
    UINT16                  update_session_key_threshold;                               /**< 会话密钥变更成功阈值 */
    UINT16                  update_fail_session_key_threshold;                          /**< 会话密钥变更失败阈值 AuthStatFaildSessionKeyChangersThreshold*/
    
    //安全统计信息体地址
    UINT16                  usIOA_unexpectedStatistic;                                        /**< 1901 意外消息统计信息体地址 */
    UINT16                  usIOA_authFailStatistic;                                          /**< 1902 认证失败统计信息体地址 */
    UINT16                  usIOA_replyTimeoutStatistic;                                      /**< 1903 应发超时统计信息体地址 */
    UINT16                  usIOA_authFailRekeyStatistic;                                     /**< 1904 认证失败更新密钥统计信息体地址 */
    UINT16                  usIOA_totalSendMsgStatistic;                                      /**< 1905 总的发送消息统计信息体地址 */
    UINT16                  usIOA_totalRecvMsgStatistic;                                      /**< 1906 总的接收消息统计信息体地址 */
    UINT16                  usIOA_SendCriticalMsgStatistic;                                   /**< 1907 发送关键消息统计信息体地址 */
    UINT16                  usIOA_RecvCriticalMsgStatistic;                                   /**< 1908 接收关键消息统计信息体地址 */
    UINT16                  usIOA_discardMsgStatistic;                                        /**< 1909 丢弃消息统计信息体地址 */
    UINT16                  usIOA_SendErrorMsgStatistic;                                      /**< 1910 发送错误消息统计信息体地址 */
    UINT16                  usIOA_RecvErrorMsgStatistic;                                      /**< 1911 接收错误消息统计信息体地址 */
    UINT16                  usIOA_authPassStatistic;                                          /**< 1912 认证通过统计信息体地址 */
    UINT16                  usIOA_sessionRekeyStatistic;                                      /**< 1913 会话密钥变更统计信息体地址 */
    UINT16                  usIOA_sessionRekeyFailStatistic;                                  /**< 1914 会话密钥变更失败统计信息体地址 */
    //IEC62351-5相关结束

} MOD_DATAMANAGE_60870;

typedef int (*PFUNC_SEND_ASDU_60870)(OBJ_ASDU_60870 *asdu,int idx);
typedef int (*PFUNC_RECV_ASDU_60870)(OBJ_ASDU_60870 *asdu,int idx);
typedef UINT8 (*PFUNC_GET_FLAG_LINK)(int idx);


typedef struct
{
    UINT16                  addr_device;                    /**< 公共地址 */
    UINT8                   flag_connect;                   /**< 连接标志 */
    UINT8                   flag_connect_gs;                
    STR_ASDU_60870          str_asdu;                       /**< ASDU应用层字段属性 */

    INT32                   idx_visitor;                    /**< 通道号 */
    UINT8                   flag_reset;                     /**< 复位标志 */
    time_t                  reset_timestamp;                /**< master发送复位命令时间，单位s */
    UINT8                   flag_call_all_init;             /**< 总召唤标志 */
    UINT8                   flag_update;                    /**< 更新标志 */
    UINT8                   flag_init;                      /**< 初始化标志 */
    OBJ_RW_SG_60870         obj_rw_sg;                      
    OBJ_CTRL_60870          obj_ctrl;                       /**< 控制对象 */
    OBJ_RW_FILE_60870       obj_rw_file;                    
    int                     pt_event;                       
    int                      pt_soe;                         /**< soe跟随指针 */
    int                     pt_mx_chg;                      /**< 遥测变换跟随指针 */
    UINT32                  cnt_update;                     /**< 当前时间戳,单位s */
    MOD_DATAMANAGE_60870    *p_data;                        /**< 数据管理对象实例 */
    QUEUE_ASDU_60870        queue_asdu;                     /**< 发送队列 */
    OBJ_ASDU_60870          asdu_recv;                      /**< 存放从链路层获取的ASDU */
    PFUNC_SEND_ASDU_60870   func_sendOneAsdu;               /**< 发送asdu到链路层接口 */
    PFUNC_RECV_ASDU_60870   func_recvOneAsdu;               /**< 从链路层获取asdu接口 */
    PFUNC_GET_FLAG_LINK     func_getLinkSta;                /**< 获取链路状态接口 */
    UINT8                   GI_revocation;                  /**< 总召唤撤销标志 */

    OBJ_DATA soe_s[NUM_OBJ_SOE_60870];      /**< 单点遥信缓冲区 */
    OBJ_DATA soe_d[NUM_OBJ_SOE_60870];      /**< 双点遥信缓冲区 */
    OBJ_SOE_D_DATA soe_invalid_d[NUM_OBJ_SOE_60870];
    OBJ_DATA mx_chg[NUM_OBJ_DATA_60870];

    int cnt_run;
    int num_soe_d;
    int num_soe_s;
    int num_chg_mx;
    UINT8 recv_gi;
    UINT8 st_changer;                  /**< 状态改变标志 */
    UINT8 origin_addr; //传输原因后的源地址,主要用于总召主站发送的源地址，总召回复报文要镜像

        //add by zq
    void *security_ex;      //安全扩展

} APP_60870;

#define  SIZE_RECV_BUFF_60870     2048
#define  MASK_RECV_BUFF_60870     0x7ff


typedef struct
{
    char                    buff[SIZE_RECV_BUFF_60870];
    int                     pt_in;
    int                     pt_out;
} RECV_BUFF_60870;

#define NUM_MOD_60870_TID    2
#define MOD_60870_LINK_TID   0
#define MOD_60870_APP_TID   1

//
//#define MX_UA  //A���ѹ
//#define MX_UA  //B���ѹ
//#define MX_UA  //C���ѹ
//#define MX_UA  //�����ѹ
//#define MX_UA  //�����ѹ
//#define MX_UA  //�����ѹ
//#define MX_UA  //A�����
//#define MX_UA  //B�����
//#define MX_UA  //C�����
//#define MX_UA  //�������
//#define MX_UA  //�������
//#define MX_UA  //�������
//#define MX_UA  //A���ѹ��λ
//#define MX_UA  //B���ѹ��λ
//#define MX_UA  //C���ѹ��λ
//#define MX_UA  //A�������λ
//#define MX_UA  //B�������λ
//#define MX_UA  //C�������λ
//#define MX_UA  //�й�����
//#define MX_UA  //�޹�����
//#define MX_UA  //���ڹ���
//#define MX_UA  //��������
//#define MX_UA  //Ƶ��


extern MOD_DATAMANAGE_60870 g_MOD_DATAMANAGE_60870;
extern MOD_DATAMANAGE_60870 * newModDataManage_60870(MOD_DATAMANAGE_60870 *dp,Component *Parent,const char *Name);
extern int initModDataManage_60870(MOD_DATAMANAGE_60870 *dp);
extern void * runModDataManage_60870(void * args);
extern void refreshData_60870();
extern UINT8 getResetCause_60870();
extern void  setResetCause_60870(UINT8 coi);
extern int pullAsduFromRecvQueue_60870(OBJ_ASDU_60870 *asdu,QUEUE_ASDU_60870 *queue);
extern void pushAsduToSendQueue_60870(OBJ_ASDU_60870 *asdu,QUEUE_ASDU_60870 *queue);
extern OBJ_ASDU_60870 responseAsduSimple_60870(UINT32 cot,OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send);
extern void procAsdu45_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_CTRL_60870 *ctrl,STR_ASDU_60870 *str);
extern void procAsdu46_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_CTRL_60870 *ctrl,STR_ASDU_60870 *str);

// extern void procAsdu100_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,UINT8 *flag_init,INT32 addr_dev,STR_ASDU_60870 *str);
extern void procAsdu100_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,UINT8 *flag_init,INT32 addr_dev,STR_ASDU_60870 *str);
extern void procAsdu101_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,INT32 addr_dev,STR_ASDU_60870 *str);
extern void procAsdu103_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str);
extern void procAsdu104_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str);
extern void procAsdu105_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str);
extern void procAsdu200_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str);
extern void procAsdu201_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str);
extern void procAsdu202_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,INT32 addr_dev,STR_ASDU_60870 *str);
extern void procAsdu203_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_RW_SG_60870 *rw_sg,STR_ASDU_60870 *str);
extern void procAsdu210_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_RW_FILE_60870 *file_trans,STR_ASDU_60870 *str);
extern void procAsdu211_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,UINT8 *flag_update,OBJ_RW_FILE_60870 *file_trans,STR_ASDU_60870 *str);
extern OBJ_ASDU_60870 makeAsdu1_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);

// extern OBJ_ASDU_60870 makeAsdu3_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);
extern OBJ_ASDU_60870 makeAsdu3_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);

extern OBJ_ASDU_60870 makeAsdu9_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);
extern OBJ_ASDU_60870 makeAsdu13_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);

// extern OBJ_ASDU_60870 makeAsdu31_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);
extern OBJ_ASDU_60870 makeAsdu31_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);

extern OBJ_ASDU_60870 makeAsdu30_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data);
extern OBJ_ASDU_60870 makeAsdu42_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,ONE_EVENT *event);
extern OBJ_ASDU_60870 makeAsdu70_60870(UINT32 common_addr,STR_ASDU_60870 *str,UINT8 coi);
extern void pushUINT32ToUINT8Buff(UINT32 val,UINT8 *buff,INT32 len);

extern int initLayerApp_60870(APP_60870 *dp,UINT16 addr_device,STR_ASDU_60870 *str,PFUNC_RECV_ASDU_60870 pfunc_recv,PFUNC_SEND_ASDU_60870 pfunc_send,PFUNC_GET_FLAG_LINK pfunc_get_link_sta,int idx);
extern void runLayerApp_60870(APP_60870 *dp);

extern void pushSoeTo60870(OBJ_DATA *soe,int num);
extern void pushEventTo60870(ONE_EVENT *event,int num);
//extern void pushEventChgSoeTo60870(ONE_EVENT *event,int num);
extern int countItemsInTbl_CFG(char *tbl_name);
#endif // _MOD_DATAMANAGE_60870_
