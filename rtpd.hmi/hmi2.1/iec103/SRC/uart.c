/**********************************************************************
* FileName:                    uart.c
*
* Hardware:                    NR1101-3
*                              
* Description:                 串口链路层
*                              
* Author:                      Fengyadong, Nari-Relays
*                              
* History:                     07.9.20
*                              
* Version:                     2.0
*
* Rev History:  
*       <Author>        <Data>        <Version>        <Description>
*     ZhangHongbo      2006/11/11       2.00             Created
**********************************************************************/

#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <termios.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <math.h>

#include "uapcslave.h"
#include "HMISub.h"
#include "listbuf.h"
#include "fd103.h"
#include "uart.h"
#include "Iec103.h"

extern APP103 app103[];

struct UART uart[3];
static unsigned char frameCheckSum(unsigned char *ptr,unsigned char n);
static void procFixFrame(struct UART * dp,unsigned char * buf);
static void procVarFrame(struct UART * dp,unsigned char * buf);
static int  checkFixFrame(unsigned char *buffer);
static int  checkVarFrame(unsigned char *buffer);
static void sendVarFrame(struct UART *dp,unsigned char funcode,unsigned char *asdu,int asdu_len);
static void sendFixFrame(struct UART *dp,unsigned char ctr);
static void frameAsdu50(struct UART *dp);
static void frameAsdu10(struct UART *dp);
static void readUartData(FD103 *dp);
int handleUartGI(struct UART *dp);

#if defined(OMAP_CPU_TYPE) || defined(P1010_CPU_TYPE)
static int uartSet(struct UART *dp)
{
    RS485_SET_ARG arg;

    if (dp->protocol==RS485_103)
    {
        ;
    }
    else      // DNP30规约、MODBUS规约由其他进程处理
    {
        if (dp->com_fd > 0)
        {
            delFd103Node(dp->com_fd);
            close(dp->com_fd);
            dp->com_fd = -1;
        }
        dp->last_baudrate=dp->baudrate;
        dp->last_protocol=dp->protocol;
        return 0;
    }

    // 根据定值参数初始化串口
    if(dp->com_fd < 0)
    {
        if(dp->app103 == &app103[RS485A]) dp->com_fd = open("/dev/rs485_1",O_RDWR); //RS485A
        else if(dp->app103 == &app103[RS485B]) dp->com_fd = open("/dev/rs485_2",O_RDWR); //RS485B
		if(dp->com_fd < 0)
	    {
	        perror("IEC103 SYS: uart.c open()");
	        return -1;
	    }
        dp->wr_fd  = dp->com_fd;// 对于RS485A,RS485B而言,读写fd为相同的
		addFd103Node(dp->com_fd, (void *)readUartData, dp, ACTIVE_NOW);
    }
    if((dp->baudrate != dp->last_baudrate) || (dp->protocol != dp->last_protocol))
    {
    	dp->last_baudrate=dp->baudrate;
    	dp->last_protocol=dp->protocol;
    	arg.baud_rate = dp->baudrate;
	    if(dp->protocol == RS485_103) arg.parity=2;
	    else arg.parity=0;
    	if(ioctl(dp->com_fd, 0x6503, &arg) < 0)
    	{
    		PRINT_ERR_IEC103("ioctl(0x6503) failed!");
    		return -1;
    	}
    }
    return 0;
}

#else
static int uartSet(struct UART *dp)
{
    char *port_name;
    struct termios port_ts;
    struct timespec lv_elapse_time;

    if (dp->protocol==RS485_103)
    {
        ;
    }
    else      // DNP30规约、MODBUS对下规约由其他进程处理
    {
        if (dp->com_fd > 0)
        {
            delFd103Node(dp->com_fd);
            close(dp->com_fd);
            dp->com_fd = -1;
        }
        dp->last_baudrate=dp->baudrate;
        dp->last_protocol=dp->protocol;
        return 0;
    }

    if((dp->baudrate == dp->last_baudrate) && (dp->protocol == dp->last_protocol)) return 0;
    dp->last_baudrate=dp->baudrate;
    dp->last_protocol=dp->protocol;

    // 等待500ms后打开
    lv_elapse_time.tv_sec  = 0;
    lv_elapse_time.tv_nsec = 500000000;
    nanosleep(&lv_elapse_time, NULL);

    // 根据定值参数初始化串口
    if     (dp->app103 == &app103[RS485A]) port_name = "/dev/ttyS3";    //RS485A
    else if(dp->app103 == &app103[RS485B]) port_name = "/dev/ttyS1";    //RS485B
    else   return -1;

    if (dp->com_fd > 0)
    {
        close(dp->com_fd);
        delFd103Node(dp->com_fd);
        dp->com_fd = -1;
    }

    dp->com_fd = open(port_name,O_RDWR|O_NOCTTY|O_NDELAY);
    dp->wr_fd  = dp->com_fd;// 对于RS485A,RS485B而言,读写fd为相同的
    if(dp->com_fd < 0)
    {
        perror("IEC103 SYS: uart.c open()");
        return -1;
    }

    tcgetattr(dp->com_fd,&port_ts);
    port_ts.c_iflag &= ~(BRKINT|IGNPAR|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL|IUCLC|IXON|IXOFF|IXANY);
    port_ts.c_iflag |= (IGNBRK|INPCK);
    port_ts.c_oflag &= ~(OPOST|OLCUC|ONLCR|OCRNL|ONOCR|ONLRET|OFILL|OFDEL|NLDLY|CRDLY|TABDLY|BSDLY|VTDLY|FFDLY);
    port_ts.c_cflag &= ~(CBAUD|CSIZE|CSTOPB|HUPCL|PARODD|CRTSCTS);
    port_ts.c_cflag |= (convBaud(dp->baudrate)|CS8|CREAD|CLOCAL);
    port_ts.c_lflag &= ~(ISIG|ICANON|ECHO|ECHOE|ECHOK|ECHONL|ECHOCTL|ECHOPRT|ECHOKE|TOSTOP|IEXTEN);
    port_ts.c_lflag |= (NOFLSH);
    port_ts.c_cc[VMIN] = 0;
    port_ts.c_cc[VTIME] = 1;

    if(dp->protocol==RS485_103)
    {
        port_ts.c_cflag |= PARENB;
        port_ts.c_cflag &= ~PARODD;
    }
    else                                     // 默认无校验
        port_ts.c_cflag &= ~PARENB;
    
    if(tcsetattr(dp->com_fd,TCSANOW,&port_ts)) perror("IEC103 SYS: uart set port attribute error");

    // tcflush() 丢弃要写入 引用的对象,但是尚未传输的数据,或者收到但是尚未读取的数据,取决于 queue_selector 的值:
    // TCIFLUSH: 刷新收到的数据但是不读
    // TCOFLUSH: 刷新写入的数据但是不传送
    // TCIOFLUSH: 同时刷新收到的数据但是不读，并且刷新写入的数据但是不传送
    tcflush(dp->com_fd,TCIOFLUSH);
    addFd103Node(dp->com_fd, (void*)readUartData, dp, ACTIVE_NOW);

    return 0;
}
#endif

//************************************
//   Function: uartSetTimeTask
//      Input: 
//     Output: 
//     Return: 
//Description: 如果是本进程使用的串口规约，没有打开串口，则再次调用uartSet设置串口；
//             防止修改串口规约时，一个进程没有关掉串口，另外一个进程打开串口失败，造成无法通讯
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  LiDewen      2012-07-04 13:45           create
//************************************
void uartSetTimeTask(void)
{
    int i;
    
    for(i=0;i<2;i++)
    {
        if (uart[i].protocol==RS485_103)
        {
            if (uart[i].com_fd < 0)
            {
                uartSet(&uart[i]);
            }
        }
    }
    
    return;
}

