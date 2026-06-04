
/********************************************************************************
* FileName:                    SRAMManager.c
*
* Hardware:                    NR1101-3
*                              
* Description:                 SRAM管理子程序
*                              
* Author:                      ZhangHongbo, Nari-Relays
*                              
* History:                     Created at 2006.10.01
*                              
* Version:                     1.0
*
* Rev History:  
*       <Author>        <Data>        <Version>        <Description>
*     ZhangHongbo      2006/10/01       1.00             Created
*     XuDongFang       2010/08/13       2.00   for both SRAM and SDRAM shared memory manager
*********************************************************************************/

//================================================================================
// 本文件使用的头文件
//================================================================================
// 库头文件
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>

// 自定义头文件
#include "SRAMManager.h"
#include "database.h"

//================================================================================
// 本文件定义的与外部的接口变量
//================================================================================
SRAM_CONTROL *sram_ctrl=NULL;

//================================================================================
// 函数实现
//================================================================================
//--------------------------------------------------------------------------------
//   Function: sramFileInit
//      Input: void
//     Output: void
//     Return: int : 函数执行情况
//Description: Wave元件构造函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int sramFileInit(void)
{
    int sram_fd;

    // 建立SRAM内存映射
    sram_fd = open("/dev/sram",O_RDWR);
    if(sram_fd < 0) 
    {
        printf("sramFileInit ERROR : open /dev/sram failed!\n");
        return -1;
    }

    printf("sramFileInit : mmap size=%d\n",mcpu_sram_size);

    // 将SRAM映射到内存,返回内存映射后的指针
    sram_ctrl = (SRAM_CONTROL *)mmap(NULL,mcpu_sram_size,PROT_READ|PROT_WRITE,MAP_SHARED,sram_fd,0);
    
    if(sram_ctrl == (void *)-1)
    {
        printf("sramFileInit ERROR : mmap fd=%d failed!\n",sram_fd);
        close(sram_fd);
        return -1;
    }
    else
    {
        printf("sramFileInit mmap ptr : 0x%x\n",(unsigned int)sram_ctrl);
    }
    
    
    return 0;
}

// 为SDRAM共享的文件分配起始地址
int sdramFileInit(Uint32 shmem_base_addr)
{
    int i;
    
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return -1;
    }
    
    for(i=0; i<sram_ctrl->file_sdram_num; i++)
	{
		sram_ctrl->file_sdram[i].file_addr=shmem_base_addr;
		shmem_base_addr += sram_ctrl->file_sdram[i].file_len;
	}
	return 0;
}

// SDRAM共享的文件总共需要占用的空间
int sdramFileSize()
{
	int i,total_len=0;
    
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return 0;
    }
    
    for(i=0; i<sram_ctrl->file_sdram_num; i++)
	{
		total_len += sram_ctrl->file_sdram[i].file_len;
	}
	return total_len;
}

