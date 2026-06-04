

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <termios.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netpacket/packet.h>
#include <linux/if_ether.h>
#include <net/if_arp.h>

#include "Iec103.h"
#include "fd103.h"
#include "sock.h"
#include "sockZJ.h"
#include "board.h"
#include "enums.h"
#include "uapcslave.h"
#include "Ethernet.h"
#include "app103.h"
#include "listbuf.h"

//================================================================================
// 本地函数声明,此处声明的函数不与外部接口
//================================================================================
static void zjCloseTcpClient(struct CLIENT *);

//================================================================================
// 本地变量声明,此处声明的变量不与外部接口
//================================================================================
static int zj_tcplistensock = -1;

int zjListenTcp(void)
{
    struct sockaddr_in server;
    int i;

    if((zj_tcplistensock = socket(AF_INET,SOCK_STREAM,0)) < 0)
    {
        perror("IEC103 SYS: zjListenTcp socket()");
        return 0;
    }
    
    i = 1;
    if (setsockopt(zj_tcplistensock,SOL_SOCKET,SO_REUSEADDR,&i,sizeof(i)) < 0)
    {
        perror("IEC103 SYS: zjListenTcp setsockopt()");
        return 0;
    }

    memset(&server,0,sizeof(server));    
    server.sin_family      = AF_INET;
    server.sin_port        = htons(tcp_port_number);
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(zj_tcplistensock,(struct sockaddr *)&server,sizeof(server)) < 0)
    {
        perror("IEC103 SYS: zjListenTcp bind()");
        return 0;
    }
    
    i = fcntl(zj_tcplistensock,F_GETFL,0);
    if(i==-1)
    {
        perror("IEC103 SYS: zjListenTcp fcntl(F_GETFL)");
        return 0;
    }
    if (fcntl(zj_tcplistensock,F_SETFL,i|O_NONBLOCK) == -1)
    {
        perror("IEC103 SYS: zjListenTcp fcntl(F_SETFL)");
        return 0;
    }
    
    if (listen(zj_tcplistensock,MAXCLIENT) < 0)
    {
        perror("IEC103 SYS: zjListenTcp listen()");
        return 0;
    }
    
    return 1;
}

