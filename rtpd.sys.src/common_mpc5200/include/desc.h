/* +--------------------------------------------------------------------------+
 * |   FILE  NAME             :  Signal.h                                     |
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
 * |   DATE OF FIRST RELEASE  :  2006/01/11                                   |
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
 * |       0.94      |     2006/01/11       | original is created.            |
 * +--------------------------------------------------------------------------+
 * |                 |                      |                                 |
 * |                 |                      |                                 |
 * |                 |                      |                                 |
 * +--------------------------------------------------------------------------+
 */
#ifndef __INCSIGNALH
#define __INCSIGNALH

#ifdef __cplusplus
extern "C" {
#endif

#include "database.h"

struct board_status
{
	unsigned char addr;
	unsigned char version_ok;
	unsigned char reserved[2];
	unsigned long type;
	unsigned long status;		// bit0: 1-exist 0-not exist, bit1: 1-optional,0-standard
	char desc[24];				// 板卡附加描述如电压等级
};

typedef struct
{
	char   board_num;
	struct board_status board[1];
}BOARDDESC;

struct board_info
{
	unsigned char addr;
	unsigned long type;
	unsigned long prog_version;
	unsigned long prog_time;
	unsigned long prog_chksum;
};

typedef struct
{
	char language_type;			// 第三种语言的类型 2-Russian 3-French 4-Spanish
	char main_version[16];		// 主版本号
	char sub_version[16];		// 子版本号
	char config_version[16];	// 配置文件的版本号
	char manager_no[16];		// 管理序号
	char area_id[16];			// 地区码
	char device_type[32];		// 装置类型
	char develop_no[16];		// 二次开发单号
	char prog_crc[16];			// 保护程序的CRC校验码
	char device_name[3][64];	// 装置名
	char instan_name[3][64];	// 厂站名
	char date[16];				// 程序形成时间
	char time[16];
	char hmi_version[16];		// 管理程序的版本
	char hmi_date[16];			// 管理程序的时间
	char hmi_time[16];			// 管理程序的时间
	char hmi_crc[16];			// 管理程序的校验码
	char ck_version[16];		// 测控程序
	char ck_sub_version[16];
	char ck_date[16];
	char ck_time[16];
	char ck_crc[16];
	char ck_manager_no[16];
	char io_version[16];		// 备用
	char io_sub_version[16];
	char io_date[16];
	char io_time[16];
	char io_crc[16];
	char io_manager_no[16];
	char uboot_ver[12];			// UBOOT版本
	char kernel_ver[24];		// 内核版本
	char filesys_ver[12];		// 文件系统版本
	char version_err_info[7][24];// 版本报错信息(最多显示7个)
	char run_dev_ver[48];		// 实际运行的DEV版本
	char backup_dev_ver[48];	// 电子盘备份的DEV版本
	char device_cid_crc[12];	// 装置级CID配置CRC
	char station_cid_crc[12];	// 全站级CID配置CRC
    char config_date[16];		// 配置文件的修改时间（根据马来工程需求新增）
    char config_time[16];
	char reserved[68];
	char num;
	struct board_info board[1];
}DEVICEDESC;

typedef struct other_ppc_desc
{
	DESCRIPTION	desc;
	LANGUAGE_NODE language;
	struct other_ppc_desc *next;
}OTHER_PPC_DESC;

extern DESCRIPTION   *getSignalDesc(char *name);	// 对于不存在的可选插件返回的format为0
extern BOARDDESC     *getBoardDesc();
extern DEVICEDESC    *getDeviceDesc();
extern LANGUAGE_NODE *getLanguageDesc(char *name);	// 返回language.txt的语言描述
extern char 		 *getLCDConfigDesc(char *name);	// 返回LCDConfig.txt的语言描述
extern char 		 *descDesc(DESCRIPTION *desc,int language_type); // 返回注册信号或参数的语言描述
extern int            optBoardNotExist(char *name);	// 1:是可选板卡并且不存在 0:其他
extern int 			  backupAndRecovery(MDISK_DISPLAY *mdisk_info,char subcmd,char *board,int num,char language); // 实现程序的备份和恢复的功能
extern unsigned long  htmTicksToMs(unsigned long start_htm_ticks,unsigned long end_htm_ticks);// 计时范围为913分钟
extern void 		  setVarIndex(char *var_name, Uint32 var_index);
extern void 		  setVarNum(Uint32 var_num);
extern ITEM          *getSignalItem(char *name);

#ifdef __cplusplus
}
#endif
#endif