//--------------------------------------------------------------------------------
//   Function: sramFileCreate
//      Input: char *file_name : 文件名称
//             int file_len : 文件大小
//     Output: void
//     Return: int : 函数执行情况(-1:失败; 0:文件已存在,且分配长度不变; 1:文件创建成功; 2:在SDRAM的共享内存中进行分配; 3:文件已存在,且分配长度改变; )
//Description: 为SRAM分配空间,在new阶段调用
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-06 16:30      部分掉电不丢失数据存储在nand中,并映射至sdram
//--------------------------------------------------------------------------------
int sramFileCreate(char *file_name, int file_len)
{
    int i,j,delta_len;
    int lv_header_len;
    
    // 本进程第一次调用
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return -1;
    }
    
    // SRAM第一次分配空间
    if((sram_ctrl->sram_unfirst_flag != UNFIRST_USED_FLAG) || (sram_ctrl->file_max_num != SRAM_FILE_MAX_NUM))
    {
        memset(sram_ctrl,0,sizeof(SRAM_CONTROL));
        sram_ctrl->sram_unfirst_flag = UNFIRST_USED_FLAG;
        sram_ctrl->file_max_num = SRAM_FILE_MAX_NUM;
		strcpy(sram_ctrl->uboot,"UAPCIPSET");
		sram_ctrl->uboot[10]=0xB4;
		sram_ctrl->uboot[11]=0x4C;
		sram_ctrl->uboot[12]=0xC2;
    }
    
    // 检查文件名长度
    if(strlen(file_name) > SRAM_FILE_NAME_LEN)
    {
        printf("sramFileCreate %s ERROR : file name too long!\n",file_name);
        return -1;
    }
    
    // 检查文件长度
    if(file_len <= 0)
    {
        printf("sramFileCreate %s ERROR : file length = %d!\n",file_name,file_len);
        return -1;
    }
    
    // 分配文件长度4字节对齐
    if(file_len & 0x03)
    {
        file_len >>= 2;
        file_len <<= 2;
        file_len += 4;
    }
    
    // 判断是否在SDRAM的共享内存中进行分配
    lv_header_len = strlen(file_name);
    if ((lv_header_len > 1) && ('.' == file_name[lv_header_len - 2]) && ('f' == file_name[lv_header_len - 1]))
    {
    	for(i=0; i<sram_ctrl->file_sdram_num; i++)
    	{
    		if(strcmp(sram_ctrl->file_sdram[i].file_name,file_name) == 0) break;
    	}
    	if(i >= SDRAM_FILE_MAX_NUM)
    	{
    		printf("sramFileCreate %s ERROR : sdram file num overflow!\n",file_name);
    		return -1;
    	}
		sram_ctrl->file_sdram[i].file_len=file_len;
		//sram_ctrl->file_sdram[i].file_addr=0;		// 由master计算，无需赋值，防止kill slave重启后动作报告异常
		if(i == sram_ctrl->file_sdram_num)
		{
			strcpy(sram_ctrl->file_sdram[i].file_name,file_name);
			sram_ctrl->file_sdram_num++;
		}
		return 2;
    }
    
    // 文件是否已经存在
    for(i=0; i<sram_ctrl->file_used_num; i++)
    {
        if(strcmp(sram_ctrl->file_header[i].file_name,file_name) == 0)
        {
            delta_len = file_len - sram_ctrl->file_header[i].file_len;
            // 分配长度未发生变化
            if(delta_len == 0) 
            {
//              printf("@@@@@@ SRAM file %s already exist\n",file_name);
                return 0;
            }
            // 分配长度缩短,把原有其他文件向前移
            if(delta_len < 0)
            {
                for(j=i+1; j<sram_ctrl->file_used_num; j++)
                {
                    memmove((void *)((Uint32)sram_ctrl+sram_ctrl->file_header[j].file_addr+delta_len),
                            (void *)((Uint32)sram_ctrl+sram_ctrl->file_header[j].file_addr),
                            sram_ctrl->file_header[j].file_len);
                    sram_ctrl->file_header[j].file_addr += delta_len;
                }
            }
            // 分配长度加长,把原有其他文件向后移
            else
            {
                j = sram_ctrl->file_used_num-1;
                if(sram_ctrl->file_header[j].file_addr + sram_ctrl->file_header[j].file_len + delta_len > mcpu_sram_size)
                {
                    printf("sramFileCreate %s ERROR : sram file size overflow!\n",file_name);
                    return -1;
                }
                for( ; j>i; j--)
                {
                    memmove((void *)((Uint32)sram_ctrl+sram_ctrl->file_header[j].file_addr+delta_len),
                            (void *)((Uint32)sram_ctrl+sram_ctrl->file_header[j].file_addr),
                            sram_ctrl->file_header[j].file_len);
                    sram_ctrl->file_header[j].file_addr += delta_len;
                }
            }
            sram_ctrl->file_header[i].file_len = file_len;
            memset((void *)((Uint32)sram_ctrl+sram_ctrl->file_header[i].file_addr),0,file_len);
            return 3;
        }
    }
    
    // 原来未有的文件,准备分配SRAM内存
    // 文件个数超出限制
    if(sram_ctrl->file_used_num >= sram_ctrl->file_max_num)
    {
        printf("sramFileCreate %s ERROR : sram file num overflow!\n",file_name);
        sramFileAllInfo();
        return -1;
    }
    
    // 相对于SRAM开始地址的偏移
    if(sram_ctrl->file_used_num == 0)
        sram_ctrl->file_header[sram_ctrl->file_used_num].file_addr = sizeof(SRAM_CONTROL);
    else
        sram_ctrl->file_header[sram_ctrl->file_used_num].file_addr = sram_ctrl->file_header[sram_ctrl->file_used_num-1].file_addr 
                                                                    +sram_ctrl->file_header[sram_ctrl->file_used_num-1].file_len;
    // 存储空间不够了
    if(sram_ctrl->file_header[sram_ctrl->file_used_num].file_addr + file_len > mcpu_sram_size)
    {
        printf("sramFileCreate %s ERROR : sram size over flow,file_len=%d!\n",file_name,file_len);
        sramFileAllInfo();
        return -1;
    }
    
    strcpy(sram_ctrl->file_header[sram_ctrl->file_used_num].file_name,file_name);
    sram_ctrl->file_header[sram_ctrl->file_used_num].file_len = file_len;
    memset((void *)((Uint32)sram_ctrl+sram_ctrl->file_header[sram_ctrl->file_used_num].file_addr),0,file_len);
    sram_ctrl->file_used_num++;
    return 1;
}