static void zjAcceptTcpClient(FD103 *dp)
{
    struct sockaddr_in local_sockaddr,client_sockaddr;
    socklen_t addrlength;
    int i,conn,fd_status,ret_val;
    struct CLIENT *p_client;

    addrlength = sizeof(struct sockaddr_in);
    conn = accept(zj_tcplistensock,(struct sockaddr*)&client_sockaddr,(socklen_t *)&addrlength);
    if(conn<0)
    {
        perror("IEC103 SYS: zjAcceptTcpClient fail");
        zjCloseAllConn();
        initNetIec103();
        return;
    }
    else if(conn<3)
    {
        PRINT_TIP_IEC103("accept got fd %d\n",conn);
    }
    
    // 设置非阻塞标志。当TCP强行断开时，通过TCP发送可以判出；否则会陷入阻塞
    fd_status = fcntl(conn,F_GETFL,0);
    if(fd_status==-1)
    {
        perror("IEC103 SYS: zjAcceptTcpClient fcntl(F_GETFL)");
        close(conn);
        PRINT_TIP_IEC103("conn is %d!\n",conn);
        return;
    }
    if (fcntl(conn,F_SETFL,fd_status|O_NONBLOCK) == -1)
    {
        perror("IEC103 SYS: zjAcceptTcpClient fcntl(F_SETFL)");
        close(conn);
        PRINT_TIP_IEC103("conn is %d!\n",conn);
        return;
    }

    ret_val = getsockname(conn,(struct sockaddr *)(&local_sockaddr),(socklen_t *)&addrlength);            // 获取TCP链接本地IP及端口信息
    if (ret_val != 0)
    {
        PRINT_TIP_IEC103("getsockname() err!");
        //close(conn);
        //return;
    }

    for(i=0;i<MAXCLIENT;i++)
    {
        if(tcp_client[i].iscon==0)
        {
            tcp_client[i].client_addr = client_sockaddr.sin_addr;
            tcp_client[i].client_port = ntohs(client_sockaddr.sin_port);
            tcp_client[i].local_addr  = local_sockaddr.sin_addr;
            tcp_client[i].local_port  = ntohs(local_sockaddr.sin_port);
            tcp_client[i].iscon       = 1;
            tcp_client[i].fd          = conn;
            tcp_client[i].console     = NULL;

            printf("IEC103 TIP: Tcp client[%d] accepted, 104link, src=\"%s:%u\", ", i, inet_ntoa(tcp_client[i].client_addr), tcp_client[i].client_port);
            printf("dst=\"%s:%u\"\n", inet_ntoa(tcp_client[i].local_addr), tcp_client[i].local_port);
            
            addFd103Node(conn, (void *)zjTcpReadMessage, &tcp_client[i], ACTIVE_NOW);

            if(ethernet_protocol == ETHERNET_PROTOCOL_GDWK_103)  // 广东稳控103测试主站没有发送开始数据传输的U帧
            {                                    
                tcp_client[i].console = zjAddClientToConsole(&tcp_client[i]);                                
                if(tcp_client[i].console==NULL) 
                {
                    PRINT_ERR_IEC103("gdwkAddClientToConsole failed");
                    p_client = &tcp_client[i];
                    zjCloseTcpClient(p_client);
                    return;
                }
            }

            return;
        }
    }

    printf("IEC103 ERR: Tcp client reach uplimit and fail to accecpt, 104link, src=\"%s:%u\", ", inet_ntoa(client_sockaddr.sin_addr), ntohs(client_sockaddr.sin_port));
    printf("dst=\"%s:%u\"\n", inet_ntoa(local_sockaddr.sin_addr), ntohs(local_sockaddr.sin_port));
    close(conn);

    return;
}

static void zjCloseTcpClient(struct CLIENT *p_client)
{
    APP103* p_app103;
    
    if(p_client!=NULL && p_client->iscon==1)
    {
        printf("IEC103 TIP: Tcp client[%d] closed, src=\"%s:%u\", ", p_client->client_idx, inet_ntoa(p_client->client_addr), p_client->client_port);
        printf("dst=\"%s:%u\"\n", inet_ntoa(p_client->local_addr), p_client->local_port);

        if(p_client->console)
        {       
            p_app103 = p_client->console->app103;
            p_client->console->used = 0;
            p_app103->active = 0;
            p_app103->is_uapc_debug = 0;
            p_app103->special_103_type = 0;
            p_client->console->is_104_link = 0;
            p_client->console->t0_timeout = 0;
            p_client->console->t1_timeout = 0;
            p_client->console->t2_timeout = 0;
            p_client->console->t3_timeout = 0;
            p_client->console->k_value_cnt = 0;
            p_client->console->w_value_cnt = 0;
//            PRINT_TIP_IEC103("exec");
            
            // 清空一二级数据缓存
            pthread_mutex_lock(&(p_app103->l1_mutex));
            delListBuflAll(p_app103,p_app103->l1_list_buf);
            pthread_mutex_unlock(&(p_app103->l1_mutex));
    
            pthread_mutex_lock(&(p_app103->l2_mutex));
            delListBuflAll(p_app103,p_app103->l2_list_buf);
            pthread_mutex_unlock(&(p_app103->l2_mutex));            
        }
        else
        {
            PRINT_ERR_IEC103("p_client->console is null");
        }
        
        if (p_client->fd > 0)
        {
            delFd103Node(p_client->fd);
            close(p_client->fd);
        }

        p_client->fd = -1;
        p_client->iscon = 0;
        p_client->client_addr.s_addr = 0;
        p_client->local_addr.s_addr = 0;
        p_client->client_port = 0;
        p_client->local_port = 0;
        p_client->console = NULL;
        p_client = NULL;
    }

    return;
}

