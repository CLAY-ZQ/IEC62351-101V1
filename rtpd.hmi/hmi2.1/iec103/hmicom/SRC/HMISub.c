
/**********************************************************************
* FileName:                    HMISub.c
*
* Hardware:                    NR1101-3
*                              
* Description:                 通用子程序元件
*                              
* Author:                      ZhangHongbo, Nari-Relays
*                              
* History:                     Created at 2006.01.01
*                              
* Version:                     1.0
*
* Rev History:  
*       <Author>        <Data>        <Version>        <Description>
*     ZhangHongbo      2006/01/01       1.00             Created
**********************************************************************/

#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <sys/types.h>
#include <dirent.h>

#include "uapcslave.h"
#include "HMISub.h"
#include "WaveExtern.h"
#include "EventExtern.h"
#include "SRAMManager.h"

Uint16 swapInt16(Uint16 value)
{
    Uint16 swap_value=0;
    
    swap_value = (value >> 8) + ((value & 0xFF) << 8);
    
    return swap_value;
}

Uint32 swapInt32(Uint32 value)
{
    Uint32 swap_value=0;
    
    swap_value = (value << 24) + ((value & 0xFF00) << 8)  + ((value & 0xFF0000) >> 8) + (value >> 24) ;
    
    return swap_value;
}

// 判断数值是否是2的x次幂 (以减少做除法,节省时间),否则报错
int judgeUint16Valid2Pow(Uint16 value)
{
    int i,cnt=0;
    
    for(i=0;i<16;i++)
        if(value&(1<<i)) cnt++;
    
    if(cnt==1) 
        return 0;
    else 
    {
        printf("error: Uint16 value is not pow of 2 or value is 0!\n");
        return -1;
    }
}

// 由数值返回Linux操作系统定义的波特率值
int convBaud(Uint32 baudrate)
{
    switch(baudrate)
    {
        case 2400:
            return B2400;
        case 4800:
            return B4800;
        case 9600:
            return B9600;
        case 19200:
            return B19200;
        case 38400:
            return B38400;
        case 57600:
            return B57600;
        case 115200:
            return B115200;
        case 230400:
            return B230400;
        case 460800:
            return B460800;
        default:
            return B9600;
    }
}

// 读出当前时间并转化为103规约7字节时间格式
void getCurrentSevenTime(SEVEN_TIME* p_current_time)
{
    struct timeval time_us_val;
    struct tm local_tm;
    time_t local_time_t;

    gettimeofday(&time_us_val,NULL);          // 取出系统时间
    local_time_t = time_us_val.tv_sec;        // 得出总秒数
    localtime_r(&local_time_t, &local_tm);

    if(local_tm.tm_year > 100)
    {
        p_current_time->year = local_tm.tm_year - 100;
    }
    else
    {
        p_current_time->year = local_tm.tm_year;
    }
    p_current_time->month = local_tm.tm_mon + 1;
    p_current_time->date = local_tm.tm_mday;
    p_current_time->hour = local_tm.tm_hour;
    p_current_time->minu = local_tm.tm_min;
    p_current_time->ms_l = LSB(local_tm.tm_sec*1000+time_us_val.tv_usec/1000);
    p_current_time->ms_h = MSB(local_tm.tm_sec*1000+time_us_val.tv_usec/1000);

    return;
}

// 注意:C语言中printf参数的m.n与103规约中的m.n相比,n是一样的,但m的意义是不同的(C语言中指域宽,而103中指整数部分)
int getPrecisionFromFormat(DESCRIPTION *p_signal_desc,char *p_m,char *p_n)
{
    char digit_buffer[8],format_buffer[16],*local_ptr,m=0,n=0;
    const char *dot_str=".",*p_str;
    int i,digit_val,local_index;
    
    if( (p_signal_desc->type==INT8_TYPE)
     || (p_signal_desc->type==INT16_TYPE)
     || (p_signal_desc->type==INT32_TYPE)
     || (p_signal_desc->type==FLOAT_TYPE) 
     || (p_signal_desc->type==COMPONENT_TYPE) 
     || (p_signal_desc->type==INT32_LIST_TYPE)
     || (p_signal_desc->type==FLOAT_LIST_TYPE) )
    {
        p_str = strchr(p_signal_desc->format,'%');
        if(p_str==NULL)
        {
            *p_m = 0;
            *p_n = 0;
            return 0;
        }
        strcpy( (char*)format_buffer,(const char*)p_str ); // 由于strtok函数会破坏其所指向的字符串内容
        // 判断是否有'.'
        if( strchr((const char *)format_buffer,'.') )
        {
            // 有'.',取出其前半部分
            if( (local_ptr = strtok((char*)format_buffer,dot_str)) )
            {
                // 计算 域宽
                local_index = 0;
                if( strlen((const char*)local_ptr) )
                {
                    while( isdigit(*(local_ptr+strlen((const char*)local_ptr)-1-local_index)) )
                    {
                        if(local_index)
                            // 由于是从低位找向高位,到十位后必须把比其低的位后移
                            memmove(&(digit_buffer[1]),&(digit_buffer[0]),local_index);
                        digit_buffer[0] = *(local_ptr+strlen((const char*)local_ptr)-1-local_index);
                        local_index++;
                        if(local_index>=2) break;      // 小数部分不可能超过2位数字表示的最大值--99
                    }
                }
                digit_buffer[local_index] = '\0';
                if(local_index==0) // 域宽没有写,用默认值
                    m = 100; // 待后面使用
                else
                {
                    digit_val = 0;
                    sscanf(digit_buffer,"%d",&digit_val);
                    m = digit_val;
                }
                
                // 有'.',取出其后半部分
                local_ptr = strtok(NULL,dot_str);
                // 计算 *p_n
                local_index = 0;
                if(local_ptr != NULL)
                {
                    while( isdigit(*(local_ptr+local_index)) )
                    {
                        digit_buffer[local_index] = *(local_ptr+local_index);
                        local_index++;
                        if(local_index>=2) break;      // 小数部分不可能超过2位数字表示的最大值--99
                    }
                }
                digit_buffer[local_index] = '\0';
                if(local_index==0) // 精度没有写,用默认值6
                    n = 100; // 待后面使用
                else
                {
                    digit_val = 0;
                    sscanf(digit_buffer,"%d",&digit_val);
                    *p_n = digit_val;
                }
                
                // 域宽没有写 精度没有写
                if( (m==100) && ( n==100) )
                {
                    if( p_signal_desc->type==INT8_TYPE )
                    {
                        *p_n = 2;
                        *p_m = 1;
                    }
                    else if( p_signal_desc->type==INT16_TYPE )
                    {
                        *p_n = 2;
                        *p_m = 3;
                    }
                    else
                    {
                        *p_n = 6;
                        *p_m = 4;
                    }
                }
                // 域宽没有写, 精度有写
                else if( m==100 )
                {
                    if( p_signal_desc->type==INT8_TYPE )
                    {
                        if(*p_n>3)
                        {
                            *p_n = 3;
                            *p_m = 0;
                        }
                        else *p_m = 3-*p_n;
                    }
                    else if( p_signal_desc->type==INT16_TYPE )
                    {
                        if(*p_n>5)
                        {
                            *p_n = 5;
                            *p_m = 0;
                        }
                        else *p_m = 5-*p_n;
                    }
                    else
                    {
                        if(*p_n>10)
                        {
                            *p_n = 10;
                            *p_m = 0;
                        }
                        else *p_m = 10-*p_n;
                    }
                }
                // 域宽有写, 精度没有写
                else if( n==100 )
                {
                    // C默认精度6位
                    if( p_signal_desc->type==INT8_TYPE )
                    {
                        *p_m = 0;
                        *p_n = 3;
                    }
                    else if( p_signal_desc->type==INT16_TYPE )
                    {
                        *p_m = 0;
                        *p_n = 5;
                    }
                    else
                    {
                        if(m>=7)
                        {
                            *p_n = 6;
                            *p_m = m-6-1; //1为小数点位
                        }
                        else
                        {
                            *p_m = 0;
                            *p_n = 6;
                        }
                    }
                }
                // 域宽有写, 精度有写  
                else
                {
                    if(*p_n>10)
                    {
                        *p_n = 10;
                        if(m>=(*p_n+1)) *p_m = m-*p_n-1;
                        else *p_m = 0;
                    }
                    else
                    {
                        if(m>=(*p_n+1)) *p_m = m-*p_n-1;  // 最通常情况
                        else *p_m = 0;
                    }
                }
            }
        }
        // 无小数点 
        else
        {
            for(i=0;i<strlen((const char*)format_buffer);i++)
            {
                // 是数字且不是0的则认为是域宽 , 此时可能为整数类型
                if( isdigit(format_buffer[i])&&(format_buffer[i]!='0') )
                {
                    *p_m = format_buffer[i]-'0';
                    *p_n = 0;
                    break;
                }
            }
            // 域宽没有写 精度没有写
            if(i==strlen((const char*)format_buffer))
            {
                if( p_signal_desc->type==INT8_TYPE )
                {
                    *p_n = 2;
                    *p_m = 1;
                }
                else if( p_signal_desc->type==INT16_TYPE )
                {
                    *p_n = 2;
                    *p_m = 3;
                }
                else
                {
                    *p_n = 6;
                    *p_m = 4;
                }
            }
        }
    }
    else
    {
        *p_m = 0;
        *p_n = 0;
    }

    return 1;    
}

