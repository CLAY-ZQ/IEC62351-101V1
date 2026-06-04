#ifndef __INCHMICOMH
#define __INCHMICOMH

#ifdef __cplusplus
extern "C" {
#endif

#include "enums.h"

#define TRIP_INFO_MAX	300			// 相同故障报文序号下最多的动作条目数
#define FAULT_INFO_MAX	256			// 相同故障报文序号下最多的故障信息个数
#define TELEMETER_TEST_MAX	4096	// 遥测置数个数

// 装置类型 device_type_id 宏定义
#define DTI_COMMON      0           // 任意类型（缺省值）
#define DTI_HV_LINE     1           // 高压线路保护
#define DTI_HV_BUS      2           // 高压母线保护
#define DTI_HV_TRANS    3           // 高压变压器保护
#define DTI_GENTRANS    4           // 发变组保护
#define DTI_PSCS        5           // 稳控及备自投装置
#define DTI_RECORDER    6           // 录波器装置
#define DTI_PMU         7           // PMU装置
#define DTI_MONITOR		8           // 在线检测装置
#define DTI_PCS9600     9           // 低压保护
#define DTI_PCS9700    10           // 测控装置

// 故障信息解析调用标志 FAULT_INFO_PARSE_FLAG
#define FIPF_COMMON     0           // 通用
#define FIPF_LCD_MAIN   1           // 主画面显示调用
#define FIPF_IEC103     2           // IEC103通讯调用

/*********************************************************************/
// HDR文件信息提取
typedef struct
{
	char time[16];
	char name[1024];
	char phase[16];
	char value[16];
	int  idx;
}TRIP_ITEM;

typedef struct
{
	int  item_num;
    int  max_num;                // 相同故障报文序号下最多的动作条目数 300
	int  ref_num;                // 引用表里条目个数 refer_table->num
	char fault_start_time[32];
	TRIP_ITEM items[1];
}HDR_TRIPINFO;

typedef struct
{
	char name[80];
	char value[128];
    char format[16];
    char uint[32];
	int  ref_index;
	char valid_flag;
	char reserverd;
}FAULT_ITEM;

typedef struct
{
	int  item_num;
	int  max_num;                // 引用表里条目个数 refer_table->num
	FAULT_ITEM items[1];
}HDR_FAULTINFO;

typedef struct
{
    char name[80];
    char value[128];
    int  ref_index;
    char valid_flag;
    char reserverd;
}PRETRIG_INFO_ITEM;

typedef struct
{
    int  item_num;
    int  max_num;                // 引用表里条目个数 refer_table->num
    PRETRIG_INFO_ITEM items[1];
}HDR_PRETRIG_INFO;

/*********************************************************************/
#define  FILES_CLASS_MAX	  64	    // 最多存储64类文件信息

// 通用文件类的管理信息定义
typedef struct
{
    Uint16  class_num;	                // 文件类别数量
    Uint16  reserved[15];
} FILES_CLASS_HEADER;

typedef struct                          // 总长度128个字节
{
    char    flash_file_path[64];		// 记录文件的存储路径
    char    flash_file_postfix[8][4];   // 需上送记录文件的后缀,最多8个
    char    shmem_file_name[16];        // 内存共享文件名称,最多16个字节
    Uint16  spon_filelist:1;            // 主动上送文件列表标志
    Uint16  parse_faultinfo:1;	        // 故障信息解析标志
    Uint16  reserved[15];				// 保留
}FILES_CLASS_CONTENT;

typedef struct
{
    FILES_CLASS_HEADER    header;
    FILES_CLASS_CONTENT   content[FILES_CLASS_MAX];
} FILES_CLASS_DAT;

// 通用存储文件的管理信息定义
typedef struct
{
    Uint16  file_addr;           		// 当前文件写入指针
    Uint16  file_num;            		// 已存储的文件个数
    Uint16  file_max;            		// 最大可存储的文件个数
    Uint16  file_no;             		// 当前文件编号, 0~65535循环
    Uint8   reserved[8];         		// 保留
    Uint8   private_header[16];  		// 私有数据
} COMMON_FILE_HEADER;

typedef struct
{
    char    file_name[64];	     		// 文件名称（格式为“/path/name.”）
    Uint32  file_time_s;	     		// 文件形成时间的UTC秒值
    Uint16  file_time_ms;        		// 文件形成时间的毫秒值
    Uint16  file_no;             		// 文件编号
    Uint8   reserved[4];         		// 保留
    Uint8   private_info[4];     		// 私有数据
}COMMON_FILE_INFO;

typedef struct
{
    COMMON_FILE_HEADER header;
    COMMON_FILE_INFO info[1];
}COMMON_FILE_CTRL;

/*********************************************************************/

extern int faultInfoFromHDR(char *file_name, HDR_TRIPINFO *trip_info, HDR_FAULTINFO *fault_info, DESCRIPTION **trip_description, DESCRIPTION **fault_description, char lang_type, char device_type_id, int parse_flag);
extern int pretrigInfoFromHDR(char *file_name, HDR_PRETRIG_INFO *pretrig_info, DESCRIPTION **pretrig_info_description, char lang_type);

#ifdef __cplusplus
}
#endif
#endif
