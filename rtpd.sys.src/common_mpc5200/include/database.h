/* +--------------------------------------------------------------------------+
 * |   FILE  NAME             :  DataBase.h                                   |
 * |                                                                          |
 * |   PRINCIPAL AUTHOR       :  UAPC Group ,Nari                             |
 * |                                                                          |
 * |   SUBSYSTEM NAME         :  UAPC                                         |
 * |                                                                          |
 * |   MODULE NAME            :  Master part of board communication           |
 * |                                                                          |
 * |   LANGUAGE               :  C                                            |
 * |                                                                          |
 * |   TARGET ENVIRONMENT     :  ANY                                          |
 * |                                                                          |
 * |   DATE OF FIRST RELEASE  :  2005/12/19                                   |
 * |                                                                          |
 * |   DESCRIPTION            :  general structure, macro and constant        |
 * |                             definitions                                  |
 * |                                                                          |
 * +--------------------------------------------------------------------------+
 *
 *     CHANGE RECORD :
 * +--------------------------------------------------------------------------+
 * |   VERSION       |        DATE          |         DESCRIPTION OF          |
 * |                 |                      |             CHANGE              |
 * +-----------------|----------------------|---------------------------------+
 * |       0.94      |     2005/12/19       | original is created.            |
 * +--------------------------------------------------------------------------+
 * |                 |                      |                                 |
 * |                 |                      |                                 |
 * |                 |                      |                                 |
 * +--------------------------------------------------------------------------+
 */
#ifndef __INC_DATABASE_H
#define __INC_DATABASE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "enums.h"

#define SECTION_NUM 	30		// 定值区个数
#define MAX_GROUP_NUM	120		// 定值组个数
#define MAX_MACRO_NUM 	10240	// 宏参数个数
#define MAX_BOARD_NUM	64		// 机箱插件个数
#define MAX_STRUCT_SIZE	4096	// 数据块的最大长度
#define MAX_WEB_NUM		4		// 最大客户端连接数
#define MAX_LOCAL_BUF1	(640<<2)// 录波前点数533*4ms
#define MAX_LOCAL_BUF2	0x4000 	// 测控本地变量缓存,用于遥测打时标
#define HTM_TICKS_SHIFT	8		// 每个HTMTICK对应的时间单位(50ns << 8)

// OMAP用于变量交换的共享内存
#ifdef DRA62X_CPU_TYPE
//#define HTM_BUF_LEN     0x10000000
//#define HTM_BUF_ADDR    0xB0000000
//#define OMAP_SHARE_LEN  0x00A00000	// NR1110,4108
//#define OMAP_SHARE_ADDR 0xAF600000

//zynq
#define HTM_BUF_LEN     (0x02000000 - 0x00080000)
#define HTM_BUF_ADDR    0x0A040000
#define OMAP_SHARE_LEN  0x00A00000
#define OMAP_SHARE_ADDR 0x0C000000

#else
#define OMAP_SHARE_LEN  0x00A00000	// NR4106
#define OMAP_SHARE_ADDR 0xC7600000
#endif

#ifndef NAME_STRING_LEN
#define NAME_STRING_LEN 50			// 字符串的最大长度
#endif
#define DEVSHMEM "/dev/shm/shmem"	// 信号描述共享内存
#define DEVSHVAR "/dev/shm/shvar"	// 变量交换共享内存
#define DEVOMAP  "/dev/mem"			// OMAP变量交换共享内存

typedef struct
{
    char     desc_cn_is_expression:1;
    char     desc_en_is_expression:1;
    char     desc_ot_is_expression:1;
    char     show_is_expression:1;
    char     have_min:1;
    char     min_is_expression:1;
    char     have_max:1;
    char     max_is_expression:1;
    char     norm_is_expression:1;
    char     prm_is_expression:1;
    char     value_is_expression:1;
    char     value_is_macro_expression:1;
    char     value_is_calculated:1;
    char	 primary_and_secondary:1;
    char     *desc_cn_expression;
    char     *desc_en_expression;
    char     *desc_ot_expression;
    char     *show_attr_expression;
    char     *min_expression[2];
    char     *max_expression[2];
    char     *norm_expression[2];
    char     *prm_expression[2];
    char     *value_expression[2];
    char     *v_expression;

}ATTRIBUTE;