// 接收到的是短帧,回给后台可能是短帧也可能是长帧
static void procFixFrame(struct UART* dp,unsigned char* buf)
{
    char control = buf[1];
    char new_fcb;
    unsigned char asdu[300];
    int  asdu_len;

    dp->app103->active = 1;
    dp->timeout = 0;

    if(control&FCV)
    {
        new_fcb = control&FCB;
        if(new_fcb==dp->fcb)    //receive the same message again
        {
            usleep(dp->delay_time);
            write(dp->wr_fd,dp->send_buf,dp->send_length);
            return;
        }
        else dp->fcb = new_fcb;
    }
    
    switch(control&0x0f)
    {
        case    CALLDATA2:
        {
            if (pIec103->en_uart_telemeter == 1)
                frameAsdu50(dp);
            else if (pIec103->en_uart_telemeter == 2)
                frameAsdu10(dp);
            asdu_len = getAsdu2(dp->app103,(char*)asdu);
            if(asdu_len>0)
                sendVarFrame(dp,M_REP_DATA,asdu,asdu_len);
            else
            {
                //无二级数据，有总召标志或者有一级数据
                if ((hasAsdu1(dp->app103))||(dp->app103->gi_flag))
                {
                    sendFixFrame(dp,SETACD(M_REP_NODA));
                } 
                else
                {
                    sendFixFrame(dp,M_REP_NODA);
                }
            }
        }
        break;
        case    CALLDATA1:
        {
            //有总召标志，无一级数据或者该数据优先级低于总召优先级
            if((dp->app103->gi_flag)&&
               ((dp->app103->l1_list_buf->buf_num==0)||
                ((dp->app103->l1_list_buf->buf_num>0)&&(dp->app103->l1_list_buf->cur_prio>FUNGI))))
            {
                if(handleUartGI(dp)==1)
                {
                    //报文已经发送的情况下，直接退出，不再发送其它报文
                    break;
                }
            }
            asdu_len = getAsdu1(dp->app103,(char*)asdu);

            if(asdu_len>0)
                sendVarFrame(dp,M_REP_DATA,asdu,asdu_len);
            else
                sendFixFrame(dp,M_REP_NODA);
        }
        break;
        case    RESTART:
        case    RESETLINK:
        {
            dp->fcb = 0;
            if( (control&0x0f)==RESTART )
            {
                pthread_mutex_lock(&(dp->app103->l1_mutex));
                delListBuflAll(dp->app103,dp->app103->l1_list_buf);
                pthread_mutex_unlock(&(dp->app103->l1_mutex));

                pthread_mutex_lock(&(dp->app103->l2_mutex));
                delListBuflAll(dp->app103,dp->app103->l2_list_buf);
                pthread_mutex_unlock(&(dp->app103->l2_mutex));
                
                // 复位通信时，编辑定值区号等于当前运行定值区号
                dp->app103->edit_set_section_modified = 0;
                dp->app103->edit_set_section = pIec103->sys_to_app.p_settinggrps->current_section;
                
                //清除总召标志
                dp->app103->gi_flag = 0;
                dp->app103->gi_index = 0;
                dp->app103->gi_step_index = 0;

            }
            sendFixFrame(dp,M_CON_CONF);
            startupReport(dp->app103,control);
        }
        break;
        case    CALLLINKSTA:
        {
            if(hasAsdu1(dp->app103)||(dp->app103->gi_flag))
                sendFixFrame(dp,SETACD(M_REP_LSTA));
            else
                sendFixFrame(dp,M_REP_LSTA);
        }
        break;
        default:
            PRINT_ERR_IEC103("serial function does't work");
        break;
    }   

}

//--------------------------------------------------------------------------------
//   Function: procVarFrame
//      Input:
//     Output:
//     Return:
//Description: 接收到的是长帧,回给后台一定是短帧
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-11-30 20:00     修正长帧只处理SENDDATA而未处理召唤一级、二级数据的问题
//                                       修正SENDDATA时直接回无数据的bug
//--------------------------------------------------------------------------------
static void procVarFrame(struct UART * dp,unsigned char * buf)
{
    char control = buf[4];
    char new_fcb;
    
    dp->app103->active = 1;
    dp->timeout = 0;

    if(control&FCV) 
    {
        new_fcb = control&FCB;
        if(new_fcb==dp->fcb)    //receive the same message again
        {
            usleep(dp->delay_time);
            write(dp->wr_fd,dp->send_buf,dp->send_length);
            return;
        }
        else dp->fcb = new_fcb;
    }
    
    if((control&0x0f)==SENDDATA_NACK)
        sendToAppFifo((char*)buf+6,buf[1]-2,dp->app103->port);
//      procAsdu(dp->app103,(struct ASDU*)(buf+6),buf[1]-2);
    else //if((control&0x0f)==SENDDATA)
    {
//        sendFixFrame(dp,M_CON_CONF);
        sendToAppFifo((char*)buf+6,buf[1]-2,dp->app103->port);
//        procAsdu(dp->app103,(struct ASDU*)(buf+6),buf[1]-2);
        if(hasAsdu1(dp->app103)||(dp->app103->gi_flag))
            sendFixFrame(dp,SETACD(M_CON_CONF));
        else
            sendFixFrame(dp,M_CON_CONF);
    }

    
    return;
}

static unsigned char frameCheckSum(unsigned char *ptr,unsigned char n)
{
    unsigned char sum=0;
    unsigned char i=0;
    
    for(;i<n;i++) sum += ptr[i];
        
    return sum;
}

static int checkFixFrame(unsigned char *buffer)
{
    if( (frameCheckSum(buffer+1,2)==buffer[3])
     && (buffer[4]==0x16) )
        return 1;
    
    return 0;
}