void zjCloseAllConn(void)
{
    int i;

    if (zj_tcplistensock > 0)
    {
        delFd103Node(zj_tcplistensock);
        close(zj_tcplistensock);
        zj_tcplistensock = -1;
    }

    PRINT_TIP_IEC103("exec");
    
    for(i=0; i<MAXCLIENT; i++)
    {
        zjCloseTcpClient(&tcp_client[i]);
        memset(&tcp_client[i], 0, sizeof(struct CLIENT));
        tcp_client[i].fd = -1;
        tcp_client[i].client_idx = i;
    }

    for(i=0; i<MAXCONSOLE; i++)
    {
        app103[i+3].active = 0;
        memset(&tcp_console[i], 0, sizeof(struct CONSOLE));
        tcp_console[i].app103 = &app103[i+3];
        tcp_console[i].console_idx = i;
    }
    
    return;
}

int checkIFrameSFrameKvalue(Uint16 rcv_no, struct CLIENT * p_client, Uint8 frame_flag)
{
    Uint16 diff_value;
    
    if( p_client->console )
    {
        if(p_client->console->send_msg_no>=rcv_no)
            diff_value = p_client->console->send_msg_no-rcv_no;
        else
            diff_value = p_client->console->send_msg_no+0x8000-rcv_no;
        // 异常情况
        if(diff_value>=I_FRAME_K_VALUE)
        {
            if (frame_flag == 0)
            {
                PRINT_ERR_IEC103("I_FRAME frame_no unmatched, confirm_no=%d, my_send_no=%d", rcv_no, p_client->console->send_msg_no);
            }
            else
            {
                PRINT_ERR_IEC103("S_FRAME frame_no unmatched, confirm_no=%d, my_send_no=%d", rcv_no, p_client->console->send_msg_no);
            }
            return -1;
        }
        // 正常情况
        else
        {
//            PRINT_TIP_IEC103("checkIFrameSFrameKvalue diff_value=%d\n",diff_value);
            p_client->console->k_value_cnt = diff_value;
            return 0;
        }
    }
    else
        return -1;
}

