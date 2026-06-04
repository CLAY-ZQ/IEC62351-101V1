#include "TypeDefine.h"
#include "FuncNorm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

char g_print_buff[MAX_BUFF_NUM];

void convertObjTimeToSqliteTimestamp(char *timestamp,OBJ_TIME *tm)
{
    sprintf(timestamp,"%04d-%02d-%02d %02d:%02d:%02d.%03d",tm->year,tm->mon,tm->day,tm->hour,tm->min,tm->sec,tm->ms);
}

void convertSqliteTimestampToObjTime(char *timestamp,OBJ_TIME *tm)
{
    char *p = timestamp;
    tm->year        = atoi(&(p[0]));
    tm->mon       = atoi(&(p[5]));
    tm->day        = atoi(&(p[8]));
    tm->hour        = atoi(&(p[11]));
    tm->min      = atoi(&(p[14]));
    tm->sec      = atoi(&(p[17]));
    tm->ms     = atoi(&(p[20]));
    return;
}

int calVarLen(ENUM_DT type,void *vals,int vals_len)
{
    switch(type)
    {
    default:
    case DT_NULL:
        return 0;
    case DT_BOOL:
    case DT_INT8:
    case DT_UINT8:
        return 1;
    case DT_INT16:
    case DT_UINT16:
        return 2;
    case DT_INT32:
    case DT_UINT32:
    case DT_FLOAT32:
    case DT_HEX:
        return  4;
    case DT_INT64:
    case DT_UINT64:
    case DT_FLOAT64:
        return 8;
    case DT_IP_ADDR:
    case DT_MAC_ADDR:
    case DT_STRING:
        if(vals == NULL)
        {
            return 0;
        }
        else
        {
            return strlen((char *)vals) + 1;
        }
    case DT_BLOB:
        if(vals_len < 0)
        {
            return 0;
        }
        else
        {
            return vals_len;
        }
    }
}

//通用延时、展宽程序 step
unsigned char cntDlyExt_I(unsigned char inflag, int *counter, int dly_set,int ext_set,int step)
{
    if(inflag)
    {
        if(*counter>=dly_set)
        {
            *counter = dly_set + ext_set;
            return 1;
        }
        else
        {
            *counter += step;
            return 0;
        }
    }
    else
    {
        if(*counter>dly_set)
        {
            *counter -= step;
            return 1;
        }
        else
        {
            *counter = 0;
            return 0;
        }
    }
}


void printf_CharArray(char *buff,int num,int dir,int idx)
{
    char one_char[3];
    int len = num,i;

    if(len >= (MAX_BUFF_NUM>>2))
    {
        len = (MAX_BUFF_NUM >> 2);
    }

    memset(g_print_buff,0,MAX_BUFF_NUM);
    if(dir)
    {
        sprintf(g_print_buff,"Uart_%c send: ",'A'+idx);
    }
    else
    {
        sprintf(g_print_buff,"Uart_%c recv: ",'A'+idx);
    }
    for(i=0; i<len; i++)
    {
        sprintf(one_char,"%02x ",buff[i]);
        strcat(g_print_buff,one_char);
    }
    printf("%s\n",g_print_buff);
}

unsigned char getCheckSum(unsigned char *buff,int num)
{
    unsigned char sum=0;
    int i;

    for(i=0; i<num; i++)
    {
        sum += buff[i];
    }

    return sum;
}

// 判断文件状态 如果存在，赋予文件可读写权限
// ret: -1 不存在 0：文件 1：目录
int checkFileState(char *name)
{
    int ret;
    struct stat		fileStat;
//////////////////////////////////////////////////////////判断日志文件目录状态
    // 文件是否存在
    ret = stat(name,&fileStat);
    if(ret < 0)
    {
        //printf("%s not exist.\n",name);
        return -1;
    }

    // 文件是否可读写
    ret = access(name,W_OK | R_OK);
    if(ret < 0)
    {
        chmod(name, S_IRWXU | S_IRWXG | S_IRWXO);
    }

    // 是否是目录
    ret = S_ISDIR(fileStat.st_mode);
    if(ret != 0)
    {
        //printf("%s is a DIR.\n",name);
        return 1;
    }

    //printf("%s is a FILE.\n",name);
    return 0;
}

int getFileNumOfDir(char *pathname)
{
    FILE    *fp;
    char    pCMD[256] = {0};
    int     ret,num;

    sprintf(pCMD,"ls %s|wc -l",pathname);
    fp = popen(pCMD,"r");
    if(fp != NULL)
    {
        ret = fscanf(fp,"%d",&num);

        if(ret < 0)
        {
            printf("fscanf err.");
            pclose(fp);
            return -1;
        }
        else
        {
            //printf("DIR %s has %d files.\n",pathname,num);
            pclose(fp);
            return num;
        }
    }
    else
    {
        printf("open ls|wc -l cmd err.");
        pclose(fp);
        return -1;
    }
}