Uint8 hexToAscHalfByte(Uint8 halfbyte)
{
    Uint8 asc;
    
    if(halfbyte>9)
        asc = halfbyte+'7';
    else
        asc = halfbyte+'0';
    
    return asc;
}

void  fillTwoAscCode(Uint8* ptr,Uint8 data_in)
{
    Uint8 i,data;

    for(i=0;i<2;i++)
    {
        data=hexToAscHalfByte((data_in>>(1-i)*4)&0x0f);
        *(ptr+i) = data;
    }
   
    return;
}

void  fillFourAscCode(Uint8* ptr,Uint16 data_in)
{
    Uint8 i,data;

    for(i=0;i<4;i++)
    {
        data=hexToAscHalfByte((data_in>>(3-i)*4)&0x0f);
        *(ptr+i) = data;
    }
   
    return;
}

void  fillEightAscCode(char* ptr,Uint32 data_in)
{
    Uint8 i,data;

    for(i=0;i<8;i++)
    {
        data=hexToAscHalfByte((data_in>>(7-i)*4)&0x0f);
        *(ptr+i) = data;
    }
   
    return;
}

void copyGlbDeviceDesc(MEM_SYS_TO_APP_STR *p_sys_to_client,DEVICEDESC *input_ptr)
{
    memcpy(p_sys_to_client->p_devicedesc,input_ptr,sizeof(DEVICEDESC)+sizeof(struct board_info)*(input_ptr->num-1));
    
    return;
}

//================================================================================
// 定值池定值存储方式 :
//     共n(n包含为全部组定值的定值项数)行, 10(区数)列;
//     (由于系统分配时可能不连续，因而不能直接获取最终定值；而是初始化时先获得行指针，运行时根据需要取得列指针对应的定值)
//     在整个包含10个区的全部定值池中，根据item_no(行)定位出当前运行区(列)对应的定值
//================================================================================
//--------------------------------------------------------------------------------
//   Function: getCurentSectionSettingInPool
//      Input: SETTINGRPS *p_group : 
//             int item_no : 
//             double *p_set :
//     Output: void
//     Return: double*
//Description: 获取当前区定值
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
double *getCurentSectionSettingInPool(SETTINGRPS *p_group, int item_no,double *p_set)
{
    int i,cur_total_num=0;
    
    for(i=1;i<p_group->group_num;i++)
    {
        cur_total_num += p_group->group[i].group_item_num;
        if(item_no < cur_total_num)
        {
            // 对应的定值组是否分区
            if(p_group->group[i].section_num > 1)
                return &p_set[p_group->current_section-1];
            else 
                return p_set;
        }
    }
    
    return NULL;
}

//--------------------------------------------------------------------------------
//   Function: getSpecificSectionSettingInPool
//      Input: SETTINGRPS *p_group
//             int section
//             int item_no
//             double *p_set
//     Output: WAVE *dp
//     Return: int : 函数执行情况
//Description: 获取指定区定值
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
double *getSpecificSectionSettingInPool(SETTINGRPS *p_group, int section, int item_no,double *p_set)
{
    int i,cur_total_num=0;
    
    for(i=1;i<p_group->group_num;i++)
    {
        cur_total_num += p_group->group[i].group_item_num;
        if(item_no < cur_total_num)
        {
            if(p_group->group[i].section_num > 1)
                return &p_set[section-1];
            else 
                return p_set;
        }
    }
    
    return NULL;
}

//--------------------------------------------------------------------------------
//   Function: copySignalDecs
//      Input: REFPARAMETER *refer_table  
//     Output: DESCRIPTION **destination_ptr
//     Return: int : 函数执行情况
//Description: 获取指定引用表的信号描述
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int copySignalDecs(DESCRIPTION **destination_ptr,REFPARAMETER *refer_table)
{
    int i;
    char name[128];
    
    if(refer_table==NULL)
    {
        printf("copySignalDecs refer_table is NULL\n");
        return -1;
    }
    
    for(i=0;i<refer_table->num;i++)
    {
        if(getSignalName(refer_table->item[i],name)<0) return -1;
        
        destination_ptr[i] = getSignalDesc(name);
        if(destination_ptr[i] == NULL)
        {
            printf("ERROR : %s getSignalDesc(%s) NULL\n",refer_table->item[i],name);
            return -1;
        }
    }
    
    return 0;
}

DESCRIPTION *appGetSignalDesc(DESCRIPTION **destination_ptr,int num,Uint8 *name)
{
    int i;
    
    for(i=0;i<num;i++)
        if(strcmp((const char*)name,(const char*)(*(destination_ptr+i))->name)==0) break;
    
    if(i == num) return NULL;
    else return destination_ptr[i];
}

int checkFormatString(char *p_format)
{
    if( strchr((const char*)p_format,'s') ) 
    {
        printf("Format Error,check format %%s\n");
        return -1;
    }
    
    return 1;
}

int getDescFormatCtrlValue(DESCRIPTION* p_signal_desc,int *p_ctrl_value)
{
    char local_buffer[128],*p_char;

    strcpy(local_buffer,p_signal_desc->format);
    p_char = strchr(local_buffer,'%');
    if(p_char==NULL) return -1;
    *p_char = '\0';
    sscanf(local_buffer,"%d",p_ctrl_value);
    
    return 0;
}

// 把输入值 归一化 到其绝对值为 0.0001<= abs(in_value) <10000.0 之间的值 ,返回值为 +1(放大1000倍)或-1(缩小1000倍)
// 只处理浮点数据 (由于定点数据经过该处理会丢失精度)
// test ok 2007-10-07
int changeFloatValueWithUnit(float in_value,float *p_out_value) 
{
    float float_value;
    int k=0;
    
    float_value = in_value;
    
    if( float_value>=10000.0 )
    {
        float_value /= 1000.0;
        k++;              // 值缩小了,量纲则需要放大
    }

    if( float_value<0.0001 )
    {
        float_value *= 1000.0;
        k--;
    }
    
    *p_out_value = float_value;
    
    return k;
}

// 由于量纲可变方案没有完全确定,暂时只适应61850的要求 mS->s (入口参数unit_k暂不使用)
int getUnitWithUnitVar(DESCRIPTION* p_signal_desc,char *p_out_unit,int unit_k)
{
    if( strcmp(p_signal_desc->unit,mS_str)==0 )
        strcpy(p_out_unit,"s");
    else
        strcpy(p_out_unit,p_signal_desc->unit);
    
    return 0;
}


// 得到跳闸矩阵等的数据类型  %nb 格式 中n值的大小
// test ok 2007-10-07
int getFormatbValue(DESCRIPTION* p_signal_desc)
{
    char *p_str,format_buf[16];
    int str8_size;

    p_str = strchr((const char*)p_signal_desc->format,(int)'b');
    if(p_str==NULL) return 0;

    p_str = strchr((const char*)p_signal_desc->format,(int)'-');
    if(p_str==NULL)
        p_str = strchr((const char*)p_signal_desc->format,(int)'%');
    if(p_str==NULL) return 0;
    
    strcpy(format_buf,p_str+1);
    p_str = strchr((const char*)format_buf,(int)'b');
    if(p_str) *p_str = '\0';
    
    sscanf(format_buf,"%d\n",&str8_size);
    
    return str8_size;
}