typedef struct
{
	char   name[NAME_STRING_LEN];
	Uint8  type:4;
	Uint8  level:3;
	Uint8  setted:1;			// 定值表示是否设置,输入表示是否拉线
	Uint8  ref_type:1;			// 引用表类型
	Uint8  is_unsigned:1;    	// 0:signed 1:unsigned
    Uint8  ref_opt:1;        	// 引用表或参数是否可选
    Uint8  with_default:1;   	// 参数是否有默认值
    Uint8  is_dps:1;    		// 0:普通信号 1:双点信号
    Uint8  is_time_scale:1;		// 0:普通信号 1:遥测打时标
    Uint8  comm_priority:1;		// 0:自动分配 1:CAN交换优先
    Uint8  with_constant:1;   	// 常数标志
    Uint16 struct_size;			// 数据块大小
    Uint8  list_num;			// 枚举的个数
    Uint8  show_attr;			// 显示控制字
    char   format[8];			// 显示格式
	char   unit[8];				// 显示单位
	union
	{
		struct
		{
			float norm;
			float prm;
			float max;
			float min;
			float default_value;
		}d_float;
		struct
		{
			char value[20];
		}d_string;
		char type_name[20];
	}config;
	Uint16 list_no;				// 在list_db'items中的索引
	Uint16 language_no;			// 在language_db'items中的索引
}DESCRIPTION;

typedef struct
{
	Uint8  board;
	Uint8  pid;
	Uint8  grp;					// 参数在定值组中的位置 组号
    Uint8  bit;					// 位串类型 低6位表示偏移 高2位表示类型
	Uint16 inf;					// 参数在定值组中的位置 组内条目号
	Uint16 shmem_var_no;		// 变量在共享内存中的位置
	Uint32 parent_addr;
	Uint32 addr;
    DESCRIPTION desc;
}ITEM;

typedef struct
{
	int	max_num;
	int	item_num;
	int item_size;
	int index_size;
	int type;
    int reserved;
	ITEM item[1];
}DATA;

typedef struct
{
	long long index;  			// bit(8) + board(8) + pid(8) + addr(32)
	int	item_no;
	int reserved;
}INDEX_NODE;

typedef struct
{
	int	max_num;
	int	item_num;
	int item_size;
	int index_size;
	int type;
	int reserved;
	INDEX_NODE items[1];
}INDEX;

typedef struct
{
	long long index;			// hash(name)
	int item_no;
	int reserved;
}MAP_NODE;

typedef struct
{
    int max_num;
    int item_num;
    int item_size;
    int index_size;
    int type;
    int reserved;
    MAP_NODE items[1];
}MAP;

typedef struct
{
    DATA  *data_p;
    INDEX *index_p;
    MAP   *map_p;
}DATABASE;

typedef struct
{
	char str_list_value[3][NAME_STRING_LEN];
}LIST_ITEM;

typedef struct
{
	int max_num;
	int item_num;
	LIST_ITEM items[1];
}SH_LIST;

typedef struct
{
	int data_item_no;			// 在parameter_db'items中的索引
	Uint8 need_confirm;			// 配置文件有改动,定值需要确认
	Uint8 primary_and_secondary;// 一二次值标志
	Uint8 reserved[2];
	double value[SECTION_NUM];
}VALUE_NODE;

typedef struct
{
	int max_num;
	int item_num;
	VALUE_NODE items[1];
}SH_VALUE;

typedef struct
{
	char desc[3][NAME_STRING_LEN];
}LANGUAGE_NODE;

typedef struct
{
	int max_num;
	int item_num;
	LANGUAGE_NODE items[1];
}SH_LANGUAGE;

typedef struct
{
	int current_section;		// between 1 and SECTION_NUM
	int	group_num;
	struct group				// 不按目录显示时group_name[1]为"xxxx"
	{
		char  group_name[2][NAME_STRING_LEN];
		char  desc[3][NAME_STRING_LEN];
		int   group_item_num;	// 定值组内条目数
		Uint8 multi_set;		// BIT0:多区,BIT2:允许远方修改,BIT7:工程配置
		Uint8 section_num;		// 定值区个数
		Uint8 show_flag;		// 定值组是否显示标志
		Uint8 desc_change_flag;	// 定值组的描述有变化
	}group[MAX_GROUP_NUM];
}SETTINGRPS;

typedef struct
{
	Uint32 		  base_addr;
	DATABASE 	  out_db;		// 输出数据库
	DATABASE 	  para_db;		// 参数数据库
	SH_LIST      *list_buf;		// 枚举数据库
	SH_VALUE     *value_buf;	// 定值值
	SH_LANGUAGE  *language_buf;	// 多语言
	MAP			 *language_map;
	SETTINGRPS    group_buf;	// 定值组
	char	 	  buf[1];
}SH_MEMORY;

typedef struct
{
	Uint16 htm_addr;			// 变量在HTM总线上的地址
	Uint8  offset;				// 变量在HTMWORD上的位偏移
	Uint8  task_rd;				// 任务中周期读取的标志
}U_HTM;