int limitFileNumByNum(char *path,int max_num)
{
    int ret,num;
    char cmd[128];
    ///获取目录中文件的数量
    ret = getFileNumOfDir(path);
    if(ret < 0)
    {
        return -1;
    }
    ///如果文件数量超过max_num，删除时间最早的多出来的文件
    if(ret > max_num)
    {
        num = ret - max_num;
        sprintf(cmd,"cd %s && ls -ltr | grep -v 'total' | grep -v '^d' | awk '{print $9}' | head -n %d | xargs rm -f",path,num);
        ret = system(cmd);
        printf("%s\n",cmd);
        if(ret<0) {}
        return num;
    }
    return 0;
}

int limitFileNumByDay(char *path,int day_num)
{
    int ret;
    char cmd[128];

    sprintf(cmd,"cd %s && find ./ -mtime +%d -name '*.*'  -maxdepth 1 -exec rm -rf {} \\;",path,day_num);
    ret = system(cmd);
    if(ret<0) {}

    return 0;
}

unsigned short getMsgCRC(char *MODBUS_CRC16_start,int MODBUS_CRC16_bytes)
{
    unsigned short CRC_temp;
    unsigned short bits;
    unsigned short chCRC = 0XFFFF;
    for (CRC_temp = 0; CRC_temp < (MODBUS_CRC16_bytes); CRC_temp++)
    {
        chCRC = chCRC ^ MODBUS_CRC16_start[CRC_temp];
        for (bits = 0; bits < 8; bits++)
        {
            if (chCRC & 0x0001)
            {
                chCRC = chCRC >> 1;
                chCRC = chCRC ^ 0xA001;
            }
            else
                chCRC = chCRC >> 1;
        }
    }
    return chCRC;
}

unsigned short getMsgCRC_REV(char *MODBUS_CRC16_start,int MODBUS_CRC16_bytes)
{
    unsigned short CRC_temp;
    unsigned short bits;
    unsigned short chCRC = 0XFFFF,ret;
    for (CRC_temp = 0; CRC_temp < (MODBUS_CRC16_bytes); CRC_temp++)
    {
        chCRC = chCRC ^ MODBUS_CRC16_start[CRC_temp];
        for (bits = 0; bits < 8; bits++)
        {
            if (chCRC & 0x0001)
            {
                chCRC = chCRC >> 1;
                chCRC = chCRC ^ 0xA001;
            }
            else
                chCRC = chCRC >> 1;
        }
    }
    ret = ((chCRC >> 8) & 0x00ff)|(((chCRC & 0x00ff) << 8) & 0xff00);

    return ret;
}

int MakeReadCmd_Modbus(unsigned char *cmd,unsigned char slaver_addr,unsigned char ctrl,unsigned short start_addr,unsigned short read_num)
{
    unsigned short crc;
    cmd[0] = slaver_addr;
    cmd[1] = ctrl;//
    cmd[2] = (unsigned char)((start_addr >> 8)&0x00ff);
    cmd[3] = (unsigned char)(start_addr&0x00ff);
    cmd[4] = (unsigned char)((read_num >> 8)&0x00ff);
    cmd[5] = (unsigned char)(read_num&0x00ff);
    crc = getMsgCRC_REV((char *)cmd,6);
    cmd[6] = (unsigned char)((crc >> 8)&0x00ff);
    cmd[7] = (unsigned char)(crc&0x00ff);
    return 8;
}

int MakeWriteCmd_Modbus(unsigned char *cmd,unsigned char slaver_addr,unsigned char ctrl,unsigned short start_addr,unsigned short write_num,unsigned short *buff)
{
    unsigned short crc;
    int i;
    cmd[0] = slaver_addr;
    cmd[1] = ctrl;//
    cmd[2] = (unsigned char)((start_addr >> 8)&0x00ff);
    cmd[3] = (unsigned char)(start_addr&0x00ff);
    cmd[4] = (unsigned char)((write_num >> 8)&0x00ff);
    cmd[5] = (unsigned char)(write_num&0x00ff);
    cmd[6] = (write_num<<1);//
    for(i=0; i<write_num; i++)
    {
        cmd[7 + i*2] = (unsigned char)((buff[start_addr + i] >> 8)&0x00ff);
        cmd[8 + i*2] = (unsigned char)(buff[start_addr + i]&0x00ff);
    }
    crc = getMsgCRC_REV((char *)cmd,7+ cmd[6]);
    cmd[7+ cmd[6]] = (unsigned char)((crc >> 8)&0x00ff);
    cmd[8+ cmd[6]] = (unsigned char)(crc&0x00ff);
    return 9+cmd[6];
}

int MakeWriteOneCmd_Modbus(unsigned char *cmd,unsigned char slaver_addr,unsigned char ctrl,unsigned short start_addr,unsigned short write_val)
{
    unsigned short crc;

    cmd[0] = slaver_addr;
    cmd[1] = ctrl;//
    cmd[2] = (unsigned char)((start_addr >> 8)&0x00ff);
    cmd[3] = (unsigned char)(start_addr&0x00ff);
    cmd[4] = (unsigned char)((write_val >> 8)&0x00ff);
    cmd[5] = (unsigned char)(write_val&0x00ff);
    crc = getMsgCRC_REV((char *)cmd,6);
    cmd[6] = (unsigned char)((crc >> 8)&0x00ff);
    cmd[7] = (unsigned char)(crc&0x00ff);
    return 8;
}


