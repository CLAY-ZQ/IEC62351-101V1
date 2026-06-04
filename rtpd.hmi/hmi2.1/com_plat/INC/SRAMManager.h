
#ifndef _SRAMManager_H
#define _SRAMManager_H

#ifdef __cplusplus
extern "C" {
#endif

#include "enums.h"

#ifdef OMAP_CPU_TYPE
#ifdef DRA62X_CPU_TYPE
#define SRAM_SIZE              (768*1024)
#else
// OMAP-L138
#define SRAM_SIZE              (416*1024)   	// 总共512k,416k给ARM,64k给DSP,最后32k给RAMCONSOLE
#endif
#else
// MPC5200
#define SRAM_SIZE              (992*1024)   	// 原384k被nandflash文件系统占用,现在不用了,最后32k给RAMCONSOLE
#endif

#define UNFIRST_USED_FLAG       0x6816EB90
#define SRAM_FILE_NAME_LEN      15
#define SRAM_FILE_MAX_NUM       223
#define SDRAM_FILE_MAX_NUM      32

#define SRAM_FILE_BACKUP_DIR    "/home/ramfs_sram_backup/"

typedef struct
{
    char   file_name[SRAM_FILE_NAME_LEN+1];     // +'\0'长度
    Uint32 file_addr;
    Uint32 file_len;
    Uint8  nop[8];
} SRAM_FILE_HEADER;

typedef struct
{
	char   uboot[64];				// UBOOT传递IP,掩码,MAC地址信息
    Uint32 sram_unfirst_flag;       // 若非第一次使用,则为0x6816EB90
    Uint8  file_max_num;
    Uint8  file_used_num;           // SRAM中文件使用的个数
    Uint8  in_writing;       		// 是否SRAM正在执行写操作（若写操作正在进行，则屏敝其他读申请操作）
    Uint8  in_clearing;      		// 是否SRAM正在清除操作
    Uint32 sram_file_time_sum;      // PPC所有进程文件时间和
    Uint8  file_sdram_num;          // SDRAM中文件使用的个数
    Uint8  nop[19];
    SRAM_FILE_HEADER file_header[SRAM_FILE_MAX_NUM];
    SRAM_FILE_HEADER file_sdram[SDRAM_FILE_MAX_NUM];
} SRAM_CONTROL;                     // SRAM_CONTRL大小为 255*32+32 = 8192byte = 8Kbyte

extern SRAM_CONTROL *sram_ctrl;

extern int sramFileInit(void);
extern int sramFileCreate(char *file_name,int file_len);
extern void *sramFileGetContent(char *file_name);
extern int sramFileClear(char *file_name);
extern int sramFileDelete(void);
extern int sramFileAllInfo(void);
extern int sdramFileSize(void);
extern int sdramFileInit(Uint32 shmem_base_addr);
extern int sramFileCreateBackupDir(void);
extern int sramFileCreateBackup(char *file_name, Uint32 file_len, void * file_addr);
extern Uint32 sramFileGetBackupLen(char *file_name);
extern int sramFileGetBackup(char *file_name, Uint32 file_len, void * file_addr);
extern int sramFileClearBackupDir(void);

#ifdef __cplusplus
}
#endif

#endif /* _SRAMManager_H */