typedef struct
{
	Uint16 grp_addr:11;			// HTM分时传输的组号地址
	Uint16 grp_no:5;			// HTM分时传输的组号
	Uint16 htm_addr:10;			// 变量在HTM总线上的地址
	Uint16 offset:5;			// 变量在HTMWORD上的位偏移
	Uint16 task_rd:1;			// 任务中周期读取的标志
}U_NRT;

typedef struct
{
	Uint8  board;				// 板卡号
	Uint8  grp;  				// 组号
	Uint8  inf;  				// 组内序号
}U_CAN;

typedef struct
{
	Uint8  comm_way;  			// 通信方式：HTM0、HTM1、CAN0、CAN1、LOCAL、FIFO、HTM_NRT
	Uint8  type;  				// 0:SOE 1:BIT 2:BYTE 3:SHORT 4:LONG 5:FLOAT 14:STRUCT_TYPE
	Uint16 size:12;  			// 数据类型长度
	Uint16 pid:4;				// 输出变量的pid
	union
	{
		U_HTM  u_htm;
		U_NRT  u_nrt;
		U_CAN  u_can;
		Uint32 local_addr;
	}addr;
}IN_COMM;

typedef union
{
	Uint8   c_value;
	Uint16  i_value;
	Uint32  l_value;			// 结构体:主CPU表示相对地址,从CPU表示绝对地址
	float   f_value;
}IN_VALUE;

typedef struct
{
	IN_VALUE value;
	IN_COMM  comm_info;
	Uint32   utc_s; 			// unit is s
	Uint16   fract_s:10;		// unit is ms
	Uint16   utc_100us:4;		// unit is 0.1ms
	Uint16   utc_leap_s:1;		// 闰秒标志
	Uint16   resv:1;
  	Uint16   q_value_no;		// 信号品质在共享内存SH_VAR中SIGNAL_VALUE items[]的序号
}SIGNAL_VALUE;

typedef struct
{
	char used[MAX_WEB_NUM];						// 连接使用标志
	char reserved[16];
	char server_fifo_name[32];					// web服务器fifo管道名
	char client_fifo_name[MAX_WEB_NUM][32];		// web客户端fifo管道名
	char update_buf[MAX_WEB_NUM][50*1024];		// web客户端接收数据区
}WEB_HMI;

typedef struct
{
	Uint8   slave_exit;
	Uint8   setting_reboot;						// 整定定值重启标志
	Uint8   setting_out_of_range;
	Uint8   board_config_error;
	Uint8   remote_lcd_pid;
	Uint8   out_of_range_grp;					// 第一个定值超范围的位置
	Uint16  out_of_range_inf;
	Uint16  master_run_cnt;
	Uint8	master_run_status;					// 监视master的运行状态
	Uint8	master_wait_status;
	Uint32	htm0_start_addr;					// OMAPHTM0缓存起始地址
	Uint32	htm1_start_addr;					// OMAPHTM1缓存起始地址
	Uint32	local_s;							// OMAPARM传递给OMAPDSP用于对时
	Uint32	local_us;
	Uint32	htm0_write_ptr;						// OMAPHTM0 DSP写BUF的的指针
	Uint32	htm1_write_ptr;						// OMAPHTM1 DSP写BUF的的指针
	Uint8	setting_error;
	Uint8	setting_error_grp;					// 第一个定值校验出错的位置
	Uint16  setting_error_inf;
	Uint8	setting_need_confirm;				// 定值项发生变化需要确认
	Uint8	version_error;
	Uint16	resv16;
	Uint8	board_status_config[MAX_BOARD_NUM];	// 板卡BIT(7-4):状态,BIT(3-0):配置;0:--,1:(--),2:x,3:v,4:(v)
	Uint8	sync_leap_utc_flag;                 // 00-无 01-本分钟有正闰秒 10-无 11-本分钟有负闰秒 @20151026
	Uint8	current_leap_utc_flag;              // 当前秒是正闰秒
	Uint8	current_neg_leap_utc_flag;          // 当前秒是负闰秒
	Uint8	resv2;
	Uint32  ms_cnt;
	char    reserved[166];
}SH_MSG;

typedef struct
{
	WEB_HMI		 web_buf;						// 用于网页浏览的功能
	SH_MSG		 msg_buf;						// 用于内部通信
	Uint32		 q_item_num;					// 品质的个数
	Uint32		 local_buf_start_addr;			// 本地变量缓存起始地址
	Uint16		 local_buf_num;					// 本地变量缓存个数
	Uint16		 local_buf_write_ptr;			// 本地变量写指针
	Uint8		 omap_dsp_pid;
	Uint8	     resv;
	Uint16		 local_buf_rd_ptr;				// 本地变量读指针
	char		 reserved[780];
	Uint32		 struct_num;
	char		 struct_buf[MAX_STRUCT_SIZE];	// 共享内存结构体分配空间
	Uint32   	 item_num;
	SIGNAL_VALUE items[1];						// 共享内存变量交换空间
}SH_VAR;