//--------------------------------------------------------------------------------
//   Function: longSecToManTime
//      Input: Uint32 tv_sec :  
//     Output: char* p_man_time :
//     Return: int : 函数执行情况
//Description: 长秒转化为字符串YYYY-MM-DD HH:MM:SS
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
void longSecToManTime(Uint32 tv_sec, char* p_man_time)
{
    struct tm local_tm;
    
    localtime_r((const time_t *)&tv_sec, &local_tm);
    
    sprintf(p_man_time,"%04u-%02u-%02u %02u:%02u:%02u"
                      ,local_tm.tm_year+1900
                      ,local_tm.tm_mon+1
                      ,local_tm.tm_mday
                      ,local_tm.tm_hour
                      ,local_tm.tm_min
                      ,local_tm.tm_sec);
    
    return;
}

//--------------------------------------------------------------------------------
//   Function: longSecAndVsecToManTime
//      Input: Uint32 tv_sec :  
//             Uint16 tv_msec :  
//     Output: char* p_man_time :
//     Return: int : 函数执行情况
//Description: 长秒及毫秒转化为字符串YYYY-MM-DD HH:MM:SS:XXX
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
void longSecAndVsecToManTime(Uint32 tv_sec, Uint16 tv_msec,char *p_man_time)
{
    char local_buf[32];
    
    longSecToManTime(tv_sec, p_man_time);
    
    sprintf(local_buf, ":%03u", tv_msec);
    strcat((char*)p_man_time, (const char*)local_buf);
    
    return;
}

// 从文件当前位置读出有效的一行
int readOneValidLine(FILE *fp,char *out_str)
{
    static char line_buf[1024];
    char *p_line_buf,*fgets_ret;
    
    do {
        p_line_buf = line_buf;
        fgets_ret = fgets(p_line_buf,1024,fp);
        if(fgets_ret==NULL)
            return -1;
        if(feof(fp))  // 已到文件尾
            return -1;
        
        // 去除每行有效字符前可能的空格或TAB
        while( (*p_line_buf==' ')||(*p_line_buf=='\t') ) p_line_buf++;

        // 如果是注释行,则继续
        if((*p_line_buf=='/')&&(*(p_line_buf+1)=='/')) continue;
        // 如果是空行,则继续
        if((*p_line_buf==0x0D)&&(*(p_line_buf+1)==0x0A)) continue;  // 此为DOS格式
        // 如果是空行,则继续
        if(*p_line_buf==0x0A) continue;                             // 此为Linux格式,无回车
        
        strcpy(out_str,p_line_buf);
        return 0;
    } while(1);
    
    return -1;
}

// 在文件中找关键段,且使读指针到下行开始处
int findCfgKeySection(FILE *fp,const char* key_str)
{
    char *line_buf,*p_line_buf;
    int find_flag=0;

    line_buf = calloc(4096,1);
    if(line_buf==NULL) return -1;
    
    // 置文件流为文件开始处
    if(fseek(fp, 0L, SEEK_SET)<0)
    {
        free(line_buf);
        line_buf = NULL;
        return -1;
    }
    
    do {
        p_line_buf = line_buf;
        fgets(p_line_buf,4096,fp);  // 1行限制最大为4096个

        if(feof(fp))  // 已到文件尾
        {
            free(line_buf);
            line_buf = NULL;
            return -1;
        }

        // 去除每行有效字符前可能的空格或TAB
        while( (*p_line_buf==' ')||(*p_line_buf=='\t') ) p_line_buf++;

        // 如果是注释行,则继续
        if((*p_line_buf=='/')&&(*(p_line_buf+1)=='/')) continue;
        // 如果是空行,则继续
        if((*p_line_buf==0x0D)&&(*(p_line_buf+1)==0x0A)) continue;  // 此为DOS格式
        // 如果是空行,则继续
        if(*p_line_buf==0x0A) continue;                             // 此为Linux格式,无回车
        
        p_line_buf = strchr(p_line_buf,'[');
        if(!p_line_buf) continue;
        p_line_buf += 1;
        
        p_line_buf = strstr((const char*)p_line_buf,(const char*)"key");
        if(!p_line_buf) continue;
        p_line_buf += 3;
        
        p_line_buf = strchr((const char*)p_line_buf,'=');
        if(!p_line_buf) continue;
        p_line_buf += 1;
        
        p_line_buf = strstr((const char*)p_line_buf,(const char*)key_str);
        if(!p_line_buf) continue;
        p_line_buf += strlen((const char*)key_str);

        p_line_buf = strchr((const char*)p_line_buf,']');
        if(!p_line_buf) continue;
        
        find_flag = 1;
        break;
        
    } while(find_flag==0);

    free(line_buf);
    line_buf = NULL;
    
    return find_flag;
}

// 得到一个段中的Item的行数
// 入口参数: 
//      ---key_str 关键字符串
// 返回值：
//      ---所读段的Item的最大行数
int getCfgFileOneSectionRowNum(FILE *fp,const char* key_str)
{
    char *line_buf,*p_line_buf,tok_str[8];
    int row_num=0;

    if(fp==NULL) return -1;
    
    if(findCfgKeySection(fp,key_str)<0) return -1;
    
    line_buf = calloc(4096,1);
    if(line_buf==NULL) return -1;
        
    tok_str[0] = '\t';
    tok_str[1] = '\0';
    strcat(tok_str,", ");
    
    // 再读取本段
    do {
        p_line_buf = line_buf;
        fgets(p_line_buf,4096,fp);

        if(feof(fp)) break; // 已到文件尾

        // 去除每行有效字符前可能的空格或TAB
        while( (*p_line_buf==' ')||(*p_line_buf=='\t') ) p_line_buf++;

        // 如果是注释行,则继续
        if((*p_line_buf=='/')&&(*(p_line_buf+1)=='/')) continue;
        // 如果是空行,则继续
        if((*p_line_buf==0x0D)&&(*(p_line_buf+1)==0x0A)) continue;  // 此为DOS格式
        // 如果是空行,则继续
        if(*p_line_buf==0x0A) continue;                             // 此为Linux格式,无回车
        
        // 找到了下个关键段,则结束
        p_line_buf = strchr(p_line_buf,'[');
        if(p_line_buf) break;
        
        // 认为是有效内容
        row_num++;
        
    } while(1);
    
    free(line_buf);
    line_buf = NULL;
    
    return row_num;
}

// 得到一个段中的Item的行数（1个）和各个列数（多个）
// 入口参数: 
//      ---key_str 关键字符串
// 出口参数: 
//      ---p_column_num 各个列数 （有几个逗号就有几列）
// 返回值：
//      ---所读段的Item的最大行数
int getCfgFileOneSectionNum(FILE *fp,const char* key_str,int* p_column_num)
{
    int column_num_cnt;
    char *line_buf,*p_line_buf,*p_buf1,tok_str[8];
    int row_num=0;

    if(fp==NULL) return -1;
    
    if(findCfgKeySection(fp,key_str)<0) return -1;
    
    line_buf = calloc(4096,1);
    if(line_buf==NULL) return -1;
    
    tok_str[0] = '\t';
    tok_str[1] = '\0';
    strcat(tok_str,", ");
    
    // 再读取本段
    do {
        p_line_buf = line_buf;
        fgets(p_line_buf,4096,fp);

        if(feof(fp)) break; // 已到文件尾

        // 去除每行有效字符前可能的空格或TAB
        while( (*p_line_buf==' ')||(*p_line_buf=='\t') ) p_line_buf++;

        // 如果是注释行,则继续
        if((*p_line_buf=='/')&&(*(p_line_buf+1)=='/')) continue;
        // 如果是空行,则继续
        if((*p_line_buf==0x0D)&&(*(p_line_buf+1)==0x0A)) continue;  // 此为DOS格式
        // 如果是空行,则继续
        if(*p_line_buf==0x0A) continue;                             // 此为Linux格式,无回车
        
        // 找到了下个关键段,则结束
        p_buf1 = strchr(p_line_buf,'[');
        if(p_buf1) break;
        
        // 认为是有效内容
        column_num_cnt = 0;
        p_buf1 = strtok(p_line_buf,tok_str);
        if(p_buf1)
        {
            column_num_cnt++;
            while(p_buf1)
            {
                p_buf1 = strtok(NULL,tok_str);
                if ((p_buf1) && (p_buf1[0] != 0x0D) && (p_buf1[0] != 0x0A)) // 最后分解出来的为 0x0d,0x0a或者0x0a
                {
                    column_num_cnt++;
                }
            }
        }
        
        p_column_num[row_num] = column_num_cnt;
        row_num++;
        
    } while(1);
    
    free(line_buf);
    line_buf = NULL;
    
    return row_num;
}