//************************************
// Method:    sramFileCreateBackupDir
// FullName:  sramFileCreateBackupDir
// Access:    public 
// Returns:   int
// Qualifier: 创建备份缓存
// Parameter: void
//************************************
int sramFileCreateBackupDir(void)
{
    char local_buf[64];

    if (mkdir(SRAM_FILE_BACKUP_DIR, S_IREAD|S_IWRITE|S_IRGRP|S_IROTH)<0)
    {
        if (errno != EEXIST)
        {
            perror("mkdir RAMFS_SEND_DIR_SIP failed\n");
            return -1;
        }
    }

    //挂载ramfs，限制最大大小为1M
    sprintf(local_buf, "mount tmpfs %s -t tmpfs -o size=2m", SRAM_FILE_BACKUP_DIR);
    system(local_buf);

    return 1;
}

//************************************
// Method:    sramFileCreateBackup
// FullName:  sramFileCreateBackup
// Access:    public 
// Returns:   int
// Qualifier: 备份文件 by houxd
// Parameter: char * file_name
// Parameter: Uint32 file_len
// Parameter: void * file_addr
//************************************
int sramFileCreateBackup(char *file_name, Uint32 file_len, void * file_addr)
{
    FILE *fp;
    char local_buf[128];

    sprintf(local_buf, "%s%s", SRAM_FILE_BACKUP_DIR, file_name);

    fp = fopen(local_buf,"w+");
    if(fp == NULL)
    {
        perror("open failed in creat file");
        return -1;
    }

    fwrite((void *)&file_len,sizeof(Uint32),1,fp);
    fwrite(file_addr,1,file_len,fp);

    fclose(fp);
    return 1;
}