void convertIPtoUINT32(char *ip,UINT32 *val)
{
    *val = (UINT32)inet_addr(ip);
    return;
}

void convertUINT32toIP(char *ip,UINT32 *val)
{
    VAL_4B tmp;
    struct in_addr ad;

    tmp.uc[0] = ((VAL_4B *)val)->uc[3];
    tmp.uc[1] = ((VAL_4B *)val)->uc[2];
    tmp.uc[2] = ((VAL_4B *)val)->uc[1];
    tmp.uc[3] = ((VAL_4B *)val)->uc[0];
    ad.s_addr = (unsigned long)(tmp.ui);
    sprintf(ip,"%s",inet_ntoa(ad));
    return;
}

ENUM_DT getDTbyType(char *type_name)
{
    if(strcmp(type_name,TYPE_NAME_NULL) == 0)
    {
        return DT_NULL;
    }
    else if(strcmp(type_name,TYPE_NAME_BOOL) == 0)
    {
        return DT_BOOL;
    }
    else if(strcmp(type_name,TYPE_NAME_INT8) == 0)
    {
        return DT_INT8;
    }
    else if(strcmp(type_name,TYPE_NAME_UINT8) == 0)
    {
        return DT_UINT8;
    }
    else if(strcmp(type_name,TYPE_NAME_INT16) == 0)
    {
        return DT_INT16;
    }
    else if(strcmp(type_name,TYPE_NAME_UINT16) == 0)
    {
        return DT_UINT16;
    }
    else if(strcmp(type_name,TYPE_NAME_INT32) == 0)
    {
        return DT_INT32;
    }
    else if(strcmp(type_name,TYPE_NAME_UINT32) == 0)
    {
        return DT_UINT32;
    }
    else if(strcmp(type_name,TYPE_NAME_INT64) == 0)
    {
        return DT_INT64;
    }
    else if(strcmp(type_name,TYPE_NAME_UINT64) == 0)
    {
        return DT_UINT64;
    }
    else if(strcmp(type_name,TYPE_NAME_HEX) == 0)
    {
        return DT_HEX;
    }
    else if(strcmp(type_name,TYPE_NAME_FLOAT32) == 0)
    {
        return DT_FLOAT32;
    }
    else if(strcmp(type_name,TYPE_NAME_FLOAT64) == 0)
    {
        return DT_FLOAT64;
    }
    else if(strcmp(type_name,TYPE_NAME_STRING) == 0)
    {
        return DT_STRING;
    }
    else if(strcmp(type_name,TYPE_NAME_IP_ADDR) == 0)
    {
        return DT_IP_ADDR;
    }
    else if(strcmp(type_name,TYPE_NAME_MAC_ADDR) == 0)
    {
        return DT_MAC_ADDR;
    }
    else if(strcmp(type_name,TYPE_NAME_BLOB) == 0)
    {
        return DT_BLOB;
    }
    else
    {
        return DT_NULL;
    }
}

int needtoNewFile(char *filename)
{
    int ret;
    struct stat fileStat;

    // 文件是否存在
    ret = stat(filename,&fileStat);
    if(ret < 0)
    {
        printf("%s not exist.\n",filename);
        return 1;
    }
    else
    {
        //文件大小为0
        if(fileStat.st_size == 0)
        {
            printf("%s file len == 0.\n",filename);
            return 1;
        }
    }
    return 0;
}

int hex_to_string(const unsigned char *hex_data, int hex_len, char *out_str, int out_len) {
    // 参数合法性检查
    if (hex_data == NULL || out_str == NULL || hex_len <= 0 || out_len <= 0) {
        return -1;
    }

    // 计算所需最小缓冲区长度：每个字节占2位 + 分隔空格 + 字符串结束符
    // 例如：3个字节需要 3*2 + 2(空格) + 1(\0) = 9 个字符
    int required_len = hex_len * 3; // 每个字节"XX "占3个字符，最后会去掉末尾空格
    if (out_len < required_len) {
        printf("错误：输出缓冲区空间不足，至少需要%d个字符\n", required_len);
        return -1;
    }

    out_str[0] = '\0'; // 初始化输出字符串为空
    int i;
    for (i = 0; i < hex_len; i++) {
        // 格式化单个字节为两位十六进制字符串，小写输出（大写用%02X）
        char temp[4]; // 临时存储单个字节的格式化结果
        snprintf(temp, sizeof(temp), "%02x ", hex_data[i]);
        strcat(out_str, temp); // 拼接到输出字符串
        if((i > 0) && ((i%16) == 0))
            strcat(out_str, "\n");
    }

    // 去掉最后一个多余的空格
    if (hex_len > 0) {
        out_str[strlen(out_str) - 1] = '\0';
    }

    return 0;
}