static int checkVarFrame(unsigned char *buffer)
{
   if( (buffer[buffer[1]+5]==0x16)
     &&(frameCheckSum(buffer+4,buffer[1])==buffer[buffer[1]+4]))
        return 1;

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: readUartData
//      Input: FD103 *dp :
//     Output: FD103 *dp :
//     Return: void
//Description: UART接收处理
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-11-30 20:00     修正数据删除可能死循环的bug,保证至少删除一个字节
//                                       优化检测报文校验程序
//--------------------------------------------------------------------------------
static void readUartData(FD103 *dp)
{
    int i,length,asdu_len;
    struct UART* p_uart;
    
    p_uart = (struct UART*)(dp->arg);
    
    length = read(dp->fd,dp->buf+dp->rd_cursor,sizeof(dp->buf)-dp->rd_cursor);
    if(length<=0) 
    {
        perror("IEC103 SYS: uart read");
        return;
    }
    p_uart->recv_data++;
    writeOutVarVal(&(p_uart->recv_data));
    
    dp->rd_cursor += length;

    if(p_uart->protocol==RS485_103)
    {
//        printf("uart \n");
//        for(i=0;i<dp->rd_cursor;i++)
//            printf("%02x,",dp->buf[i]);
//        printf("\n\n");
//
        while(dp->rd_cursor>=5)
        {
            if(dp->buf[0]==0x68)
            {
                // 先判断字节1、2是否相等及第三字节是否是0x68
                if ((dp->buf[1] != dp->buf[2]) || (0x68 != dp->buf[3]) || ((Uint8)(dp->buf[1]) > 249u))
                {
                    goto Error;
                }

                asdu_len = dp->buf[1]+6;
                if(dp->rd_cursor>=asdu_len)     //Variable Frame process
                {
                    if(checkVarFrame((Uint8*)dp->buf))
                    {
                        if(dp->buf[4]&PRM)
                        {
                            p_uart->recv_frame_num++;
                            writeOutVarVal(&(p_uart->recv_frame_num));
                            if( (dp->buf[5]==p_uart->com_addr)
                             || (dp->buf[5]==0xFF) )
                            {
                                procVarFrame(p_uart,(Uint8*)dp->buf);
                                p_uart->recv_addr_num++;
                                writeOutVarVal(&(p_uart->recv_addr_num));
                            }
                        }
                        dp->rd_cursor -= asdu_len;
                        memmove(dp->buf,dp->buf+asdu_len,dp->rd_cursor);
                    }
                    else
                    {
                        goto Error;
                    }
                }
                else break;
            }
            else if(dp->buf[0]==0x10)
            {
                if(checkFixFrame((Uint8*)dp->buf))
                {
                    if(dp->buf[1]&PRM)
                    {
                        p_uart->recv_frame_num++;
                        writeOutVarVal(&(p_uart->recv_frame_num));
                        if( (dp->buf[2]==p_uart->com_addr)
                         || (dp->buf[2]==0xFF) )
                        {
                            procFixFrame(p_uart,(Uint8*)dp->buf);
                            p_uart->recv_addr_num++;
                            writeOutVarVal(&(p_uart->recv_addr_num));
                        }
                    }
                    dp->rd_cursor -= 5;
                    memmove(dp->buf,dp->buf+5,dp->rd_cursor);
                }
                else
                {
                    goto Error;
                }
            }
            else
            {
Error:
                #ifdef DEBUG
                    PRINT_ERR_IEC103("uart 103 unexpected data");
                #endif
                for(i=1;i<dp->rd_cursor;i++)
                {
                    if( (dp->buf[i]==0x10)
                     || (dp->buf[i]==0x68) )
                    {
//                        memmove(dp->buf,dp->buf+i,dp->rd_cursor-i);
                        break;
                    }
                }

                // 保证至少删除一个字节
                dp->rd_cursor -= i;
                memmove(dp->buf,dp->buf+i,dp->rd_cursor);
            }
        }
    }
    else         // 不支持的通讯协议
        ;
    
    return;
}


// 串口发送变长长帧
static void sendVarFrame(struct UART *dp,unsigned char funcode,unsigned char *asdu,int asdu_len)
{
    unsigned char control = funcode;
    
    //判一下是否有总召标志
    if(hasAsdu1(dp->app103)||(dp->app103->gi_flag)) control = SETACD(control);
    dp->send_buf[0] = 0x68;
    dp->send_buf[1] = asdu_len + 2;
    dp->send_buf[2] = asdu_len + 2;

    dp->send_buf[3] = 0x68;
    dp->send_buf[4] = control;
    dp->send_buf[5] = dp->com_addr;
    memcpy(dp->send_buf+6,asdu,asdu_len);
    dp->send_buf[6+asdu_len] = frameCheckSum(dp->send_buf+4,dp->send_buf[1]);
    dp->send_buf[7+asdu_len] = 0x16;
    dp->send_length = asdu_len + 8;
    
    usleep(dp->delay_time);
    write(dp->wr_fd,dp->send_buf,dp->send_length);
    
    dp->send_frame_num++;
    writeOutVarVal(&(dp->send_frame_num));
}

// 串口发送定长短帧
static void sendFixFrame(struct UART *dp,unsigned char ctrl)
{
    dp->send_buf[0] = 0x10;
    dp->send_buf[1] = ctrl;
    dp->send_buf[2] = dp->com_addr;
    dp->send_buf[3] = dp->send_buf[1] + dp->send_buf[2];
    dp->send_buf[4] = 0x16;
    dp->send_length = 5;

    usleep(dp->delay_time);
    write(dp->wr_fd, dp->send_buf, dp->send_length);

    dp->send_frame_num++;
    writeOutVarVal(&(dp->send_frame_num));
}
//************************************
// Method:    frameAsdu50
// FullName:  frameAsdu50
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: UART * dp
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  HouXiandong      2011-10-25 23:00    增加ASDU50遥测上送，只支持串口，链路层处理，且二级数据在没有其他二级报文的情况下一直回遥测，没有周期上送，
//                                       保留通用分类服务上送二级数据（考虑兼容远方操作方案）
//************************************
void frameAsdu50(struct UART *dp)
{
    Uint32 i,item_cnt=0,local_count=0,item_count=0,frame_flag=0,fun_flag=0;
    int local_int_value=0;
    double local_double_value;
    ASDU50_A local_asdu50_a;
    DESCRIPTION *p_signal_desc;
    Uint8 local_ov_bit,local_er_bit,send_value[8];
    int buf_size=0;
    IN_VALUE *p_in_value;
    char temp_buf[256];

//  if(pIec103->en_uart_telemeter == 0)    return;                  // 通过控制字确认是否需要使用ASDU50上送
    if(pIec103->telemeter_refer_table->num == 0)    return;         // 没有遥测数据的立即返回
    if(pIec103->mon_block_state)    return;                         // 监视方向闭锁立即返回
    if(dp->app103->l2_list_buf->buf_num == 0)                       // 有二级数据的情况下，不形成遥测数据，因为要保证发送的是实时遥测数据
    {
        if( (pIec103->telemeter_valid_num==0) || (dp->app103->active==0) )
        {
            return;
        }

        buf_size = sizeof(ASDU50_A);
        frame_flag = 0;
        for (i=0;i<pIec103->telemeter_refer_table->num;i++)    // 遍历看是否需要使用默认点号，此处的策略是只识别第一个有效条目的点号，不考虑其他情况
        {
            if(pIec103->p_telemeter_ctrl_value[i] == 0) continue;
            if(pIec103->p_telemeter_fun_value[i])
            {
                fun_flag = 1;
            } 
            else
            {
                fun_flag = 0;
            }
            break;
        }
    
        for(i=0;i<pIec103->telemeter_refer_table->num;i++)
        {
            if (pIec103->p_telemeter_ctrl_value[i]==0) continue;
            
            if(frame_flag == 0)                            // 考虑分帧情况，fun和inf号要变化，但是使用每组的第一个
            {
                // 此处有可能出现第一个条目配置了，但是后面的条目没有配置的情况，此情况不予考虑。应用人员应保证配置情况情况一致
                if(fun_flag)
                {
                    local_asdu50_a.fun  = pIec103->p_telemeter_fun_value[i];
                    local_asdu50_a.inf  = pIec103->p_telemeter_inf_value[i];
                } 
                else                                       // 按照规约推荐使用fun=0x01,inf=0x5c是否需要配置？参照低压保护，固定，但是需要显示配置，因为要生成点号
                {
                    local_asdu50_a.fun  = (0x01+(item_count+0x5c)/256) & 0xff;
                    local_asdu50_a.inf  = (0x5c+item_count) & 0xff;
                }
                frame_flag = 1;
            }
            item_cnt++;
            item_count++;
            
            p_signal_desc = pIec103->telemeter_description[i];
            if(p_signal_desc==NULL) return;
            
            p_in_value = getInVarVal(pIec103->p_telemeter_value[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("p_telemeter_value getInVarVal NULL");
                return;
            }
            
            local_double_value = 0;
            
            if( (p_signal_desc->type == INT32_TYPE) 
                || (p_signal_desc->type == INT16_TYPE)
                || (p_signal_desc->type == INT8_TYPE) )
            {
                // 自己取值
                if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                
                local_double_value = local_int_value;
                
                // 遥测置数，NR1000平台浮点数已经转为定点，正常时CPU收到值为整型原始值。遥测置数送来的是浮点有名值
                if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[i] )
                {
                    if(strchr(p_signal_desc->format,'f'))
                    {
                        local_double_value = pIec103->p_test_telemeter_value[i];
                    }
                    else
                    {
                        local_int_value = pIec103->p_test_telemeter_value[i];
                        local_double_value = local_int_value;
                    }
                }
                else if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) // 非遥测置数,得到的是原始值，转换成有名值;
                {
                    local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                }
            }
            else if(p_signal_desc->type == FLOAT_TYPE)
            {
                // 自己取值
                local_double_value = p_in_value->f_value;
                // 遥测置数
                if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[i] )
                {
                    local_double_value = pIec103->p_test_telemeter_value[i];
                }
                else if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                {
                    local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                }
            }
            else 
            {
                item_cnt--;
                item_count--;
                local_count++;
                if(local_count<pIec103->telemeter_valid_num)
                    continue;
            }
            
            local_ov_bit = 0;
            local_er_bit = 0;
            
            // 上送
            if(local_count<pIec103->telemeter_valid_num)
            {
                // 有名值，转化为AD值
                if (((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)>=(-0.001))
                    && ((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)<=0.001))
                {
                    local_int_value = 0;
                    local_er_bit = 1;
                }
                else
                {
                    // 注：经过《南瑞继保遥测通信规范》评审，规定应用人员在配置max和min时，按照规范中内容配置：
                    // max对应码值为4095，min对应码值为0,2*min-max对应-4095，ov位按照x<2*min-max 和 x>max 判定
                    if((local_double_value > p_signal_desc->config.d_float.max))
                    {
                        local_double_value = p_signal_desc->config.d_float.max;
                        local_ov_bit = 1;
                    }
                    
                    if(local_double_value < (2 * p_signal_desc->config.d_float.min - p_signal_desc->config.d_float.max))
                    {
                        local_double_value = p_signal_desc->config.d_float.min;
                        local_ov_bit = 1;
                    }
                    
                    local_double_value = (local_double_value-p_signal_desc->config.d_float.min)
                                        *4095/(p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min);
                    local_int_value = local_double_value;
                }
                
                send_value[0] = (local_int_value<<3)&0xF8;
                send_value[1] = (local_int_value>>5)&0xFF;
                
                // 如果超过范围，则置溢出位bit0
                if(local_ov_bit==1)
                {
                    send_value[0] |= 0x01;
                }
                
                // 如果最大值、最小值配为0，则置被测值无效位bit1
                if(local_er_bit==1)
                {
                    send_value[0] |= 0x02;
                }
                
                memcpy(temp_buf+buf_size,send_value,2);
                buf_size += 2;
                
                local_count++;
            }
            
            if( (item_cnt>=120) || ((local_count>=pIec103->telemeter_valid_num)&&item_cnt) )    // 串口支持上送(254-6-6-2)/2=120  
            {
                local_asdu50_a.type = 0x32;
                local_asdu50_a.vsq  = item_cnt & 0x7f;                                          // 不超过128个，因为最高位为0
                if(*(pIec103->p_comm_test_enable))
                {
                    local_asdu50_a.cot  = 0x07;                                                 // 不考虑个别，没有置数的情况，默认是都可以置数
                } 
                else
                {
                    local_asdu50_a.cot  = 0x02;
                }
                local_asdu50_a.com_addr  = dp->com_addr;
                
                memcpy(temp_buf+0,&local_asdu50_a,sizeof(ASDU50_A));
                
                addL2ListBufWithCheck(dp->app103,temp_buf,buf_size);
                
                // 为下帧数据做准备
                item_cnt = 0;
                buf_size = sizeof(ASDU50_A);
                frame_flag = 0;
            }
        }
    }
    return;
}