typedef struct
{
	Uint32 first_restart_time;					// 装置第一次重启的时间
	Uint32 last_restart_time;					// 装置上次重启的时间
	Uint32 last_sync_ok_time;					// 装置上次对时成功的时间
	Uint32 total_restart_cnt;					// 程序升级后装置重启的次数
	Uint32 total_sync_cnt;						// 程序升级后对时事件的个数
	Uint8  rpt_addr;							// 最新报告的地址
	Uint8  rpt_gate;							// 最新报告的个数
	Uint8  reserved[2];
	char   rpt_item[10][80];					// 只保留最近10次对时事件的记录
}RUN_DIAGNOSE;

typedef struct
{
	Uint8  board_addr;							// 板卡地址
	Uint8  block_no;							// 功能块号
	Uint16 fcda_no;								// FCDA序号
	Uint16 value_db_item_no;					// 信号值索引
	Uint16 desc_db_item_no;						// 信号描述索引
	char   ref_name[64];						// 路径引用名
	char   desc_from_cid[100];					// 来自CID文件的描述
	char   data_type[16];						// 来自goose文本的数据类型
}GOOSE_ITEM;

typedef struct
{
	int item_num;
	GOOSE_ITEM items[1];
}GOOSE_OUT;

typedef struct
{
#if defined(OMAP_CPU_TYPE) && !defined(DRA62X_CPU_TYPE)
	Uint16 current_htm0_ptr;					// 用于HTM0和HTM1写指针同步
	Uint16 status_reg;
#else
	Uint32 current_htm0_ptr;					// 用于HTM0和HTM1写指针同步
	Uint32 status_reg;
#endif
	Uint32 current_period_time_val;				// 50ns为1个计数单位
	Uint32 data[1];								// 数据帧
}HTM_DATA_FRAME;

struct HtmBuf
{
	Uint32 write_ptr;							// 缓冲区写指针
	Uint32 max_frame_num;  						// 缓冲区帧的长度
	Uint32 frame_size;      					// 数据帧的大小
#if defined(OMAP_CPU_TYPE) && !defined(DRA62X_CPU_TYPE)
	char   frame[4];							// 缓冲区的起始地址
#else
	char  *frame;								// 缓冲区的起始地址
#endif
};

typedef struct
{
	Uint32 index;								// 变量索引
	Uint32 utc_s;								// 当前秒
	Uint16 utc_ms;								// 当前毫秒
	Uint8  type;								// 0-变化上送 1-周期上送 2-同步标志
	Uint8  reserved;
	Uint32 value;								// 变量值
}LOCAL_BUF_FRAME;

typedef struct
{
	char header[16];
	char version[12];
	char date[12];
	char time[12];
	char tail[16];
}VERSION_INFO;

typedef struct
{
	char program_cmp_ok;						// 程序比较成功
	char configs_cmp_ok;						// 配置文件比较成功
	char setting_cmp_ok;						// 定值文件比较成功
	char program_backup_ok;						// 程序备份成功
	char configs_backup_ok;						// 配置备份成功
	char setting_backup_ok;						// 定值备份成功
	char default_7z_ok;							// 电子盘备份的固件有效
	char reserved;
	char error_info[100];						// 操作失败的原因
}MDISK_DISPLAY;

extern DATABASE      *signal_in_db;
extern DATABASE      *signal_out_db;
extern DATABASE      *parameter_db;
extern SH_LIST       *list_db;
extern SH_VALUE      *value_db;
extern SH_LANGUAGE   *language_db;
extern MAP			 *language_map;
extern SETTINGRPS    *group_db;
extern SH_MSG        *msg_db;
extern SH_VAR        *var_db;
extern struct HtmBuf *htm0_buf,*htm1_buf;
extern VERSION_INFO   version_info;
extern MDISK_DISPLAY  mdisk_display_info;		// 电子盘校验和备份的操作信息

extern ITEM *insertItem(DATABASE *dp,int board,char pid,unsigned long parent_addr,unsigned long addr,char*description);
extern ITEM *searchItemWithName(DATABASE *dp,char *name);
extern LANGUAGE_NODE *getLanguageNode(char *name,int file_type,char *desc_ot);
extern void *creatSharedMemory(char *shmem_name,int shmem_size,int shmat_flag);
extern void *creatOmapMemory(int shmem_size);
extern int initSharedMemory();
extern int newDataBase(DATABASE *dp,int max_num);

#ifdef __cplusplus
}
#endif

#endif  //__INC_DATABASE_H