//************************************
// Method:    sramFileGetBackupLen
// FullName:  sramFileGetBackupLen
// Access:    public 
// Returns:   Uint32
// Qualifier: 获取备份文件长度 by houxd
// Parameter: char * file_name
//************************************
Uint32 sramFileGetBackupLen(char *file_name)
{
    FILE *fp;
    char local_buf[128];
    Uint32 local_file_len;

    sprintf(local_buf, "%s%s", SRAM_FILE_BACKUP_DIR, file_name);

    fp = fopen(local_buf,"r");
    if(fp == NULL)
    {
        //perror("open failed in get file");
        return 0;
    }

    if (fread((void *)&local_file_len,sizeof(Uint32),1,fp) != 1)
    {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return local_file_len;
}

//************************************
// Method:    sramFileGetBackup
// FullName:  sramFileGetBackup
// Access:    public 
// Returns:   int
// Qualifier: 获取备份文件 by houxd
// Parameter: char * file_name
// Parameter: Uint32 file_len
// Parameter: void * file_addr
//************************************
int sramFileGetBackup(char *file_name, Uint32 file_len, void * file_addr)
{
    FILE *fp;
    char local_buf[128];
    Uint32 local_file_len;

    sprintf(local_buf, "%s%s", SRAM_FILE_BACKUP_DIR, file_name);

    fp = fopen(local_buf,"r");
    if(fp == NULL)
    {
        //perror("open failed in get file");
        return -1;
    }

    if (fread((void *)&local_file_len,sizeof(Uint32),1,fp) != 1)
    {
        printf("local_file_len read err\n");
        fclose(fp);
        return -1;
    }

    if (local_file_len != file_len)
    {
        printf("len is not match, local_file_len = %ld, file_len = %ld\n", local_file_len, file_len);
        fclose(fp);
        return -1;
    } 
    
    if (fread(file_addr,1,file_len,fp) != file_len)
    {
        printf("file read err, local_file_len = %ld, file_len = %ld\n", local_file_len, file_len);
        fclose(fp);
        return -1;
    }
    
    fclose(fp);
    return 1;
}

//************************************
// Method:    sramFileClearBackupDir
// FullName:  sramFileClearBackupDir
// Access:    public 
// Returns:   int
// Qualifier: 清空备份文件 by houxd
// Parameter: void
//************************************
int sramFileClearBackupDir(void)
{
    char  lv_buffer[128];
    char  *lv_p_file_name;
    int32 lv_path_str_legth;
    int32 lv_spare_length;
    DIR  *lv_dir_to_handle;
    int32 lv_file_name_length;
    int32 lv_rm_file_cnt;
    struct dirent *lv_dir_file;


    // 打开文件夹,文件夹名称最大长度为WAVE_FILE_NAME_MAX_LENGTH
    lv_path_str_legth = snprintf(lv_buffer, 64, "%s", SRAM_FILE_BACKUP_DIR);
    if (lv_path_str_legth < 0)
    {
        perror("directory name is invalid");
        return -1;
    }

    // lv_p_file_name指向路径的结束位置
    lv_p_file_name = lv_buffer + lv_path_str_legth;

    // 若路径无/,则加/在路径结尾
    if ('/' != *(lv_p_file_name - 1))
    {
        *lv_p_file_name++ = '/';
        lv_path_str_legth++;
    }

    // 文件名的允许长度
    lv_spare_length = 128 - lv_path_str_legth;

    do
    {
        // 路径置结束符
        *lv_p_file_name   = '\0';

        // 打开文件夹
        lv_dir_to_handle = opendir(lv_buffer);
        if (NULL == lv_dir_to_handle)
        {
            perror("open directory failed");
            return -1;
        }

        // 删除文件计数清零
        lv_rm_file_cnt = 0;

        // 删除文件
        while (NULL != (lv_dir_file = readdir(lv_dir_to_handle)))
        {
            if (DT_DIR == lv_dir_file->d_type)
            {
                continue;
            }

            snprintf(lv_p_file_name, lv_spare_length, "%s", lv_dir_file->d_name);
            lv_file_name_length = strlen(lv_p_file_name);
            if (    (lv_file_name_length > 1)
                && ('.' == lv_p_file_name[lv_file_name_length - 2])
                && ('f' == lv_p_file_name[lv_file_name_length - 1]))
            {
                continue;
            }
            else
            {
                if (0 != unlink(lv_buffer))
                {
                    perror("delete failed");
                }
                else
                {
                    lv_rm_file_cnt++;
                }
            }
        }

        // 关闭文件夹
        closedir(lv_dir_to_handle);

    } while (0 != lv_rm_file_cnt);// 删除文件为0时退出

    return 1;
}

//--------------------------------------------------------------------------------
//   Function: sramFileGetContent
//      Input: char *file_name : 文件名称
//     Output: void
//     Return: long * : 返回对应的文件起始指针,文件未找到返回NULL
//Description: 打开文件内容指针,在进程init阶段被调用
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
void *sramFileGetContent(char *file_name)
{
    int i;
    
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return NULL;
    }
    
    // 在共享的SRAM中分配空间(掉电保存,容量小,用于事件录波)
    for(i=0; i<sram_ctrl->file_used_num; i++)
    {
        if(strcmp(sram_ctrl->file_header[i].file_name,file_name) == 0)
            return (void *)((Uint32)sram_ctrl+sram_ctrl->file_header[i].file_addr);
    }
    
    // 在共享的SDRAM中分配空间(掉电丢失,容量大,用于日志缓存)
    for(i=0; i<sram_ctrl->file_sdram_num; i++)
    {
        if(strcmp(sram_ctrl->file_sdram[i].file_name,file_name) == 0)
            return (void *)((Uint32)var_db+sram_ctrl->file_sdram[i].file_addr);
    }
    return NULL;
}