// 串口发送通用分类服务遥测
// 根据客户端类型不同，发送的报文可能不同，因此准备两个缓存(带品质描述的被测值和浮点型)
void frameAsdu10(struct UART *dp)
{
    Uint32 i,j,item_cnt=0,ngd_count=0,local_count=0;
    int local_int_value=0;
    float local_float_value=0.0;
    double local_double_value;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    DESCRIPTION *p_signal_desc;
    Uint8 local_ov_bit,local_er_bit,send_value[8];
    int buf_size=0,buf_size2=0;
    IN_VALUE *p_in_value;
    char temp_buf[256],temp_buf2[256];
    Uint32 const *lv_p_data;

    if(pIec103->mon_block_state)
    {
        return;                         // 监视方向闭锁立即返回
    }

    if(pIec103->telemeter_refer_table->num == 0)    
    {
        return;         // 没有遥测数据的立即返回
    }
    
    if (pIec103->telemeter_valid_num == 0)
    {
        return;
    }
    
    if(dp->app103->l2_list_buf->buf_num != 0)
    {
        return;
    }
    
    buf_size = sizeof(ASDU10_A);
    buf_size2 = buf_size;
    
    for(i=0;i<pIec103->telemeter_refer_table->num;i++)
    {
        if (pIec103->p_telemeter_ctrl_value[i]==0) continue;
        
        item_cnt++;
        local_asdu10_b.gin_l = LSB(pIec103->p_telemeter_gin_value[i]);
        local_asdu10_b.gin_h = MSB(pIec103->p_telemeter_gin_value[i]);
        local_asdu10_b.kod = 0x01;
        
        local_asdu10_b.gdd_type = 12;   // 带品质描述的被测值
        local_asdu10_b.gdd_size = 0x02;
        local_asdu10_b.gdd_num = 0x01;
        memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
        buf_size += sizeof(ASDU10_B);
        
        local_asdu10_b.gdd_type = 7;   // R32.23
        local_asdu10_b.gdd_size = 0x04;
        local_asdu10_b.gdd_num = 0x01;
        memcpy(temp_buf2+buf_size2,&local_asdu10_b,sizeof(ASDU10_B));
        buf_size2 += sizeof(ASDU10_B);
        
        p_signal_desc = pIec103->telemeter_description[i];
        if(p_signal_desc==NULL) continue;

        p_in_value = getInVarVal(pIec103->p_telemeter_value[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telemeter_value getInVarVal NULL");
            continue;
        }
        
        local_double_value = 0;
        
        if( (p_signal_desc->type == INT32_TYPE) 
         || (p_signal_desc->type == INT16_TYPE)
         || (p_signal_desc->type == INT8_TYPE) )
        {
            if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }
            
            local_double_value = local_int_value;

            // 遥测置数，NR1000平台浮点数已经转为定点，正常时CPU收到值为整型原始值。遥测置数送来的是浮点有名值
            if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[i] )
            {
                if(strchr(p_signal_desc->format,'f'))
                {
                    local_double_value = pIec103->p_test_telemeter_value[i];
                }
                else
                {
                    local_int_value = pIec103->p_test_telemeter_value[i];
                    local_double_value = local_int_value;
                }
            }
            else if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) // 非遥测置数,得到的是原始值，转换成有名值;
            {
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
        }
        else if(p_signal_desc->type == FLOAT_TYPE)
        {
            local_double_value = p_in_value->f_value;
            // 遥测置数
            if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[i] )
            {
                local_double_value = pIec103->p_test_telemeter_value[i];
            }
            else if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
        }
        else
        {
            buf_size -= sizeof(ASDU10_B);
            buf_size2 -= sizeof(ASDU10_B);
            
            item_cnt--;
            local_count++;
            if(local_count<pIec103->telemeter_valid_num)
                continue;
        }
        
        local_float_value = local_double_value;
        local_ov_bit = 0;
        local_er_bit = 0;
        
        if(local_count<pIec103->telemeter_valid_num)
        {
            // 带品质描述的被测值类型缓存处理
            // 有名值，转化为AD值
            if (((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)>=(-0.001))
                && ((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)<=0.001))
            {
                local_int_value = 0;
                local_er_bit = 1;
            }
            else
            {
                // 注：经过《南瑞继保遥测通信规范》评审，规定应用人员在配置max和min时，按照规范中内容配置：
                // max对应码值为4095，min对应码值为0,2*min-max对应-4095，ov位按照x<2*min-max 和 x>max 判定
                if((local_double_value > p_signal_desc->config.d_float.max))
                {
                    local_double_value = p_signal_desc->config.d_float.max;
                    local_ov_bit = 1;
                }

                if(local_double_value < (2 * p_signal_desc->config.d_float.min - p_signal_desc->config.d_float.max))
                {
                    local_double_value = p_signal_desc->config.d_float.min;
                    local_ov_bit = 1;
                }
                
                local_double_value = (local_double_value-p_signal_desc->config.d_float.min)
                                    *4095/(p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min);
                local_int_value = local_double_value;
            }
            
            send_value[0] = (local_int_value<<3)&0xF8;
            send_value[1] = (local_int_value>>5)&0xFF;
            
            // 如果超过范围，则置溢出位bit0
            if(local_ov_bit==1)
            {
                send_value[0] |= 0x01;
            }
            
            // 如果最大值、最小值配为0，则置被测值无效位bit1
            if(local_er_bit==1)
            {
                send_value[0] |= 0x02;
            }
            
            memcpy(temp_buf+buf_size,send_value,2);
            buf_size += 2;
            
            // 浮点型缓存处理
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++)
            {
                send_value[j] = ((*lv_p_data) >> (j * 8)) & 0xff;//*((char*)(&local_float_value)+local_asdu10_b.gdd_size*local_asdu10_b.gdd_num-1-j);
            }
            memcpy(temp_buf2+buf_size2,send_value,4);
            buf_size2 += 4;
            
            local_count++;
        }
        
        if( (item_cnt>=16) || ((local_count>=pIec103->telemeter_valid_num)&&item_cnt) )     // UDP每帧发送数据最大16个
        {
            local_asdu10_a.type = 0x0a;
            local_asdu10_a.vsq = IEC103_VSQ;
            local_asdu10_a.cot = 2;
            
            local_asdu10_a.fun = 0xfe;
            local_asdu10_a.inf = 241;
            local_asdu10_a.rii = 0;
            
            local_asdu10_a.ngd = item_cnt;
            local_asdu10_a.ngd |= ngd_count;
            // 非尾帧
            if(local_count<pIec103->telemeter_valid_num)
                local_asdu10_a.ngd |= 0x80;    // 有后续帧
            ngd_count ^= 0x40;
            
                local_asdu10_a.com_addr = dp->app103->addr;

                        
                if ((pIec103->telemeter_format == 0) && (dp->app103->is_uapc_debug == 0))
                {
                    memcpy(temp_buf+0,&local_asdu10_a,sizeof(ASDU10_A));
                    addL2ListBufWithCheck(dp->app103,temp_buf,buf_size);
                }
                else
                {
                    memcpy(temp_buf2+0,&local_asdu10_a,sizeof(ASDU10_A));
                    addL2ListBufWithCheck(dp->app103,temp_buf2,buf_size2);
                }

            
            // 为下帧数据做准备
            item_cnt = 0;
            buf_size = sizeof(ASDU10_A);
            buf_size2 = buf_size;
        }
    }
    
    return;
}