// 得到一个段中的Item的内容
// 入口参数: 
//      ---key_str 关键字符串
// 出口参数: 
//      ---p_column_num 各个列数 （有几个逗号就有几列）
// 返回值：
//      ---所读段的Item的最大行数
int getCfgFileOneSectionItem(FILE *fp,const char* key_str,STRING_ONE_STR* p_output_name)
{
    char *line_buf,*p_line_buf,*p_buf1,tok_str[8];
    int array_item_num=0;

    if(fp==NULL) return -1;
    
    if(findCfgKeySection(fp,key_str)<0) return -1;

    line_buf = calloc(4096,1);
    if(line_buf==NULL) return -1;
    
    tok_str[0] = '\t';
    tok_str[1] = '\0';
    strcat(tok_str,", ");
    
    // 再读取本段
    do {
        p_line_buf = line_buf;
        fgets(p_line_buf,4096,fp);

        if(feof(fp)) break; // 已到文件尾

        // 去除每行有效字符前可能的空格或TAB
        while( (*p_line_buf==' ')||(*p_line_buf=='\t') ) p_line_buf++;

        // 如果是注释行,则继续
        if((*p_line_buf=='/')&&(*(p_line_buf+1)=='/')) continue;
        // 如果是空行,则继续
        if((*p_line_buf==0x0D)&&(*(p_line_buf+1)==0x0A)) continue;  // 此为DOS格式
        // 如果是空行,则继续
        if(*p_line_buf==0x0A) continue;                             // 此为Linux格式,无回车
        
        // 找到了下个关键段,则结束
        p_buf1 = strchr(p_line_buf,'[');
        if(p_buf1) break;
        
        // 认为是有效内容
        p_buf1 = strtok(p_line_buf,tok_str);
        if(p_buf1) 
        {
            strcpy((char*)(p_output_name+array_item_num)->item_str,(const char*)p_buf1);
            array_item_num++;
            while(p_buf1)
            {
                p_buf1 = strtok(NULL,tok_str);
                if ((p_buf1) && (p_buf1[0] != 0x0D) && (p_buf1[0] != 0x0A)) // 最后分解出来的为 0x0d,0x0a或者0x0a
                {
                    strcpy((char*)(p_output_name+array_item_num)->item_str,(const char*)p_buf1);
                    array_item_num++;
                }
            }
        }
        
    } while(1);
    
    free(line_buf);
    line_buf = NULL;
    
    return array_item_num;
}

int calcArraySum(int num,int *p_input)
{
    int i,sum=0; 
    
    for(i=0;i<num;i++)
        sum += p_input[i];
        
    return sum;
}

//--------------------------------------------------------------------------------
//   Function: getSignalName
//      Input: char* p_input  
//     Output: char* p_output
//     Return: int : 函数执行情况
//Description: 获得信号量本身变量名
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int getSignalName(char* p_input, char* p_output)
{
    char *p_char,tmp_buf[128];
    
    if(*p_input=='\0') return -1;
    
    strcpy(tmp_buf,p_input);
    p_char = strchr(tmp_buf,':');           //找到引用元素的第一个冒号位置
    if(p_char) *p_char ='\0';               
    
    strcpy(p_output, tmp_buf);
    
    return 0;    
}

//--------------------------------------------------------------------------------
//   Function: getSignalAttribute
//      Input: char *p_input
//             int index
//     Output: char *p_output
//     Return: int : 函数执行情况
//Description: 获取信号量的属性字符串  属性index从1开始
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int getSignalAttribute(char* p_input, int index, char* p_output)
{
    char *p_char,tmp_buf[128];
    int k=0;
    
    if(*p_input=='\0') return -1;
    
    p_char = p_input;
    
    //根据参数给定的索引，找到属性值
    do {
        p_char = strchr(p_char,':');
        if(p_char==NULL) return -1;
        p_char++;   //偏移到属性第一个字符位置
        k++;
    } while(k<index);

    strcpy(tmp_buf,p_char);
    p_char = strchr(tmp_buf,':');
    if(p_char) *p_char = '\0';
    
    strcpy(p_output,tmp_buf);
    
    return 0;    
}