void zjTcpReadMessage(FD103 *dp)
{
    int i,num,offset;
    Uint16 src_addr,ctrl_low,ctrl_high;
    Uint32 length;
    struct CLIENT* p_client;
    Uint8 frame_bit0_id,frame_bit1_id,head;
    char local_buf[1];

    p_client = (struct CLIENT *)(dp->arg);

    num = read(dp->fd,dp->buf+dp->rd_cursor,sizeof(dp->buf)-dp->rd_cursor);
    if(num>0)
    {
        dp->rd_cursor += num;

        while(dp->rd_cursor>=9)
        {
            offset = 0;
            head = getChar(dp->buf,&offset);
            if(head==0x68)
            {
                length = getInt16(dp->buf,&offset);
                src_addr = getInt16(dp->buf,&offset);
                
                // 此时判断是防止出现出错后连续多帧出错
                if(src_addr!=eth_comm_addr)
                {
                    dp->rd_cursor -= 1;
                    memmove(dp->buf,dp->buf+1,dp->rd_cursor);
                    continue;
                }
                
                // 此时认为接收到的是一有效帧
                ctrl_low = getInt16(dp->buf,&offset);
                ctrl_high = getInt16(dp->buf,&offset);
                
                frame_bit0_id = ctrl_low&0x0001;
                frame_bit1_id = (ctrl_low>>1)&0x0001;
                
                if( dp->rd_cursor>=(length+3) )
                {
                    if(p_client->console)
                    {
                        p_client->console->t0_timeout = 0;
                        p_client->console->t3_timeout = 0;
                    }
                    
                    // I帧
                    if(frame_bit0_id==0)
                    {
                        if(p_client->console)
                        {
                            p_client->console->rcv_msg_no++;
                            p_client->console->rcv_msg_no &= 0x7fff;
                            if(checkIFrameSFrameKvalue(ctrl_high>>1, p_client, 0)<0)
                            {
                                dp->rd_cursor -= (length+3);
                                memmove(dp->buf,dp->buf+length+3,dp->rd_cursor);
                                return;
                            }
                            else
                            {
                                p_client->console->w_value_cnt++;
                                p_client->console->t2_timeout = TIMER_SOCK_T2_NUM;
                                sendToAppFifo(dp->buf+9,length-6,p_client->console->app103->port);
//                                procAsdu(p_client->console->app103,(struct ASDU*)(dp->buf+9),length-6);
                            }
                        }
                    }
                    else
                    {
                        // S帧
                        if(frame_bit1_id==0)
                        {
                            if(checkIFrameSFrameKvalue(ctrl_high>>1, p_client, 1)<0)
                            {
                                dp->rd_cursor -= (length+3);
                                memmove(dp->buf,dp->buf+length+3,dp->rd_cursor);
                                return;
                            }
                        }
                        // U帧
                        else
                        {
                            // 开始数据传输
                            if(PROTOCOL_104_GET_STARTDT(ctrl_low)==PROTOCOL_104_CTRL_EFFECT)
                            {
                                p_client->console = zjAddClientToConsole(p_client);                                
                                if(p_client->console==NULL) 
                                {
                                    PRINT_ERR_IEC103("zjAddClientToConsole failed");
                                    zjCloseTcpClient(p_client);
                                    return;
                                }

                                zjSendTcpFrame(p_client->console,U_FRAME_STATDT_CONFIRM_TYPE,local_buf,0);
                                p_client->console->data_trans_active = 1;
                            }
                            // 结束数据传输
                            else if(PROTOCOL_104_GET_STOPDT(ctrl_low)==PROTOCOL_104_CTRL_EFFECT)
                            {
                                if(p_client->console)
                                {
                                    zjSendTcpFrame(p_client->console,U_FRAME_STOPDT_CONFIRM_TYPE,local_buf,0);
                                    p_client->console->data_trans_active = 0;
                                }
                            }
                            // 测试
                            else if(PROTOCOL_104_GET_TESTFR(ctrl_low)==PROTOCOL_104_CTRL_EFFECT)
                            {
                                if(p_client->console)
                                {
                                    zjSendTcpFrame(p_client->console,U_FRAME_TESTFR_CONFIRM_TYPE,local_buf,0);
                                }
                            }
                            else if(PROTOCOL_104_GET_TESTFR(ctrl_low)==PROTOCOL_104_CTRL_CONFIRM)
                            {
//                                PRINT_TIP_IEC103("recv 104 u_frame testfr confirm");
                            }
                        }
                    }
                }
                
                if( dp->rd_cursor>=(length+3) )
                {
                    // 加此判断是PMU实测，当PMU主站读取暂态文件，但procAsdu处理225发送失败后关闭端口，通过delFd103Node调用后dp->rd_cursor=0;
                    // 若不加入本判断会导致非法退出(HTM RELEASE)
                    if( dp->rd_cursor>=(length+3) )
                    {
                        dp->rd_cursor -= (length+3);
                        memmove(dp->buf,dp->buf+length+3,dp->rd_cursor);
                    }
                }
                else break;
            }
            else
            {
//                PRINT_ERR_IEC103("zjReadMessage error, the head char =%02x was not 0x68,dp->rd_cursor=%d",head,dp->rd_cursor);
                
                for(i=0;i<dp->rd_cursor;i++)
                {
                    offset = i;
                    head = getChar(dp->buf,&offset);
//                    PRINT_TIP_IEC103("search head=%02x",head);
                    if(head==0x68)
                    {
                        dp->rd_cursor -= i;
                        memmove(dp->buf,dp->buf+i,dp->rd_cursor);
//                        PRINT_TIP_IEC103("find 0x68");
                        break;
                    }
                }
        
                if(i==dp->rd_cursor)
                    dp->rd_cursor = 0;
            }
        }
    }
    else if(num==0)
    {
        PRINT_TIP_IEC103("passive close");
        zjCloseTcpClient(p_client);
    }
    else if(num<0)
    {
        if((errno!=EINTR) && (errno!=EAGAIN))
        {
            perror("IEC103 SYS: zjTcpReadMessage(), read failure");
            zjCloseTcpClient(p_client);
        }
    }

    zjCheckMsgToSend();

    return;
}