// test ok 2007-09-26
static void uartApp103ModeSet(void * dp)
{
    int i;
    
    for(i=0;i<3;i++)
    {
        uart[i].app103->addr         = uart[i].com_addr;
    }
    
    return;
}

void newUart(Component* dp)
{
    int fifo_flag;
    int i;
    
    for(i=0;i<3;i++)
    {
        uart[i].app103     = &app103[i];
        uart[i].com_fd     = -1;
        uart[i].last_baudrate = 0xFFFFFFFF;
        uart[i].last_protocol = 0xFFFFFFFF;
        uart[i].app103->wave_send_way = 0;  // 串口不支持文件上送
        uart[i].app103->is_serial_port = 1;
    }
    
    defineSignalOut(dp,&uart[RS485A].recv_data,        "rs485a_recv_data type=i level=3");
    defineSignalOut(dp,&uart[RS485A].recv_frame_num,   "rs485a_recv_frame_num type=i level=3");
    defineSignalOut(dp,&uart[RS485A].send_frame_num,   "rs485a_send_frame_num type=i level=3");
    defineSignalOut(dp,&uart[RS485A].recv_addr_num,    "rs485a_recv_addr_num type=i level=3");
    defineSignalOut(dp,&uart[RS485B].recv_data,        "rs485b_recv_data type=i level=3");
    defineSignalOut(dp,&uart[RS485B].recv_frame_num,   "rs485b_recv_frame_num type=i level=3");
    defineSignalOut(dp,&uart[RS485B].send_frame_num,   "rs485b_send_frame_num type=i level=3");
    defineSignalOut(dp,&uart[RS485B].recv_addr_num,    "rs485b_recv_addr_num type=i level=3");
    defineSignalOut(dp,&uart[RSDBG].recv_data,        "rsdbg_recv_data type=i level=3");
    defineSignalOut(dp,&uart[RSDBG].recv_frame_num,   "rsdbg_recv_frame_num type=i level=3");
    defineSignalOut(dp,&uart[RSDBG].send_frame_num,   "rsdbg_send_frame_num type=i level=3");
    defineSignalOut(dp,&uart[RSDBG].recv_addr_num,    "rsdbg_recv_addr_num type=i level=3");

    defineParameterWithCallback(dp,&(uart[RS485A].baudrate),"portA_baudrate type=il unit=bps default=1 list=4800 9600 19200 38400 57600 115200",(void*)(uartSet),&uart[RS485A]);
    defineParameterWithCallback(dp,&(uart[RS485A].protocol), "portA_protocol type=sl option=1 default=0 list=IEC103 MODBUS DNP DLT645 备用1 备用2 备用3 备用4 备用5 备用6", (void*)(uartSet),&uart[RS485A]);
    defineParameterWithCallback(dp,&(uart[RS485A].com_addr),         "portA_addr type=cu min=0 max=255 default=1"  ,(void *)uartApp103ModeSet,NULL);
    defineParameterWithCallback(dp,&(uart[RS485A].app103->mode_103), "portA_103_inf  type=b min=0 max=1 default=0",(void *)uartApp103ModeSet,NULL);
    defineParameterWithCallback(dp,&(uart[RS485A].app103->time_103), "portA_103_form type=b min=0 max=1 default=0",(void *)uartApp103ModeSet,NULL);
    defineParameterWithCallback(dp,&(uart[RS485A].delay_time), "portA_delay_time  type=lu min=0 max=4294967295 option=1 default=1000 unit=us",(void *)uartApp103ModeSet,NULL);

    defineParameterWithCallback(dp,&(uart[RS485B].baudrate),"portB_baudrate type=il unit=bps  default=1 list=4800 9600 19200 38400 57600 115200",(void*)(uartSet),&uart[RS485B]);
    defineParameterWithCallback(dp,&(uart[RS485B].protocol), "portB_protocol type=sl option=1 default=0 list=IEC103 MODBUS DNP DLT645 备用1 备用2 备用3 备用4 备用5 备用6", (void*)(uartSet),&uart[RS485B]);
    defineParameterWithCallback(dp,&(uart[RS485B].com_addr),         "portB_addr type=cu min=0 max=255 default=1"  ,(void *)uartApp103ModeSet,NULL);
    defineParameterWithCallback(dp,&(uart[RS485B].app103->mode_103), "portB_103_inf  type=b min=0 max=1 default=0",(void *)uartApp103ModeSet,NULL);
    defineParameterWithCallback(dp,&(uart[RS485B].app103->time_103), "portB_103_form type=b min=0 max=1 default=0",(void *)uartApp103ModeSet,NULL);
    defineParameterWithCallback(dp,&(uart[RS485B].delay_time), "portB_delay_time  type=lu min=0 max=4294967295 option=1 default=1000 unit=us",(void *)uartApp103ModeSet,NULL);

    uart[RSDBG].protocol  = 0;
    uart[RSDBG].com_addr  = 1;
    uart[RSDBG].app103->mode_103  = 0;
    uart[RSDBG].app103->time_103  = 1;
    uart[RSDBG].app103->is_uapc_debug  = 1;
    uart[RSDBG].delay_time  = 1000;

    uart[RS485A].com_fd = -1;
    uart[RS485B].com_fd = -1;
    uart[RSDBG].com_fd = -1;

    // 创建调试读FIFO （master写入）
    unlink(IEC103_FIFO);
    umask(0);
    fifo_flag = mkfifo(IEC103_FIFO,S_IFIFO|0x777);
    if(fifo_flag<0) 
        perror("IEC103 SYS: mkfifo IEC103_FIFO error!\n");
    
    return;    
}