//--------------------------------------------------------------------------------
//   Function: rmDirFile
//      Input: 
//     Output: 
//     Return: int: 函数执行情况
//Description: 清空文件夹
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-04-19 15:30           Create
//   YanDengxue     2010-10-14 14:30       Omap发现读目录使用绝对路径时若文件过多则一次不能将文件读全,
//                                         故对删除的文件进行计数,当删出文件为0时退出
//--------------------------------------------------------------------------------
int rmDirFile(char const *dir_name)
{
    char  lv_buffer[WAVE_FILE_NAME_MAX_LENGTH * 2];
    char  *lv_p_file_name;
    int32 lv_path_str_legth;
    int32 lv_spare_length;
    DIR  *lv_dir_to_handle;
    int32 lv_file_name_length;
    int32 lv_rm_file_cnt;
    struct dirent *lv_dir_file;

    if (NULL == dir_name)
    {
        TRACE_EXCEPTION("directory name is NULL");
        return NORMAL_ERROR;
    }

    // 打开文件夹,文件夹名称最大长度为WAVE_FILE_NAME_MAX_LENGTH
    lv_path_str_legth = snprintf(lv_buffer, WAVE_FILE_NAME_MAX_LENGTH*2, "%s", dir_name);
    if (lv_path_str_legth < 0)
    {
        TRACE_EXCEPTION("directory name is invalid");
        return NORMAL_ERROR;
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
    lv_spare_length = 2 * WAVE_FILE_NAME_MAX_LENGTH*2 - lv_path_str_legth;

    do
    {
        // 路径置结束符
        *lv_p_file_name   = '\0';

        // 打开文件夹
        lv_dir_to_handle = opendir(lv_buffer);
        if (NULL == lv_dir_to_handle)
        {
            TRACE_EXCEPTION("open directory \"%s\" failed", lv_buffer);
            return NORMAL_ERROR;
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
                    TRACE_EXCEPTION("delete %s failed", lv_buffer);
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

    sync();
    
    return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: descValueFormatToBuffer
//      Input: 
//     Output: 
//     Return: int: 函数执行情况
//Description: 采样值的格式化输出
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     LiuWei       2012-06-26 15:30           Create
//--------------------------------------------------------------------------------
int descValueFormatToBuffer(DESCRIPTION* p_signal_desc, IN_VALUE* p_in_value, char *p_str_buf)
{
    int32 local_int_value=0;
    double local_double_value=0;
    Uint32 local_and_value;
//    char local_value[8];
    char *p_format,tmp_format[16];//,*p_local_ptr;
    int i,str8_size,is_unsigned,modify_flag,norm_flag=0,float_flag=0;     // norm_flag:换算系数标志;   float_flag:浮点原始值标志;
    char const *n_str="%n",*q_str="%q",*t_str="%t";
//    LIST_ITEM *p_list_item;
    
    p_str_buf[0] = '\0';        // 初始化格式输出字符串缓存
    
    p_format = strchr((const char*)p_signal_desc->format,'%');
    if(p_format == NULL)
    {
        TRACE_EXCEPTION("desc_name=\"%s\" desc_format=\"%s\", format not contain %%", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->format);
        return NORMAL_ERROR;
    }

	if( (p_signal_desc->is_unsigned) || (strchr((const char*)p_signal_desc->format,'u') != NULL) )
	{
	    is_unsigned = 1;
	}
	else
	{
	    is_unsigned = 0;
	}
	
	if(p_signal_desc->type == FLOAT_TYPE)
	{
		norm_flag = 1;
		float_flag = 1;
		
		local_double_value = p_in_value->f_value;
	}
	else if(p_signal_desc->type == INT32_TYPE)
	{
       	norm_flag = 1;
       	
       	local_int_value = p_in_value->l_value;
	}
	else if(p_signal_desc->type == INT16_TYPE)
	{
       	norm_flag = 1;
       	
       	if(is_unsigned)
       	{
       	    local_int_value = (Uint16)(p_in_value->i_value);
       	}
       	else
       	{
       	    local_int_value = (int16)(p_in_value->i_value);
       	}
	}
	else if(p_signal_desc->type == INT8_TYPE)
	{
       	norm_flag = 1;
       	
       	if(is_unsigned)
       	{
       	    local_int_value = (Uint8)(p_in_value->c_value);
       	}
       	else
       	{
       	    local_int_value = (int8)(p_in_value->c_value);
       	}
	}
	else if(p_signal_desc->type == NET_ADDR_TYPE)
	{
		is_unsigned = 1;
		
		local_int_value = p_in_value->l_value;
	}	
	else if( (p_signal_desc->type == BITS_TYPE) || (p_signal_desc->type == SOE_TYPE) )
	{
		is_unsigned = 1;
		
		local_int_value = (Uint8)(p_in_value->c_value) & 0x01;
	}
	else            // 变量类型不支持
    {
        TRACE_EXCEPTION("desc_name=\"%s\" desc_type=%d desc_format=\"%s\", type not supported", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->type, p_signal_desc->format);
        return NORMAL_ERROR;        
    }

    if(float_flag)      // 浮点数与整形数保持一致
    {
	    if(is_unsigned)
	    {
	        local_int_value = (Uint32)(rint(local_double_value));
	    }
	    else
	    {
	        local_int_value = (int32)(rint(local_double_value));
	    }
    }
    else
    {
	    if(is_unsigned)
	    {
	        local_double_value = (Uint32)local_int_value;
	    }
	    else
	    {
	        local_double_value = (int32)local_int_value;
	    }
    }
        
	if(norm_flag)       // 需要根据系数修正原始数据
	{
	    modify_flag = 0;
	    
	    if(p_signal_desc->config.d_float.prm > 1e-3)
		{    
			local_double_value = (local_double_value * p_signal_desc->config.d_float.norm) / p_signal_desc->config.d_float.prm;
			modify_flag = 1;
		}
		
        if(strcmp(p_signal_desc->unit,mS_str) == 0)					// 特殊要求:单位为mS时显示为s，值除以1000
        {
        	local_double_value /= 1000.0;
        	modify_flag = 1;
        }
        
        if(modify_flag)
        {
    	    if(is_unsigned)
    	    {
    	        local_int_value = (Uint32)(rint(local_double_value));
    	    }
    	    else
    	    {
    	        local_int_value = (int32)(rint(local_double_value));
    	    }
        }
    }
    
	if((strchr( (const char*)p_format,'f') != NULL) || (strchr((const char*)p_format,'g') != NULL) || (strchr((const char*)p_format,'e') != NULL) )
	{
		sprintf(p_str_buf, p_signal_desc->format, local_double_value);
	}
	else if( (strcmp((const char*)p_format,n_str) == 0) || (p_signal_desc->type == NET_ADDR_TYPE) )	// 扩展的显示格式(网络类型)
	{
		sprintf(p_str_buf,"%03ld.%03ld.%03ld.%03ld", ((Uint32)local_int_value>>24)&0xff, ((Uint32)local_int_value>>16)&0xff, ((Uint32)local_int_value>>8)&0xff, (Uint32)local_int_value&0xff);
	}	
	else if(strchr((const char*)p_format,'u') != NULL)
	{
		sprintf(p_str_buf, p_signal_desc->format, (Uint32)local_int_value);
	}
	else if(strchr((const char*)p_format,'d') != NULL)
	{
		if(is_unsigned)
		{
		    sprintf(p_str_buf, p_signal_desc->format, (Uint32)local_int_value);
		}
		else
		{
		    sprintf(p_str_buf, p_signal_desc->format, (int32)local_int_value);
		}		
	}
	else if( (strchr((const char*)p_format,'x') != NULL) || (strchr((const char*)p_format,'X') != NULL) )
	{
	    strcpy(tmp_format, "0x");
	    strcat(tmp_format, p_signal_desc->format);
	    sprintf(p_str_buf, tmp_format, (Uint32)local_int_value);	            
	}
	else if(strchr((const char*)p_format,'o') != NULL)
	{
	    strcpy(tmp_format, "0");
	    strcat(tmp_format, p_signal_desc->format);
	    sprintf(p_str_buf, tmp_format, (Uint32)local_int_value);
	}
//	else if(strchr(p_signal_desc->format,'s') != NULL)
//	{
//		p_str_buf[0] = '\0';
//		if( (p_signal_desc->list_num) && (local_int_value < p_signal_desc->list_num) )									// 枚举类型输出
//		{
//			p_list_item = getDeviceSettingList(p_signal_desc->list_no);
//			if(p_list_item == NULL) 
//			{
//                TRACE_EXCEPTION("desc_name=\"%s\", p_list_item == NULL", descDesc(p_signal_desc,LANGUAGE_CHINESE));
//                return NORMAL_ERROR;
//			}
//			
//			strcpy(p_str_buf,p_list_item[local_int_value].str_list_value[lcd->language_type]);
//		}
//		else
//		{
//			if(local_long_value & 0x01) strcat(tmp_str,"A");		// 故障选相
//			if(local_long_value & 0x02) strcat(tmp_str,"B");
//			if(local_long_value & 0x04) strcat(tmp_str,"C");
//		}
//    	else
//        {
//            TRACE_EXCEPTION("desc_name=\"%s\" desc_format=\"%s\", list_num=%ld, value=%ld", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->format, p_signal_desc->list_num, local_int_value);
//            return NORMAL_ERROR;
//        }
//	}
	else if(strcmp((const char*)p_format,q_str) == 0)					// 扩展的显示格式(区位码)
	{
		p_str_buf[0] = ((Uint32)local_int_value>>24) & 0xff;
		p_str_buf[1] = ((Uint32)local_int_value>>16) & 0xff;
		p_str_buf[2] = ((Uint32)local_int_value>>8) & 0xff;
		p_str_buf[3] = (Uint32)local_int_value & 0xff;
		p_str_buf[4] = '\0';
	}
	else if(strcmp((const char*)p_format,t_str) == 0)					// 扩展的显示格式(时间类型)
	{
		longSecToManTime((Uint32)local_int_value, p_str_buf);
	}
	else if(strchr((const char*)p_format,'b') != NULL)					// 扩展的显示格式(矩阵类型)
	{
        str8_size = getFormatbValue(p_signal_desc);
        local_and_value = 0;
        for(i=0;i<str8_size;i++)
            local_and_value |= (1<<i);
        
        sprintf(tmp_format,"0x%%%dX",(str8_size+3)/4);
        sprintf(p_str_buf, (const char*)tmp_format, (Uint32)local_int_value&local_and_value);
	}
	else		// 显示格式不支持
    {
        TRACE_EXCEPTION("desc_name=\"%s\" desc_type=%d desc_format=\"%s\", format not supported", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->type, p_signal_desc->format);
        return NORMAL_ERROR;        
    }
	
	return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: setValueFormatToBuffer
//      Input: 
//     Output: 
//     Return: int: 函数执行情况
//Description: 采样值的格式化输出
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     LiuWei       2012-06-26 15:30           Create
//--------------------------------------------------------------------------------
int setValueFormatToBuffer(DESCRIPTION* p_signal_desc, VALUE* p_value, Uint8 lang_type, char *p_str_buf)
{
    int32 local_int_value=0;
    double local_double_value=0;
    Uint32 local_and_value,list_item_index;
    char *p_format,tmp_format[16];
    int i,str8_size,is_unsigned;
    LIST_ITEM *p_list_item;
    char const *n_str="%n",*q_str="%q",*t_str="%t";

    p_str_buf[0] = '\0';        // 初始化格式输出字符串缓存
    
    p_format = strchr((const char*)p_signal_desc->format,'%');
    if(p_format == NULL)
    {
        TRACE_EXCEPTION("set_name=\"%s\" set_format=\"%s\", format not contain %%", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->format);
        return NORMAL_ERROR;
    }

    if( (p_signal_desc->type == INT8_TYPE)
     || (p_signal_desc->type == INT16_TYPE)
     || (p_signal_desc->type == INT32_TYPE)
     || (p_signal_desc->type == FLOAT_TYPE) )
    {
        if(checkFormatString(p_format) < 0)
        {
            TRACE_EXCEPTION("set_name=\"%s\" set_type=%d format=\"%s\", unmatch", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->type, p_format);
            return NORMAL_ERROR;
        }
        
        local_double_value = p_value->value.f_value;
 
        if( strcmp(p_signal_desc->unit,mS_str)==0 )
        {
            local_double_value /= 1000.0;
        }

    	if( (p_signal_desc->is_unsigned) || (strchr((const char*)p_signal_desc->format,'u') != NULL) )
    	{
    	    is_unsigned = 1;
    	}
    	else
    	{
    	    is_unsigned = 0;
    	}

    	if(is_unsigned)
    	{
    	    local_int_value = (Uint32)(rint(local_double_value));
    	}
    	else
    	{
    	    local_int_value = (int32)(rint(local_double_value));
    	}

    	if((strchr( (const char*)p_format,'f') != NULL) || (strchr((const char*)p_format,'g') != NULL) || (strchr((const char*)p_format,'e') != NULL) )
    	{
    		sprintf(p_str_buf, p_signal_desc->format, local_double_value);
    	}
    	else if(strchr((const char*)p_format,'u') != NULL)
    	{
    		sprintf(p_str_buf, p_signal_desc->format, (Uint32)local_int_value);
    	}
    	else if(strchr((const char*)p_format,'d') != NULL)
    	{
    		if(is_unsigned)
    		{
    		    sprintf(p_str_buf, p_signal_desc->format, (Uint32)local_int_value);
    		}
    		else
    		{
    		    sprintf(p_str_buf, p_signal_desc->format, (int32)local_int_value);
    		}		
    	}
    	else if( (strchr((const char*)p_format,'x') != NULL) || (strchr((const char*)p_format,'X') != NULL) )
    	{
    	    strcpy(tmp_format, "0x");
    	    strcat(tmp_format, p_signal_desc->format);
    	    sprintf(p_str_buf, tmp_format, (Uint32)local_int_value);	            
    	}
    	else if(strchr((const char*)p_format,'o') != NULL)
    	{
    	    strcpy(tmp_format, "0");
    	    strcat(tmp_format, p_signal_desc->format);
    	    sprintf(p_str_buf, tmp_format, (Uint32)local_int_value);
    	}
    	else if(strcmp((const char*)p_format,n_str) == 0)                    // 扩展的显示格式(网络类型)
    	{
    		sprintf(p_str_buf,"%03ld.%03ld.%03ld.%03ld", ((Uint32)local_int_value>>24)&0xff, ((Uint32)local_int_value>>16)&0xff, ((Uint32)local_int_value>>8)&0xff, (Uint32)local_int_value&0xff);
    	}   	
    	else if(strcmp((const char*)p_format,q_str) == 0)					// 扩展的显示格式(区位码类型)
    	{
    		p_str_buf[0] = ((Uint32)local_int_value>>24) & 0xff;
    		p_str_buf[1] = ((Uint32)local_int_value>>16) & 0xff;
    		p_str_buf[2] = ((Uint32)local_int_value>>8) & 0xff;
    		p_str_buf[3] = (Uint32)local_int_value & 0xff;
    		p_str_buf[4] = '\0';
    	}
    	else if(strcmp((const char*)p_format,t_str) == 0)					// 扩展的显示格式(时间类型)
    	{
    		longSecToManTime((Uint32)local_int_value, p_str_buf);
    	}
    	else if(strchr((const char*)p_format,'b') != NULL)					// 扩展的显示格式(矩阵类型)
    	{
            str8_size = getFormatbValue(p_signal_desc);
            local_and_value = 0;
            for(i=0;i<str8_size;i++)
                local_and_value |= (1<<i);
            
            sprintf(tmp_format,"0x%%%dX",(str8_size+3)/4);
            sprintf(p_str_buf, (const char*)tmp_format, (Uint32)local_int_value&local_and_value);
    	}
    	else		// 显示格式不支持
        {
            TRACE_EXCEPTION("set_name=\"%s\" set_type=%d set_format=\"%s\", format not supported", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->type, p_signal_desc->format);
            return NORMAL_ERROR;        
        }
    }
    else if(p_signal_desc->type == STRING_TYPE)
    {// 定值内容，允许打印最多16个汉字 20140905
        if(strlen(p_value->value.s_value)>32)
        {
            strncpy(p_str_buf, p_value->value.s_value, 31);
            p_str_buf[31] = '~';
            p_str_buf[32] = '\0';
        }
        else
        {
            strcpy(p_str_buf, p_value->value.s_value);
        }
        
        return NORMAL_SUCCESS;
    }
    else if(p_signal_desc->type == BITS_TYPE)
    {
        local_int_value = (Uint32)(rint(p_value->value.f_value)) & 0x1;
        if(local_int_value == 0)
        {
            strcpy(p_str_buf, "0");
        }
        else
        {
            strcpy(p_str_buf, "1");
        }
        
        return NORMAL_SUCCESS;
    }
    else if( (p_signal_desc->type == FLOAT_LIST_TYPE)
          || (p_signal_desc->type == INT32_LIST_TYPE)
          || (p_signal_desc->type == STRING_LIST_TYPE)
          || (p_signal_desc->type == BIT_LIST_TYPE) )
    {
         // 先得到索引值
        list_item_index = (Uint32)(rint(p_value->value.f_value));  
        if(list_item_index >= p_signal_desc->list_num) list_item_index = 0;

        p_list_item=getDeviceSettingList(p_signal_desc->list_no);
        if(p_list_item == NULL)
        {    
            TRACE_EXCEPTION("set_name=\"%s\", p_list_item == NULL", descDesc(p_signal_desc,LANGUAGE_CHINESE));
            return NORMAL_ERROR;        
        }
        sprintf(p_str_buf, "%s", p_list_item[list_item_index].str_list_value[lang_type]);
    }
    else if(p_signal_desc->type == NET_ADDR_TYPE)
    {
        local_int_value = (Uint32)(rint(p_value->value.f_value));
    	sprintf(p_str_buf,"%ld.%ld.%ld.%ld", ((Uint32)local_int_value>>24)&0xff, ((Uint32)local_int_value>>16)&0xff, ((Uint32)local_int_value>>8)&0xff, (Uint32)local_int_value&0xff);
    }
    else
    {
        TRACE_EXCEPTION("set_name=\"%s\" set_type=\"%d\", type not supported", descDesc(p_signal_desc,LANGUAGE_CHINESE), p_signal_desc->type);
        return NORMAL_ERROR;
    }

    return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: getSubFileHeader
//      Input: FILE* fp
//             Uint8 subfile_index
//     Output: char *p_content
//     Return: int
//Description: 形成复合文件，记录动作相关的报文、定值、通道最大值等关联信息
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     LiuWei        2012-07-02 8:30           Create
//--------------------------------------------------------------------------------
int getSubFileHeader(FILE* fp, Uint8 subfile_index, SUB_FILE_HEADER *p_subfile_header)
{
    Uint8 *p_char,tmp_char=0;
    COMP_FILE_HEADER header;
    SUB_FILE_HEADER *p_file_info;
    int i,ret_val;
    
    if(subfile_index >= SUB_FILE_VALID_NUM)
    {
        TRACE_EXCEPTION("subfile_index(=%d) >= SUB_FILE_MAX_NUM(=%d)", subfile_index, SUB_FILE_VALID_NUM);
        return NORMAL_ERROR;        
    }

    ret_val = getSubFileValid(fp, subfile_index);
    if (ret_val == NORMAL_ERROR)
    {
        TRACE_EXCEPTION("get subfile(=%d) invalid", subfile_index);
        return NORMAL_ERROR;        
    }

    rewind(fp);     // 重设文件流的读写位置为文件开头
        
    // 读取复合文件头部信息
    ret_val = fread(&header, sizeof(COMP_FILE_HEADER), 1, fp);
    if(ret_val != 1)
    {
        TRACE_EXCEPTION("cann't get whole header");
        return NORMAL_ERROR;
    }

    if( (header.lead_flag != 0xEB90) || (header.file_max_num != SUB_FILE_MAX_NUM) )
    {
        TRACE_EXCEPTION("header info of comp file is incorrect, lead_flag=0x%04X, file_num=%d", header.lead_flag, header.file_max_num);
        return NORMAL_ERROR; 
    }
    
    p_file_info = &header.file_info[subfile_index];
    if( (p_file_info->file_addr + p_file_info->file_length) > header.total_length )
    {
        TRACE_EXCEPTION("sub file addr info incorrect, subfile_index=%d, addr=%ld, length=%ld, total=%ld"
                                , subfile_index
                                , p_file_info->file_addr
                                , p_file_info->file_length
                                , header.total_length);
        return NORMAL_ERROR;        
    }
    
    p_char = (Uint8*)p_file_info;
    for(i=0; i<sizeof(SUB_FILE_HEADER); i++)
    {
        tmp_char += *(p_char + i);
    }
    if(tmp_char != 0xFF)
    {
        TRACE_EXCEPTION("sub file header check failed, subfile_index=%d", subfile_index);
        return NORMAL_ERROR;
    }
    
    memcpy(p_subfile_header, p_file_info, sizeof(SUB_FILE_HEADER));
        
    return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: getSubFileContent
//      Input: FILE* fp
//            SUB_FILE_HEADER *p_subfile_header
//     Output: char *p_content
//     Return: int
//Description: 形成复合文件，记录动作相关的报文、定值、通道最大值等关联信息
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     LiuWei        2012-07-02 8:30           Create
//--------------------------------------------------------------------------------
int getSubFileContent(FILE* fp, SUB_FILE_HEADER subfile_header, char *p_content)
{
    int ret_val;
        
    ret_val = fseek(fp, subfile_header.file_addr, SEEK_SET);
    if(ret_val != 0)
    {
        perror("fseek error");
        TRACE_EXCEPTION("fseek setpos fail");
        return NORMAL_ERROR;
    }
    
    ret_val = fread(p_content, 1, subfile_header.file_length, fp);
    if(ret_val != subfile_header.file_length)
    {
        TRACE_EXCEPTION("cann't get whole content of subfile");
        return NORMAL_ERROR;
    }
    
    return NORMAL_SUCCESS;
}

//************************************
// Method:    getSubFileValid
// FullName:  getSubFileValid
// Access:    public 
// Returns:   int
// Qualifier: 获取CMP子文件是否兼容的函数
// Parameter: FILE * fp
// Parameter: Uint8 subfile_index
//************************************
int getSubFileValid(FILE* fp, Uint8 subfile_index)
{
    Uint8 *p_char,tmp_char=0;
    COMP_FILE_HEADER header;
    SUB_FILE_HEADER *p_file_info;
    int i,ret_val,flag=0;
    EVENT_FILE *p_sram_event_file;                  // 指向SRAM的文件指针
    WAVE_FILE *p_sram_wave_file;

    if(subfile_index >= SUB_FILE_VALID_NUM)
    {
        TRACE_EXCEPTION("subfile_index(=%d) >= SUB_FILE_MAX_NUM(=%d)", subfile_index, SUB_FILE_VALID_NUM);
        return NORMAL_ERROR;        
    }

    rewind(fp);     // 重设文件流的读写位置为文件开头

    // 读取复合文件头部信息
    ret_val = fread(&header, sizeof(COMP_FILE_HEADER), 1, fp);
    if(ret_val != 1)
    {
        TRACE_EXCEPTION("cann't get whole header");
        return NORMAL_ERROR;
    }

    if( (header.lead_flag != 0xEB90) || (header.file_max_num != SUB_FILE_MAX_NUM) )
    {
        TRACE_EXCEPTION("header info of comp file is incorrect, lead_flag=0x%04X, file_num=%d", header.lead_flag, header.file_max_num);
        return NORMAL_ERROR; 
    }

    p_file_info = &header.file_info[subfile_index];
    if( (p_file_info->file_addr + p_file_info->file_length) > header.total_length )
    {
        TRACE_EXCEPTION("sub file addr info incorrect, subfile_index=%d, addr=%ld, length=%ld, total=%ld"
            , subfile_index
            , p_file_info->file_addr
            , p_file_info->file_length
            , header.total_length);
        return NORMAL_ERROR;        
    }

    p_char = (Uint8*)p_file_info;
    for(i=0; i<sizeof(SUB_FILE_HEADER); i++)
    {
        tmp_char += *(p_char + i);
    }
    if(tmp_char != 0xFF)
    {
        TRACE_EXCEPTION("sub file header check failed, subfile_index=%d", subfile_index);
        return NORMAL_ERROR;
    }

    switch(subfile_index)
    {
    case SUB_FILE_INDEX_SET:
        p_sram_wave_file = (WAVE_FILE *)sramFileGetContent("wavNof.rpt.f");
        if(p_sram_wave_file==NULL)
        {
            TRACE_EXCEPTION("p_sram_wave_file is NULL in SUB_FILE_INDEX_PSV!\n");
            return -1;
        }
        if (p_file_info->crc_cmp == p_sram_wave_file->header.rec_set_total_num)
        {
            flag = 1;
        } 
        else
        {
            flag = 0;
            TRACE_EXCEPTION("crc_cmp = %lx, rec_set_total_num = %x\n",p_file_info->crc_cmp,p_sram_wave_file->header.rec_set_total_num);
        }
        break;
    case SUB_FILE_INDEX_TRP:
        p_sram_event_file = (EVENT_FILE *)sramFileGetContent("evtTrip.rpt");
        if(p_sram_event_file==NULL)
        {
            TRACE_EXCEPTION("p_sram_event_file is NULL in SUB_FILE_INDEX_TRP!\n");
            return -1;
        }
        if (p_file_info->crc_cmp == p_sram_event_file->header.crc_rpt)
        {
            flag = 1;
        } 
        else
        {
            flag = 0;
            TRACE_EXCEPTION("crc_cmp = %lx, crc_rpt = %lx\n",p_file_info->crc_cmp,p_sram_event_file->header.crc_rpt);
        }
        break;
    case SUB_FILE_INDEX_SEL:
        p_sram_event_file = (EVENT_FILE *)sramFileGetContent("evtSelf.rpt");
        if(p_sram_event_file==NULL)
        {
            TRACE_EXCEPTION("p_sram_event_file is NULL in SUB_FILE_INDEX_SEL!\n");
            return -1;
        }
        if (p_file_info->crc_cmp == p_sram_event_file->header.crc_rpt)
        {
            flag = 1;
        } 
        else
        {
            flag = 0;
            TRACE_EXCEPTION("crc_cmp = %lx, crc_rpt = %lx\n",p_file_info->crc_cmp,p_sram_event_file->header.crc_rpt);
        }
        break;
    case SUB_FILE_INDEX_BIN:
        p_sram_event_file = (EVENT_FILE *)sramFileGetContent("evtBin.rpt");
        if(p_sram_event_file==NULL)
        {
            TRACE_EXCEPTION("p_sram_event_file is NULL in SUB_FILE_INDEX_BIN!\n");
            return -1;
        }
        if (p_file_info->crc_cmp == p_sram_event_file->header.crc_rpt)
        {
            flag = 1;
        } 
        else
        {
            flag = 0;
            TRACE_EXCEPTION("crc_cmp = %lx, crc_rpt = %lx\n",p_file_info->crc_cmp,p_sram_event_file->header.crc_rpt);
        }
        break;
    case SUB_FILE_INDEX_PUL:
        p_sram_event_file = (EVENT_FILE *)sramFileGetContent("evtPul.rpt");
        if(p_sram_event_file==NULL)
        {
            TRACE_EXCEPTION("p_sram_event_file is NULL in SUB_FILE_INDEX_PUL!\n");
            return -1;
        }
        if (p_file_info->crc_cmp == p_sram_event_file->header.crc_rpt)
        {
            flag = 1;
        } 
        else
        {
            flag = 0;
            TRACE_EXCEPTION("crc_cmp = %lx, crc_rpt = %lx\n",p_file_info->crc_cmp,p_sram_event_file->header.crc_rpt);
        }
        break;
    case SUB_FILE_INDEX_MAX:
    case SUB_FILE_INDEX_PSV:
        p_sram_wave_file = (WAVE_FILE *)sramFileGetContent("wavNof.rpt.f");
        if(p_sram_wave_file==NULL)
        {
            TRACE_EXCEPTION("p_sram_wave_file is NULL in SUB_FILE_INDEX_PSV!\n");
            return -1;
        }
        if (p_file_info->crc_cmp == p_sram_wave_file->header.crc_wave)
        {
            flag = 1;
        } 
        else
        {
            flag = 0;
            TRACE_EXCEPTION("crc_cmp = %lx, crc_wave = %lx\n",p_file_info->crc_cmp,p_sram_wave_file->header.crc_wave);
        }
        break;
    default:
        flag = 1;           // 其余情况一律按照有效返回，主要考虑子录播等也会调用改函数，需要注意这类应用所用宏应与标准不冲突；APP暂时不处理，因为子录波也会用
        break;
    }

    if (flag)
    {
        return NORMAL_SUCCESS;
    } 
    else
    {
        return NORMAL_ERROR;
    }
}

//--------------------------------------------------------------------------------
//   Function: regFilesClassInfo
//      Input: FILES_CLASS_DAT *p_file
//             FILES_CLASS_CONTENT *p_info
//     Output: FILES_CLASS_DAT *p_file
//     Return: int
//Description: 注册存储文件类信息。本函数不能重入，应避免不同线程同时调用
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     LiuWei        2013-09-14 14:30          Create
//--------------------------------------------------------------------------------
int regFilesClassInfo(FILES_CLASS_DAT *p_file, FILES_CLASS_CONTENT *p_info)
{
    int info_addr;
        
    info_addr = p_file->header.class_num;
    if (info_addr >= FILES_CLASS_MAX)
    {
        printf("files class reach limit(%d)\n", FILES_CLASS_MAX);
        return NORMAL_ERROR;
    }
    
    p_file->content[info_addr] = *p_info;
    p_file->header.class_num++;
    
    return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: judgeDescSign
//      Input: DESCRIPTION *p_signal_desc
//     Output: null
//     Return: int
//Description: 判断变量有符号还是无符号
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   ZhouJin        2013-10-24 10:15           create 
//--------------------------------------------------------------------------------
int8 judgeDescSign(DESCRIPTION *p_signal_desc)
{
    if (p_signal_desc==NULL)
        return -1; 
    if( (p_signal_desc->is_unsigned) 
     || (strchr((const char*)p_signal_desc->format,'u')!= NULL) 
     || (strchr((const char*)p_signal_desc->format,'x')!= NULL) 
     || (strchr((const char*)p_signal_desc->format,'X')!= NULL) 
     || (strchr((const char*)p_signal_desc->format,'o')!= NULL)  
     || (p_signal_desc->type==NET_ADDR_TYPE))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

//************************************
// Method:    formatDateStr
// FullName:  formatDateStr
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: char * src_str yyyy-mm-rr
// Parameter: char * det_str
// Parameter: Uint8 time_fmt
//************************************
void formatDateStr(char *src_str,char *det_str,Uint8 time_fmt)
{
    char year[5]={0},mon[3]={0},day[3]={0};

    memcpy(year,src_str,4);
    memcpy(mon,src_str+5,2);
    memcpy(day,src_str+8,2);

    switch(time_fmt)
    {
    case 1:		// yyyy/mm/dd
        sprintf(det_str, "%s/%s/%s",year,mon,day);
        break;
    case 2:		// dd-mm-yyyy
        sprintf(det_str, "%s-%s-%s",day,mon,year);
        break;
    case 3:		// dd/mm/yyyy
        sprintf(det_str, "%s/%s/%s",day,mon,year);
        break;
    case 4:		// mm-dd-yyyy
        sprintf(det_str, "%s-%s-%s",mon,day,year);
        break;
    case 5:		// mm/dd/yyyy
        sprintf(det_str, "%s/%s/%s",mon,day,year);
        break;
    default:	// yyyy-mm-dd  默认
        sprintf(det_str, "%s-%s-%s",year,mon,day);
    }
}

//************************************
// Method:    formatHdrTimeStr
// FullName:  formatHdrTimeStr
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: char * src_str
// Parameter: char * det_str
// Parameter: Uint8 time_fmt
//************************************
void formatHdrTimeStr(char *src_str,char *det_str,Uint8 time_fmt)
{
    char data_str[16]={0},data_str2[16]={0};
    char time_str[16]={0};

    strncpy(data_str,src_str,10);
    strncpy(time_str,src_str+10,16);

    formatDateStr(data_str,data_str2,time_fmt);
    sprintf(det_str, "%s%s",data_str2,time_str);
}

//************************************
// Method:    longSecToManTimeWithTimeFmt
// FullName:  longSecToManTimeWithTimeFmt
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: Uint32 tv_sec
// Parameter: char * p_man_time
// Parameter: Uint8 time_fmt
//************************************
void longSecToManTimeWithTimeFmt(Uint32 tv_sec, char* p_man_time,Uint8 time_fmt)
{
    struct tm local_tm;
    char man_time_temp[32];

    localtime_r((const time_t *)&tv_sec, &local_tm);

    sprintf(man_time_temp,"%04u-%02u-%02u %02u:%02u:%02u"
        ,local_tm.tm_year+1900
        ,local_tm.tm_mon+1
        ,local_tm.tm_mday
        ,local_tm.tm_hour
        ,local_tm.tm_min
        ,local_tm.tm_sec);

    formatHdrTimeStr(man_time_temp,p_man_time,time_fmt);

    return;
}

//************************************
// Method:    longSecAndVsecToManTimeWithTimeFmt
// FullName:  longSecAndVsecToManTimeWithTimeFmt
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: Uint32 tv_sec
// Parameter: Uint16 tv_msec
// Parameter: char * p_man_time
// Parameter: Uint8 time_fmt
//************************************
void longSecAndVsecToManTimeWithTimeFmt(Uint32 tv_sec, Uint16 tv_msec,char *p_man_time,Uint8 time_fmt)
{
    char local_buf[32];

    longSecToManTimeWithTimeFmt(tv_sec, p_man_time, time_fmt);

    sprintf(local_buf, ":%03u", tv_msec);
    strcat((char*)p_man_time, (const char*)local_buf);

    return;
}

//************************************
// Method:    HEX_TO_BCD_FLOAT
// FullName:  HEX_TO_BCD_FLOAT
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: float value
// Parameter: Uint8 * Data_TAB
// Parameter: Uint8 m
// Parameter: Uint8 n
//************************************
void HEX_TO_BCD_FLOAT(float value,Uint8 * Data_TAB,Uint8 m,Uint8 n)
{
    double temp_f;
    Uint32 temp_i,i;
    Uint8 temp;
    Uint8 * p_data = Data_TAB;

    temp_f = value;
    for (i=0;i<n;i++)
    {
        temp_f *= 10;
    }
    temp_i = temp_f;
    for (i=0;i<(n+m)/2;i++)				// 先存低字节
    {
        temp = temp_i%100;
        *p_data = ((temp%10) | ((temp/10)<<4));
        p_data++;
        temp_i /= 100;
    }
    if ((n+m)%2)						// 落单的最后一个字节单独处理
    {
        temp = temp_i%10;
        *p_data = (temp%10);
    }

}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                                                  CRC32 IEEE 802.3                                             //
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//采用CRC-32-IEEE 802.3定义的多项式：
//X32+X26+X23+X22+X16+X12+X11+X10+X8+X7+X5+X4+X2+X+1
//来计算文件的CRC-32检验码。
//如果为非32位系统，需修改为32位的整数类型
static Uint32 CRC_32_Tbl[256];//用来保存码表

//--------------------------------------
//GenCrc32Tbl函数动态生成CRC-32的预置码表
void GenCrc32Tbl(void)
{
    Uint32 CRC;           //int的大小默认是32位
    int i,j;
    for(i=0; i<256;++i)
    {
        CRC=i;
        for(j=0;j<8;++j)
        {//这个循环实际上就是用"计算法"来求取CRC的校验码
            if(CRC&1)
                CRC=(CRC>>1)^0xEDB88320;
            else //0xEDB88320就是CRC-32多项表达式的值。CRC32是数据流的低位先计算，所以多项式因子的高/低位对调，CRC32由0x04C11DB7变为0xEDB88320
                //CRC-32-IEEE 802.3定义的多项式的翻转表示方法
                CRC>>=1;
        }
        CRC_32_Tbl[i]=CRC;
    }
}

//--------------------------------------
// CalcCRC32函数计算文件的CRC-32校验码
Uint32 CalcCRC32File(void *DataBuff,Uint32 BufLen)
{//DataBuff是指向文件数据缓冲区的指针，BufLen是文件内容的长度
    Uint32 CRC32=0xffffffff; //设置初始值
    Uint32 i;

    for (i=0; i<BufLen; ++i)
        CRC32 = CRC_32_Tbl[(CRC32^((Uint8 *)DataBuff)[i]) & 0xff] ^ (CRC32>>8); 

    return CRC32;
}

Uint32 CalcCRC32Block(void *DataBuff,Uint32 BufLen, Uint32 CRC_REC)
{
    Uint32 CRC32=CRC_REC; //设置初始值
    Uint32 i=0;

    for (i=0; i<BufLen; ++i)
        CRC32 = CRC_32_Tbl[(CRC32^((Uint8 *)DataBuff)[i]) & 0xff] ^ (CRC32>>8); 

    return CRC32;
}
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