//--------------------------------------------------------------------------------
//   Function: zjSendTcpFrame
//      Input: struct CONSOLE *p_console :
//             Uint8 frame_type :
//             char *asdu :
//             int length :
//     Output: void
//     Return: int : 函数执行情况
//Description: TCP报文发送函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-08-18 15:00   103上送报文发现有丢数据现象,增加对发送字节的检测
//--------------------------------------------------------------------------------
int zjSendTcpFrame(struct CONSOLE *p_console, Uint8 frame_type, char *asdu, int length)
{
    Uint16 lv_resend_times;
    int32 lv_client_send_length;
    char const *lv_client_p_msg;
    struct ZJ_TCPMSG msg;
    struct timespec lv_elapse_time;
    int ret,errsv;

    if(p_console == NULL)
    {
        PRINT_ERR_IEC103("p_console == NULL");
        return -1;
    }
    
    msg.head              = 0x68;
    msg.length[0]         = LSB(length+6); // 控制域4字节 地址域2字节
    msg.length[1]         = MSB(length+6);
    msg.addr[0]           = LSB(eth_comm_addr);
    msg.addr[1]           = MSB(eth_comm_addr);
    if(frame_type == I_FRAME_TYPE)
    {
        msg.ctrl_low[0]      = LSB(p_console->send_msg_no<<1);
        msg.ctrl_low[1]      = MSB(p_console->send_msg_no<<1);
        msg.ctrl_high[0]     = LSB(p_console->rcv_msg_no<<1);
        msg.ctrl_high[1]     = MSB(p_console->rcv_msg_no<<1);
        // 数据传输未被激活，则不传输数据 (某种意义上的监视方向闭锁)
        if( (ethernet_protocol != ETHERNET_PROTOCOL_GDWK_103) && (p_console->data_trans_active == 0) && length )
        {
            PRINT_ERR_IEC103("I_FRAME data transfer not actived!");
            return 0;
        }
    }
    else if(frame_type == S_FRAME_TYPE)
    {
        msg.ctrl_low[0]  = LSB(1);
        msg.ctrl_low[1]  = MSB(1);
        msg.ctrl_high[0] = LSB(p_console->rcv_msg_no<<1);
        msg.ctrl_high[1] = MSB(p_console->rcv_msg_no<<1);
    }
    else
    {
        msg.ctrl_low[0]  = LSB(frame_type);
        msg.ctrl_low[1]  = MSB(0);
        msg.ctrl_high[0] = LSB(0);
        msg.ctrl_high[1] = MSB(0);
    }
    memcpy(msg.data,asdu,length);

    // 重发次数清零
    lv_resend_times = 0;

    // 初始化发送长度及发送指针
    lv_client_send_length = length + 9;
    lv_client_p_msg = (char const *)&msg;

    do
    {
        if ((NULL != p_console) && (NULL != p_console->client[0]) && (p_console->client[0]->fd > 0))
        {
            ret = write(p_console->client[0]->fd, lv_client_p_msg, lv_client_send_length);
            if (ret <= 0)
            {
                errsv = errno;
                perror("IEC103 SYS: zjsendTcpFrame");
                if ((p_console != NULL) && (p_console->client[0] != NULL))
                {
                    printf("IEC103 ERR: zjclient%d[%s:%u]-- ", p_console->console_idx, inet_ntoa(p_console->client[0]->client_addr), p_console->client[0]->client_port);

                    if ( (ECONNRESET == errsv) || (EPIPE == errsv) )
                    {
                        printf("encounter ECONNRESET or EPIPE (errno=%d), close the zjconnection\n", errsv);
                        zjCloseTcpClient(p_console->client[0]);
                        return -1;
                    }
                    else if (lv_resend_times > MAX_TCP_RESEND_TIMES)
                    {
                        printf("resend_times = %u > %u, close the zjconnection\n", lv_resend_times, MAX_TCP_RESEND_TIMES);
                        zjCloseTcpClient(p_console->client[0]);
                        return -1;
                    }
                    else
                    {                
                        printf("zjresend_times = %u\n", lv_resend_times);
                        
                        // 等待100ms后重发
                        lv_elapse_time.tv_sec  = 0;
                        lv_elapse_time.tv_nsec = 100000000;
                        nanosleep(&lv_elapse_time, NULL);
                        lv_resend_times++;// 重发计数
                    }
                }
                else
                {
                    PRINT_ERR_IEC103("zjclient has been closed, p_console=%ld, p_console->client[0]=%ld", (Uint32)p_console, (Uint32)p_console->client[0]);
                    return -1;
                }
            }
            else
            {
                lv_client_send_length -= ret;
                if (lv_client_send_length > 0)
                {
                    lv_client_p_msg += ret;
            
                    // 等待100ms后重发
                    lv_elapse_time.tv_sec  = 0;
                    lv_elapse_time.tv_nsec = 100000000;
                    nanosleep(&lv_elapse_time, NULL);
                    lv_resend_times = 0;// 重发计数清0
                }
            }
        }
        else
        {
            PRINT_ERR_IEC103("pointer or fd error");
            return -1;
        }
    } while (lv_client_send_length > 0);

    if(frame_type == I_FRAME_TYPE)
    {
        p_console->send_msg_no++;
        p_console->send_msg_no &= 0x7fff;
        p_console->w_value_cnt = 0;
        p_console->k_value_cnt++;
    }

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: zjCheckMsgToSend
//      Input: void
//     Output: void
//     Return: void
//Description: TCP报文发送函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                      造成此处buffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
void zjCheckMsgToSend(void)
{
    static char asdu[SOCK_BUFFER_MAX_LENGTH];
    const int max_msg_cnt = 2;
    int msg_cnt=0,i,lv_idx;
    int  asdu_len;
	APP103 *p_app103;
	static int base_idx=MAXCONSOLE;
	
	// 基址递增，保证均匀处理各节点的报文发送
	base_idx = (base_idx + 1) % MAXCONSOLE;           
    
    // 发送可能有的一级数据
    for(i=0; i<MAXCONSOLE; i++)
    {
        lv_idx = (i + base_idx) % MAXCONSOLE;
        
        if( (tcp_console[lv_idx].used == 1) && (tcp_console[lv_idx].is_104_link == 1) )
        {
            p_app103 = tcp_console[lv_idx].app103;
            pthread_mutex_lock(&(p_app103->msg_send_mutex));
            while(msg_cnt < max_msg_cnt)
            {
                 // k值超出，则不再发送I帧 (也不再从应用缓存中读取，等待接收到主站帧后，k值变小，再发送)
                if(tcp_console[lv_idx].k_value_cnt >= I_FRAME_K_VALUE) break;

                asdu_len = getAsdu1(p_app103, asdu);
                if(asdu_len <= 0) break;

                if(zjSendTcpFrame(&tcp_console[lv_idx], I_FRAME_TYPE, asdu, asdu_len) < 0)
                {
                    PRINT_ERR_IEC103("console[%d] send lv1 data failed", lv_idx);
                    pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                    return;
                }
                msg_cnt++;
                if(msg_cnt == max_msg_cnt)
                {
                	pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                	return;
                }
            }
            pthread_mutex_unlock(&(p_app103->msg_send_mutex));
        }
    }

    // 发送可能有的二级数据
    for(i=0; i<MAXCONSOLE; i++)
    {
        lv_idx = (i + base_idx) % MAXCONSOLE;
        
        if( (tcp_console[lv_idx].used == 1) && (tcp_console[lv_idx].is_104_link == 1) )
        {
            p_app103 = tcp_console[lv_idx].app103;
            pthread_mutex_lock(&(p_app103->msg_send_mutex));
            while(msg_cnt < max_msg_cnt)
            {
                 // k值超出，则不再发送I帧 (也不再从应用缓存中读取，等待接收到主站帧后，k值变小，再发送)
                if(tcp_console[lv_idx].k_value_cnt >= I_FRAME_K_VALUE) break;

                asdu_len = getAsdu2(p_app103, asdu);
                if(asdu_len <= 0) break;

                if(zjSendTcpFrame(&tcp_console[lv_idx], I_FRAME_TYPE, asdu, asdu_len) < 0)
                {
                    PRINT_ERR_IEC103("console[%d] send lv2 data failed", lv_idx);
                    pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                    return;
                }
                msg_cnt++;
                if(msg_cnt == max_msg_cnt)
                {
                    pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                    return;
                }
            }
            pthread_mutex_unlock(&(p_app103->msg_send_mutex));
        }
    }

    // 最迟接收到w个I格式的APDU后给出确认
    for(i=0; i<MAXCONSOLE; i++)
    {
        lv_idx = (i + base_idx) % MAXCONSOLE;

        if( (tcp_console[lv_idx].used == 1) && (tcp_console[lv_idx].is_104_link == 1) )
        {
            if(tcp_console[lv_idx].w_value_cnt >= I_FRAME_W_VALUE)
            {
                if(tcp_console[lv_idx].k_value_cnt >= I_FRAME_K_VALUE)      // k值超出时使用S帧确认
                {
                    if(zjSendTcpFrame(&tcp_console[lv_idx], S_FRAME_TYPE, asdu, 0) < 0)
                    {
                        PRINT_ERR_IEC103("console[%d] send confirm s_frame failed", lv_idx);
                        return;
                    }
                }
                else                                                        // k值未超出时使用I帧确认
                {
                    if(zjSendTcpFrame(&tcp_console[lv_idx], I_FRAME_TYPE, asdu, 0) < 0)
                    {
                        PRINT_ERR_IEC103("console[%d] send confirm i_frame failed", lv_idx);
                        return;
                    }
                }
            }
        }
    }
    
    return;
}


struct CONSOLE* zjAddClientToConsole(struct CLIENT *p_client)
{
    int i;
    struct CLIENT *lv_p_client;

    for(i=0;i<MAXCONSOLE;i++)
    {
        if( (tcp_console[i].used == 1) && (tcp_console[i].is_104_link == 1) )
        {
            lv_p_client = tcp_console[i].client[0];
            if(lv_p_client == p_client)        // 判断是否同一个后台多次发出的开始U帧，是则维持
            {
                PRINT_TIP_IEC103("console[%d] keep 104 link, src=\"%s:%u\"", i, inet_ntoa(p_client->client_addr), p_client->client_port);
                return &tcp_console[i];
            }
            else if(lv_p_client->client_addr.s_addr == p_client->client_addr.s_addr)     // 若链接不同却地址相同则认为重连
            {
                PRINT_TIP_IEC103("client reconnect and close old 104 link, src_ip=\"%s\"", inet_ntoa(p_client->client_addr));
                zjCloseTcpClient(lv_p_client);     // 关闭旧链接
                break;
            }                
        }
    }
    
    for(i=0;i<MAXCONSOLE;i++)
    {
        if(tcp_console[i].used==0)
        {
            tcp_console[i].used       = 1;
            tcp_console[i].client_addr = 0;                 // 地址清零，以防止UAPC_DBG以前连接过，浙江后台连接后，若再次UAPC_DBG连接，会造成UAPC连接到B网
            tcp_console[i].client[0]  = p_client;          // 此时是单网
            tcp_console[i].app103->active = 1;
            tcp_console[i].app103->edit_set_section_modified = 0;
            tcp_console[i].app103->edit_set_section = pIec103->sys_to_app.p_settinggrps->current_section; // 编辑定值区号等于当前运行定值区号
            tcp_console[i].app103->is_uapc_debug = 0;
            tcp_console[i].app103->is_intime_pmu_console = 0;
            tcp_console[i].app103->is_pmu_console = 0;
            tcp_console[i].app103->is_recorder_console = 0;
            tcp_console[i].app103->wave_send_way = 1;           // 104链路规约只使用文件方式上送波形
            tcp_console[i].is_104_link = 1;
            tcp_console[i].send_msg_no = 0;
            tcp_console[i].rcv_msg_no = 0;
            tcp_console[i].t0_timeout = 0;
            tcp_console[i].t1_timeout = 0;
            tcp_console[i].t2_timeout = 0;
            tcp_console[i].t3_timeout = 0;
            tcp_console[i].k_value_cnt = 0;
            tcp_console[i].w_value_cnt = 0;
            tcp_console[i].app103->special_103_type = 0;

            tcp_console[i].app103->gdwk_asdu70_trigger = 0;
            if(ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)
            {
                tcp_console[i].app103->special_103_type = PT103_ZJ;
            }
            else if(ethernet_protocol==ETHERNET_PROTOCOL_HD_103)
            {
                tcp_console[i].app103->special_103_type = PT103_HD;
            }
            else if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)
            {
                tcp_console[i].app103->special_103_type = PT103_GDWK;
                tcp_console[i].app103->gdwk_asdu70_trigger = 1;
            }

            if(tcp_console[i].app103->special_103_type & PT103_HD)
            {
                strcpy(tcp_console[i].type_str, "HuaDong_103");
            }
            else if(tcp_console[i].app103->special_103_type & PT103_ZJ)
            {
                strcpy(tcp_console[i].type_str, "ZheJiang_103");
            }
            else if(tcp_console[i].app103->special_103_type & PT103_GDWK)
            {
                strcpy(tcp_console[i].type_str, "GuangDong_WK103");
            }
            else
            {
                strcpy(tcp_console[i].type_str, "Unkown_104link");
            }
            
            printf("IEC103 TIP: %s nodeRegister, client[%d] add to console[%d] as unique connection\n"
                ,tcp_console[i].type_str
                ,p_client->client_idx
                ,i);
            
            return &tcp_console[i];
        }
    }

    // 达到节点连接上限
    printf("IEC103 ERR: client[%d] will be rejected because all consoles already in use\n", p_client->client_idx);

    return NULL;
}