void initUart(Component* dp)
{
//  tcflush(uart[RSDBG].com_fd,TCIOFLUSH);

    uart[RSDBG].com_fd = open(IEC103_FIFO,O_RDONLY|O_NONBLOCK);
    if(uart[RSDBG].com_fd>0) 
        addFd103Node(uart[RSDBG].com_fd,(void*)readUartData,&uart[RSDBG],ACTIVE_NOW);
    else
        perror("IEC103 SYS: open /dev/IEC103_fifo");
    
    uart[RSDBG].wr_fd = open("/dev/dbg_fifo",O_WRONLY|O_NONBLOCK);
    if(uart[RSDBG].wr_fd < 0) perror("IEC103 SYS: open /dev/dbg_fifo");
    
    return;
}

void uartTimeoutCheck()
{
    int i;
    
    for(i=0;i<3;i++)
    {
        if(uart[i].app103->active==1)
        {
            uart[i].timeout++;
            if(uart[i].timeout>TIMER_UART_BREAK_NUM)
            {
                uart[i].app103->active = 0;
                uart[i].timeout = 0;
            }
        }
    }
}

//--------------------------------------------------------------------------------
//   Function: handleUartGI
//      Input:
//     Output:
//     Return:
//Description: 检测是否有总召标志，若有则形成一条总召报文放到一级缓存
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   ZhouJin        2014-4-19 10:00           init commit
//--------------------------------------------------------------------------------
int handleUartGI(struct UART *dp)
{
    int i,ref_index,buf_size=0,item_cnt = 0;;
    Uint8 fun_value=0,inf_value=0,ctrl_value=0;
    Uint16 gin_value;
    SIGNAL_VALUE *p_signal_val;
    DESCRIPTION *p_signal_desc;
    ASDU1 local_asdu1;
    IN_VALUE *p_in_value;
    char temp_buf[256];
    SEVEN_TIME local_current_time;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    Uint8   data[10];
    Uint16 bi_com_status[16];
    int bi_com_frame_num,bi_com_frame_index=0;
    Uint8 first_flag=0;
    ASDU44_A local_asdu44_a;
    ASDU44_B local_asdu44_b;
    int total_num = pIec103->trip_refer_table->num+pIec103->selfsuperv_refer_table->num+pIec103->binchg_refer_table->num;
    int send_flag=0;
    ASDU38 local_asdu38;
    Uint32 new_time_val_s;
    Uint16 new_time_val_ms;
    struct tm local_tm;
    time_t local_time_t;
    int local_int_value=0;
    float local_float_value=0;
    double local_double_value=0;
    
    if(dp->app103->gi_flag==0)
    {
        return 0;
    }
    
    if(pIec103->mon_block_state)
    {
        delL1ListBufbykey(dp->app103,FUNGI);
        if(dp->app103->gi_flag==GI_ASDU1)
        {
            //总召唤结束
            asdu8Gen(dp->app103,dp->app103->scn);
        }
        else if(dp->app103->gi_flag==GI_ASDU10)
        {
            gsGiEnd(dp->app103,dp->app103->scn);
        }
        
        dp->app103->gi_index = 0;
        dp->app103->gi_step_index = 0;
        dp->app103->gi_flag = 0;
        return 0;        
    }
    
    getCurrentSevenTime(&local_current_time);
    if(dp->app103->gi_flag==GI_ASDU1)
    {
        if((dp->app103->bi_com_flag)&&(pIec103->binchg_com_ctrl_num))
        {//上送全遥信
            bi_com_frame_num = (pIec103->binchg_com_ctrl_num+15)/16;
            memset(bi_com_status,0,sizeof(Uint16)*16);
            for(i=0;i<pIec103->binchg_refer_table->num;i++)
            {
                if(pIec103->p_binchg_com_ctrl_value[i])
                {
                    if(first_flag==0)
                    {
                        fun_value = pIec103->p_binchg_fun_value[i];
                        inf_value = pIec103->p_binchg_inf_value[i];
                        first_flag = 1;                        
                    }
                    p_signal_val = pIec103->p_binchg_value[i];
                    p_in_value = getInVarVal(p_signal_val);
                    if(p_in_value==NULL)
                    {
                        PRINT_ERR_IEC103("GI getInVarVal NULL,index=%d",i);
                        return -1;
                    }
                    bi_com_status[bi_com_frame_index/16] |= (p_in_value->c_value&0x01)<<(bi_com_frame_index%16);
                    bi_com_frame_index++;
                }
            }
            dp->app103->bi_com_flag = 0;            
            
            local_asdu44_a.type = 44;
            local_asdu44_a.vsq = bi_com_frame_num;
            local_asdu44_a.cot = 9;
            local_asdu44_a.com_addr = dp->app103->addr;
            local_asdu44_a.fun = fun_value;
            local_asdu44_a.inf = inf_value;
            buf_size = 0;
            memcpy(temp_buf+buf_size,&local_asdu44_a,sizeof(ASDU44_A));
            buf_size += sizeof(ASDU44_A);
            for(i=0;i<bi_com_frame_num;i++)
            {
                local_asdu44_b.st_l = bi_com_status[i]&0xff;
                local_asdu44_b.st_h = (bi_com_status[i]>>8)&0xff;
                if((i!=bi_com_frame_num-1)||((bi_com_frame_index%16)==0))
                {
                    local_asdu44_b.cd_l = 0xff;
                    local_asdu44_b.cd_h = 0xff;
                }
                else
                {
                    local_asdu44_b.cd_l = (0xffff>>(16-bi_com_frame_index%16))&0xff;
                    local_asdu44_b.cd_h = (0xffff>>(24-bi_com_frame_index%16))&0xff;
                }
                local_asdu44_b.qds = 0;
                memcpy(temp_buf+buf_size,&local_asdu44_b,sizeof(ASDU44_B));
                buf_size += sizeof(ASDU44_B);
            }   
            temp_buf[buf_size] = dp->app103->scn;
            buf_size++;
            addL1ListBufWithCheck(dp->app103,temp_buf,FUNGI,buf_size);  
            return 0;
        }
        local_asdu1.type = 0x01;
        local_asdu1.vsq = IEC103_VSQ;
        local_asdu1.cot = 9;
        local_asdu1.com_addr = dp->app103->addr;
        local_asdu1.sin = dp->app103->scn;
        local_asdu1.f_time.ms_l = local_current_time.ms_l;
        local_asdu1.f_time.ms_h = local_current_time.ms_h;
        local_asdu1.f_time.minu = local_current_time.minu;
        local_asdu1.f_time.hour = local_current_time.hour;
    }
    else if(dp->app103->gi_flag==GI_ASDU10)
    {
        local_asdu10_a.type = 0x0a;
        local_asdu10_a.vsq = IEC103_VSQ;
        local_asdu10_a.cot = 9;
        local_asdu10_a.com_addr = dp->app103->addr;
        local_asdu10_a.fun = 0xfe;
        local_asdu10_a.inf = 244;
        local_asdu10_a.rii = dp->app103->scn;    
        local_asdu10_a.ngd = 0x81;       
        memcpy(temp_buf,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size = sizeof(ASDU10_A);
        item_cnt = 0;
        
        local_asdu10_b.kod = 1;
        local_asdu10_b.gdd_type = 18;                               // 带识标的报文
        local_asdu10_b.gdd_size = 6;
        local_asdu10_b.gdd_num = 1;
        // 此时直接给出的时间有误差,但由于slave给出的带时标的值只有ms,而线程与任务又不同步
        getCurrentSevenTime(&local_current_time);
        data[1] = local_current_time.ms_l;
        data[2] = local_current_time.ms_h;
        data[3] = local_current_time.minu;
        data[4] = local_current_time.hour;
        data[5] = dp->app103->scn;
    }
    
    for(i=dp->app103->gi_index;i<total_num;i++)
    {
        dp->app103->gi_index++;   
        if(i<pIec103->trip_refer_table->num)   
        {
            ref_index = i;
            fun_value = pIec103->p_trip_fun_value[ref_index];
            inf_value = pIec103->p_trip_inf_value[ref_index];
            gin_value = pIec103->p_trip_gin_value[ref_index];
            p_signal_val = pIec103->p_trip_value[ref_index];
            ctrl_value = pIec103->p_trip_ctrl_value[ref_index];
            p_signal_desc = pIec103->trip_description[ref_index];
        }
        else if(i<(pIec103->trip_refer_table->num+pIec103->selfsuperv_refer_table->num))   
        {
            ref_index = i - pIec103->trip_refer_table->num;    
            fun_value = pIec103->p_selfsuperv_fun_value[ref_index];
            inf_value = pIec103->p_selfsuperv_inf_value[ref_index];
            gin_value = pIec103->p_selfsuperv_gin_value[ref_index];
            p_signal_val = pIec103->p_selfsuperv_value[ref_index];
            ctrl_value = pIec103->p_selfsuperv_ctrl_value[ref_index];
            p_signal_desc = pIec103->selfsuperv_description[ref_index];
        }
        else
        {
            ref_index = i - (pIec103->trip_refer_table->num+pIec103->selfsuperv_refer_table->num);
            fun_value = pIec103->p_binchg_fun_value[ref_index];
            inf_value = pIec103->p_binchg_inf_value[ref_index];
            gin_value = pIec103->p_binchg_gin_value[ref_index];
            p_signal_val = pIec103->p_binchg_value[ref_index];
            ctrl_value = pIec103->p_binchg_ctrl_value[ref_index];
            p_signal_desc = pIec103->binchg_description[ref_index];
        }
        
        if(ctrl_value==0)
        {
            continue;
        }
      
        if(dp->app103->gi_flag==GI_ASDU1)
        {
            if((pIec103->p_binchg_com_ctrl_value[ref_index])&&(i >= (pIec103->trip_refer_table->num+pIec103->selfsuperv_refer_table->num)))
            {
                continue;
            }
            local_asdu1.fun = fun_value;
            local_asdu1.inf = inf_value;
            
            p_in_value = getInVarVal(p_signal_val);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GI getInVarVal NULL,index=%d",i);
                return -1;
            }
            
            if(    (p_signal_desc)
                && (p_signal_desc->is_dps)
                && (i >= (pIec103->trip_refer_table->num+pIec103->selfsuperv_refer_table->num)))
            {
                local_asdu1.dpi = (p_in_value->c_value>>6)&0x03;
            }
            else
            {
                local_asdu1.dpi = (p_in_value->c_value&0x01) + 1;
            }
            
            buf_size = 0;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            break;
        }
        else if(dp->app103->gi_flag==GI_ASDU10)
        {
            local_asdu10_b.gin_l = LSB(gin_value);
            local_asdu10_b.gin_h = MSB(gin_value);
            p_in_value = getInVarVal(p_signal_val);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GS getInVarVal NULL");
                return -1;
            }
            
            if(    (p_signal_desc)
                && (p_signal_desc->is_dps)
                && (i >= (pIec103->trip_refer_table->num+pIec103->selfsuperv_refer_table->num)))
            {
                data[0] = (p_in_value->c_value>>6)&0x03;
            }
            else
            {
                data[0] = (p_in_value->c_value&0x01) + 1;
            }
            
            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);            
            memcpy(temp_buf+buf_size,data,6);
            buf_size += 6;
            
            item_cnt++;
            if(item_cnt >= 16)          // 单帧最多上送16个信息点
            {
                break;
            }
        }
    }
    
    if(((dp->app103->gi_flag==GI_ASDU1)&&(buf_size))
     ||((dp->app103->gi_flag==GI_ASDU10)&&(item_cnt)))
    {
        if ((dp->app103->gi_flag==GI_ASDU10)&&(item_cnt))
        {
            temp_buf[7] = 0x80 | dp->app103->ngd_count | item_cnt;      // NGD更新,后续状态位靠GiEnd清0
            dp->app103->ngd_count ^= 0x40;          // 一位计数器翻转
        }
        //组织完毕后不放入缓存，立即发送，避免中间插入报文的情况。
        sendVarFrame(dp,M_REP_DATA,(unsigned char *)temp_buf,buf_size);
        send_flag = 1;
    }
    else if (pIec103->telestep_valid_num)
    {
        if (dp->app103->gi_flag==GI_ASDU1)
        {
            buf_size = 0;
            local_asdu38.type = 0x26;
            local_asdu38.vsq = IEC103_VSQ;
            local_asdu38.cot = 9;
            local_asdu38.com_addr = dp->app103->addr;
            local_asdu38.qds = 0;
        } 
        else if (dp->app103->gi_flag==GI_ASDU10)
        {
            buf_size = sizeof(ASDU10_A);
            item_cnt = 0;

            local_asdu10_b.kod = 1;
            local_asdu10_b.gdd_type = 202;
            local_asdu10_b.gdd_size = 8;
            local_asdu10_b.gdd_num = 1;

            data[3] = 0;
            new_time_val_s  = local_s;
            new_time_val_ms = local_ms;
            local_time_t = new_time_val_s;
            localtime_r(&local_time_t, &local_tm);
            data[4] = LSB(local_tm.tm_sec*1000+new_time_val_ms);
            data[5] = MSB(local_tm.tm_sec*1000+new_time_val_ms);
            data[6] = local_tm.tm_min;
            data[7] = local_tm.tm_hour;
        }

        for (i=dp->app103->gi_step_index; i<pIec103->telestep_refer_table->num; i++)
        {
            dp->app103->gi_step_index++;
            ref_index = i;
            fun_value = pIec103->p_telestep_fun_value[ref_index];
            inf_value = pIec103->p_telestep_inf_value[ref_index];
            gin_value = pIec103->p_telestep_gin_value[ref_index];
            p_signal_val = pIec103->p_telestep_value[ref_index];
            ctrl_value = pIec103->p_telestep_ctrl_value[ref_index];
            p_signal_desc = pIec103->telestep_description[ref_index];

            if(ctrl_value==0) 
            {
                continue;
            }

            if (dp->app103->gi_flag==GI_ASDU1)
            {
                local_asdu38.fun = fun_value;
                local_asdu38.inf = inf_value;

                p_in_value = getInVarVal(p_signal_val);
                if(p_in_value==NULL)
                {
                    PRINT_ERR_IEC103("GI getInVarVal NULL,i=%d",i);
                    continue;
                }
                else
                {
                    if( (p_signal_desc->type == INT32_TYPE) 
                        || (p_signal_desc->type == INT16_TYPE)
                        || (p_signal_desc->type == INT8_TYPE) )
                    {
                        if(p_signal_desc->type == INT32_TYPE)
                        {
                            if( p_signal_desc->is_unsigned
                                || strchr(p_signal_desc->format,'u')
                                || strchr(p_signal_desc->format,'x')
                                || strchr(p_signal_desc->format,'X')
                                || strchr(p_signal_desc->format,'o') )
                                local_int_value = (Uint32)p_in_value->l_value;
                            else
                                local_int_value = (int32)p_in_value->l_value;
                        }
                        if(p_signal_desc->type == INT16_TYPE)
                        {
                            if( p_signal_desc->is_unsigned
                                || strchr(p_signal_desc->format,'u')
                                || strchr(p_signal_desc->format,'x')
                                || strchr(p_signal_desc->format,'X')
                                || strchr(p_signal_desc->format,'o') )
                                local_int_value = (Uint16)p_in_value->i_value;
                            else
                                local_int_value = (int16)p_in_value->i_value;
                        }
                        if(p_signal_desc->type == INT8_TYPE)
                        {
                            if( p_signal_desc->is_unsigned
                                || strchr(p_signal_desc->format,'u')
                                || strchr(p_signal_desc->format,'x')
                                || strchr(p_signal_desc->format,'X')
                                || strchr(p_signal_desc->format,'o') )
                                local_int_value = (Uint8)p_in_value->c_value;
                            else
                                local_int_value = (char)p_in_value->c_value;
                        }

                        if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) // 原始值转换成有名值
                        {
                            local_double_value = local_int_value;
                            local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                            local_int_value = rint(local_double_value);
                        }
                    }
                    else if(p_signal_desc->type == FLOAT_TYPE)
                    {
                        local_double_value = p_in_value->f_value;

                        if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                        {
                            local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                        }
                        local_int_value = rint(local_double_value);
                    }
                    else
                    {
                        local_int_value = 0;
                    }
                    local_asdu38.vti = local_int_value&0x7f;

                    memcpy(temp_buf+buf_size,&local_asdu38,sizeof(ASDU38));
                    buf_size += sizeof(ASDU38);
                    break;
                }
            } 
            else if (dp->app103->gi_flag==GI_ASDU10)
            {
                local_asdu10_b.gin_l = LSB(gin_value);
                local_asdu10_b.gin_h = MSB(gin_value);
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);

                p_in_value = getInVarVal(p_signal_val);
                if(p_in_value==NULL)
                {
                    PRINT_ERR_IEC103("GS getInVarVal NULL");
                    return -1;
                }
                else
                {
                    if(p_signal_desc->type == FLOAT_TYPE)
                        local_float_value = p_in_value->f_value;
                    else if(p_signal_desc->type == BITS_TYPE)
                        local_int_value = ((Uint8)p_in_value->c_value)&0x01;
                    else if(p_signal_desc->type == INT8_TYPE)
                    {
                        if( p_signal_desc->is_unsigned
                            || strchr(p_signal_desc->format,'u')
                            || strchr(p_signal_desc->format,'x')
                            || strchr(p_signal_desc->format,'X')
                            || strchr(p_signal_desc->format,'o') )
                            local_int_value = (Uint8)p_in_value->c_value;
                        else
                            local_int_value = (char)p_in_value->c_value;
                    }
                    else if(p_signal_desc->type == INT16_TYPE)
                    {
                        if( p_signal_desc->is_unsigned
                            || strchr(p_signal_desc->format,'u')
                            || strchr(p_signal_desc->format,'x')
                            || strchr(p_signal_desc->format,'X')
                            || strchr(p_signal_desc->format,'o') )
                            local_int_value = (Uint16)p_in_value->i_value;
                        else
                            local_int_value = (int16)p_in_value->i_value;
                    }
                    else if(p_signal_desc->type == INT32_TYPE)
                    {
                        if( p_signal_desc->is_unsigned
                            || strchr(p_signal_desc->format,'u')
                            || strchr(p_signal_desc->format,'x')
                            || strchr(p_signal_desc->format,'X')
                            || strchr(p_signal_desc->format,'o') )
                            local_int_value = (Uint32)p_in_value->l_value;
                        else
                            local_int_value = (int32)p_in_value->l_value;
                    }
                    else 
                        local_int_value = 0;

                    if (p_signal_desc->type == FLOAT_TYPE)
                    {
                        local_double_value = local_float_value;
                    } 
                    else
                    {
                        local_double_value = local_int_value;
                    }

                    if (p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                    {
                        local_double_value = local_double_value * p_signal_desc->config.d_float.norm / p_signal_desc->config.d_float.prm;
                    }

                    // 目前仅考虑档位，此数应该为整数，特殊处理
                    local_int_value = rint(local_double_value);
                    local_float_value = local_int_value;
                    HEX_TO_BCD_FLOAT(local_float_value,data,4,2);

                    memcpy(temp_buf+buf_size,data,8);
                    buf_size += 8;

                    item_cnt++;
                    if(item_cnt >= 16)                                      // 6+8+(6+8)*16+2 < 256
                    {
                        break;
                    }
                }
            }
        }

        if(((dp->app103->gi_flag==GI_ASDU1)&&(buf_size))
            ||((dp->app103->gi_flag==GI_ASDU10)&&(item_cnt)))
        {
            if ((dp->app103->gi_flag==GI_ASDU10)&&(item_cnt))
            {
                temp_buf[7] = 0x80 | dp->app103->ngd_count | item_cnt;      // NGD更新,后续状态位靠GiEnd清0
                dp->app103->ngd_count ^= 0x40;          // 一位计数器翻转
            }
            //组织完毕后不放入缓存，立即发送，避免中间插入报文的情况。
            sendVarFrame(dp,M_REP_DATA,(unsigned char *)temp_buf,buf_size);
            send_flag = 1;
        }
    }

    if((dp->app103->gi_index==total_num) && ((pIec103->telestep_valid_num==0) || (dp->app103->gi_step_index==pIec103->telestep_refer_table->num)))
    {
        //剩下的数据不需要实时组织，直接放到一级数据缓存即可
        
        if(dp->app103->gi_flag==GI_ASDU1)
        {
            //总召唤结束
            asdu8Gen(dp->app103,dp->app103->scn);
        }
        else if(dp->app103->gi_flag==GI_ASDU10)
        {
            gsGiEnd(dp->app103,dp->app103->scn);
        }
        
        //ASDU23数据
        genrtAsdu23(dp->app103,IEC103_WAVE_LIST_GI);
        
        dp->app103->gi_index = 0;
        dp->app103->gi_step_index = 0;
        dp->app103->gi_flag = 0;
    }
    return send_flag;
}