//--------------------------------------------------------------------------------
//   Function: sramFileClear
//      Input: char *file_name : 文件名称
//     Output: void
//     Return: int : 函数执行情况
//Description: 报文清除 (内容清0)
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int sramFileClear(char *file_name)
{
    int i;
    
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return -1;
    }

    for(i=0; i<sram_ctrl->file_used_num; i++)
    {
        if(strcmp(sram_ctrl->file_header[i].file_name,file_name) == 0)
        {
            memset((void *)((Uint32)sram_ctrl+sram_ctrl->file_header[i].file_addr),0,sram_ctrl->file_header[i].file_len);
            return 0;
        }
    }
    
    printf("sramFileClear ERROR : file %s not exist!\n",file_name);
    return -1;
}

//--------------------------------------------------------------------------------
//   Function: sramFileDelete
//      Input: void
//     Output: void
//     Return: int : 函数执行情况
//Description: SRAM中文件删除, 破坏SRAM结构
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int sramFileDelete(void)
{
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return -1;
    }
    sram_ctrl->file_used_num = 0;
    sram_ctrl->file_sdram_num = 0;
    sram_ctrl->sram_unfirst_flag = 0;
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: sramFileAllInfo
//      Input: void
//     Output: void
//     Return: int : 函数执行情况
//Description: SRAM使用信息打印
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int sramFileAllInfo(void)
{
    int i,used_len;
    float used_percent;
    
    if(sram_ctrl == NULL)
    {
        if(sramFileInit() < 0) return -1;
    }
    if(sram_ctrl->file_used_num == 0) return 0;
    
    printf("\n-------------sram file info start------------\n");
    printf("    all unit is in byte\n");
    printf("    sram base addr=0x%X\n",(int)sram_ctrl);
    for(i=0;i<sram_ctrl->file_used_num;i++)
    {
        printf("    name=%s,off_addr=0x%X,length=0x%X(%d)\n",
                     sram_ctrl->file_header[i].file_name,
                (int)sram_ctrl->file_header[i].file_addr,
                (int)sram_ctrl->file_header[i].file_len,
                (int)sram_ctrl->file_header[i].file_len);
    }
    used_len = sram_ctrl->file_header[sram_ctrl->file_used_num-1].file_addr
              +sram_ctrl->file_header[sram_ctrl->file_used_num-1].file_len;
    used_percent = used_len*100.0/mcpu_sram_size;
    printf("    sram used size (in bytes):0x%X(%d),used percent is %6.2f%s\n",
           (int)used_len,(int)used_len,used_percent,"%");
    printf("--------------sram file info end--------------\n\n");
    
    if(sram_ctrl->file_sdram_num == 0) return 0;
    printf("-------------sdram file info start------------\n");
    printf("    sdram base addr=0x%lX\n",(Uint32)var_db);
    for(i=0;i<sram_ctrl->file_sdram_num;i++)
    {
        printf("    name=%s,off_addr=0x%X,length=0x%X(%d)\n",
                     sram_ctrl->file_sdram[i].file_name,
                (int)sram_ctrl->file_sdram[i].file_addr,
                (int)sram_ctrl->file_sdram[i].file_len,
                (int)sram_ctrl->file_sdram[i].file_len);
    }
    printf("-------------sdram file info end--------------\n\n");
    return 0;
}