void  zjCheckSockActivity(void)
{
    char buf[1];
    int i;
    struct CLIENT *p_client;

    zjCheckMsgToSend();

    for(i=0;i<MAXCONSOLE;i++)               //timeout check
    {
        if( tcp_console[i].is_104_link && tcp_console[i].used )
        {
            // 已经连接的超时
            tcp_console[i].t0_timeout++;
            if(tcp_console[i].t0_timeout>TIMER_SOCK_T0_NUM)
            {
                p_client = tcp_console[i].client[0];
                PRINT_ERR_IEC103("Tcp t0 timeout, client ip=%s will be disconnected!",inet_ntoa(p_client->client_addr));
                zjCloseTcpClient(p_client);
            }
            
            // 无数据报文时确认的超时 （先接收到客户端数据，但无I确认帧发送(由于不满足w值门槛)情况下发送S帧 ）
            if(tcp_console[i].t2_timeout)
                tcp_console[i].t2_timeout--;
            if(tcp_console[i].t2_timeout==1)
            {
                zjSendTcpFrame(&tcp_console[i],S_FRAME_TYPE,buf,0);
            }

            // 长期空闲状态下发送测试帧的超时
            tcp_console[i].t3_timeout++;
            if(tcp_console[i].t3_timeout>TIMER_SOCK_T3_NUM)
            {
//                PRINT_ERR_IEC103("t3_timeout sendframe,i=%d",i);
                zjSendTcpFrame(&tcp_console[i],U_FRAME_TESTFR_EFFECT_TYPE,buf,0);
                tcp_console[i].t3_timeout = 0;
            }
        }
    }

    return;
}



