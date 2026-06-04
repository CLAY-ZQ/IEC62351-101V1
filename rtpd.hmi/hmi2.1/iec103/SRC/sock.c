/***************************************************************************
                          sock.c  -  description
                             -------------------
    begin                : 2007-9-19
    copyright            : (C) 2007 by Nari-Relays, FengYadong
    email                : fengyd@nari-relays.com
 ***************************************************************************/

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
#include <sys/wait.h>
#include <sys/stat.h>
#include <dirent.h>

#include "Iec103.h"
#include "fd103.h"
#include "sock.h"
#include "board.h"
#include "enums.h"
#include "uapcslave.h"
#include "Ethernet.h"
#include "SRAMManager.h"

unsigned long  ip[MAX_IP_NUM],multicast_ip[MAX_IP_NUM],net_mask[MAX_IP_NUM],netcard_ip[MAX_IP_NUM];
Uint8 ifr_status[MAX_IP_NUM];
//默认网关及旧值
unsigned long  default_gw,default_gw_old;
//路由参数及旧值
unsigned long  route_addr[MAX_IP_NUM],dst_net_addr[MAX_IP_NUM],dst_net_mask[MAX_IP_NUM];    
unsigned long  route_addr_old[MAX_IP_NUM],dst_net_addr_old[MAX_IP_NUM],dst_net_mask_old[MAX_IP_NUM];

Uint8 net_flash;
Uint8 rn_config[2];
Uint8 bond_config;            // 特殊主备模式（与客户端bond模式配合）

Uint8 port_bond_work=0;
Uint8 port_bond_link=0;
Uint16 eth_comm_addr;
Uint16 eth_comm_addr_unuse;
char nc_mode_id,nc_mode_id_old,nr1107_id=0,boot_id=0,nc_id=0;
Uint16 server_factory_id,client_factory_id,comm_device_type;
Uint8 udp_frame_enable_all;
Uint8 eth_use_org_mac_unuse;
Uint8 udp_frame_enable[MAX_IP_NUM];
Uint8 iec103_ip_use[MAX_IP_NUM];
int bond_back_port = -1;
Uint8 en_net_init_script;                // 网卡初始化脚本，目前所有的procfile都已经支持network脚本，此处功能增加，按照默认不开启的原则设置参数

Uint32 ethernet_protocol;
Uint16 tcp_port_number;

Uint8 net_card_init_enable = 0;// 网卡初始化允许

static int tcplistensock = -1;
static int udprecvsock   = -1;
static int udpsendsock   = -1;

static struct  CLIENT  tcp_client[MAXCLIENT];
static struct  CONSOLE tcp_console[MAXCONSOLE];
static UDP_CONSOLE udp_console[MAXCONSOLE];
Uint8  time_103,wave_send_way;

Uint16 udp_send_heartbeat_num;              // 已经发送的UDP心跳报文个数
Uint16 udp_recv_heartbeat_num;              // 已经接收的UDP心跳报文个数
Uint16 udp_recv_data_num;                   // 已经接收的UDP数据报文个数
Uint16 tcp_send_heartbeat_num;              // 已经发送的TCP心跳报文个数
Uint16 tcp_send_data_broad_num;             // 已经发送的TCP数据广播报文个数
Uint16 tcp_send_data_unbroad_num;           // 已经发送的TCP数据非广播报文个数
Uint16 tcp_recv_heartbeat_num;              // 已经接收的TCP心跳报文个数
Uint16 tcp_recv_data_num;                   // 已经接收的TCP数据报文个数
Uint16 tcp_connected_node_num;              // 已经连接的TCP节点个数

// 网卡接口名称：独立MAC情况下驱动特殊处理，前调试网口和A网IP、MAC均一样，但是仅支持一个客户端连接；共享MAC下前调试网口地位等同于后面四个网口
static char *ifr_name_share[]={"eth0", "eth0:1", "eth0:2", "eth0:3","eth0:4","eth0:5"}; // 共享MAC或者环网模式
static char *ifr_name_indep[]={"eth0", "eth1", "eth2", "eth3", "eth4", "eth5"}; // 独立MAC模式

Uint8 recorder_udp_send_realdata_enable;
// client1-|
// client2-|
//         |--console1--app103
// client3-|
// client4-|

static int  listenTcp();
static void acceptTcpClient(FD103 *);
static void udpReadMessage(FD103 *);
static void tcpReadMessage(FD103 *);
static void delClientFromConsole(struct CLIENT *client);
static int  redundancyCheck(struct CLIENT *client,char *buf);
static void closeAllConn();
static void configBond();
static void configRn();
static int getNetcardMode(char*);
static int setNetcardMode(char);
static int updateRouterTable();
static int closeEthernetByMode(char mode_id);

#include "sockZJ.c"

//--------------------------------------------------------------------------------
//   Function: pingAfterMacChange
//      Input: unsigned long *p_ip : 待ping ip数组首地址,主机字节序
//             unsigned long ip_num :  待ping ip数目
//     Output: void
//     Return: int : 函数执行情况
//Description: ping网络中的ip,将ip的最低字节取反后ping
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-09 19:00    create,主要用于mac修改后反ping网络,通知交换机等
//--------------------------------------------------------------------------------
static int pingAfterMacChange(unsigned long const *p_ip, unsigned long ip_num)
{
    int    i;
    pid_t  lv_sub_process_pid;
    int    lv_pid_stat;
    unsigned long lv_ip;
    char lv_buffer[16];

    lv_sub_process_pid = vfork();
    if (0 == lv_sub_process_pid)
    {
        // 子进程的子进程去执行ping操作,使子进程能马上退出
        lv_sub_process_pid = vfork();
        if (0 == lv_sub_process_pid)
        {
            for (i = 0; i < ip_num; i++)
            {
                lv_sub_process_pid = vfork();
                if (0 == lv_sub_process_pid)
                {
                    lv_ip = p_ip[i];// 待ping ip
                    snprintf(lv_buffer, sizeof(lv_buffer), "%lu.%lu.%lu.%lu", LMSB(lv_ip), LNMSB(lv_ip), LNLSB(lv_ip), LLSB(~lv_ip));
                    if (execlp("ping", "ping", "-c", PING_TIMES_OF_MAC_CHANGE, "-s", PING_BYTES_OF_MAC_CHANGE, lv_buffer, NULL) < 0)
                    {
                        perror("IEC103 SYS: ping execlp error");
                    }
                    exit(0);
                }
            }
            exit(0);
        }
        exit(0);
    }
    else if (-1 != lv_sub_process_pid)
    {
        // 等待子进程返回
        waitpid(lv_sub_process_pid, &lv_pid_stat, 0);
    }
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: updateRouterTable
//      Input: void
//     Output: void
//     Return: int : 函数执行情况
//Description: 更新网卡的静态路由表
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     Liuwei       2014-02-13 14:00           create
//--------------------------------------------------------------------------------
int updateRouterTable(void *dp)
{
    int i,j,ret_val,lv_route_cnt=0,proc_flag;
    unsigned long lv_para;
    char lv_netseg_str[16],lv_netmask_str[16],lv_gateway_str[16],lv_shell_str[128];
    char devname[64];
    unsigned long d, g, m;
    int flgs, ref, use, metric, mtu, win, ir, r;
    ROUTE_INFO lv_route[20];
    char **lv_ifr_name;
    FILE *fp;

    if (net_card_init_enable != 1) return -1;

    if ( (nc_mode_id == ID_INDEPMAC_MODE) 
      || (nr1107_id == 1) )
    {
        lv_ifr_name = ifr_name_indep;
    }
    else
    {
        lv_ifr_name = ifr_name_share;
    }

    fp = fopen("/proc/net/route","r");
    if (fp == NULL)
    {
        PRINT_ERR_IEC103("/proc/net/route fopen failed");
    }
    else
    {
        if (fscanf(fp, "%*[^\n]\n") < 0) 
        { /* Skip the first line. */
            PRINT_ERR_IEC103("/proc/net/route Empty or missing line, or read error.");		   /* Empty or missing line, or read error. */
        }
        else
        {
            while (1) 
            {
                r = fscanf(fp, "%63s%lx%lx%X%d%d%d%lx%d%d%d\n",
                    devname, &d, &g, &flgs, &ref, &use, &metric, &m,
                    &mtu, &win, &ir);
                if (r != 11) 
                {
                    if ((r < 0) && feof(fp)) 
                    { /* EOF with no (nonspace) chars read. */
                        //PRINT_TIP_IEC103("/proc/net/route EOF with no (nonspace) chars read.");		   /* Empty or missing line, or read error. */
                        break;
                    }
                }
                else
                {
                    if ((flgs & 0x3) != 0x3)  // 只考虑由定值增加的路由，定值增加的路由一定是路由器型的
                    {
                        continue;
                    }
                    else
                    {
                        strncpy(lv_route[lv_route_cnt].Iface, devname, 64);
                        lv_route[lv_route_cnt].Destination = d;
                        lv_route[lv_route_cnt].Gateway = g;
                        lv_route[lv_route_cnt].Flags = flgs;
                        lv_route[lv_route_cnt].RefCnt = ref;
                        lv_route[lv_route_cnt].Use = use;
                        lv_route[lv_route_cnt].Metric = metric;
                        lv_route[lv_route_cnt].Mask = m;
                        lv_route[lv_route_cnt].MTU = mtu;
                        lv_route[lv_route_cnt].Window = win;
                        lv_route[lv_route_cnt].IRTT = ir;
                        lv_route[lv_route_cnt].Processed = 1;
                        lv_route[lv_route_cnt].Eth = MAX_IP_NUM;
                        for (i=0; i<MAX_IP_NUM; i++)
                        {
                            if (strcmp(devname,lv_ifr_name[i]) == 0)
                            {
                                lv_route[lv_route_cnt].Eth = i;
                                break;
                            }
                        }
                        lv_route_cnt++;
                        if (lv_route_cnt >= 20)
                        {
                            PRINT_ERR_IEC103("/proc/net/route item num is too lager.");
                            break;
                        }
                    }
                }
            }
        }
        fclose(fp);
    }

    //for (j=0; j<lv_route_cnt; j++)
    //{
    //    printf("%s  %lx  %lx  %X  %d  %d  %d  %lx  %d  %d  %d\n",lv_route[j].Iface,lv_route[j].Destination,lv_route[j].Gateway,lv_route[j].Flags,lv_route[j].RefCnt,
    //        lv_route[j].Use,lv_route[j].Metric,lv_route[j].Mask,lv_route[j].MTU,lv_route[j].Window,lv_route[j].IRTT);
    //}
    // 默认网关
    // 定值有效则处理路由信息
    if (default_gw != 0)
    {
        proc_flag = 0;
    } 
    // 定值无效则不处理路由信息
    else
    {
        proc_flag = 1;
    }

    // 删除旧路由，后续添加新路由
    if (default_gw_old != default_gw)
    {
        // 旧定值有效则需删除
        if (default_gw_old != 0)
        {
            for (j=0; j<lv_route_cnt; j++)
            {
                if ((lv_route[j].Processed == 1)
                    && (lv_route[j].Gateway == default_gw_old)
                    && (lv_route[j].Destination == 0)
                    && (lv_route[j].Mask == 0))
                {
                    snprintf(lv_shell_str, sizeof(lv_shell_str), "route del default gw %ld.%ld.%ld.%ld", LMSB(default_gw_old),LNMSB(default_gw_old),LNLSB(default_gw_old),LLSB(default_gw_old));
                    ret_val = system(lv_shell_str);
                    if ((ret_val < 0) || (WIFEXITED(ret_val) == 0) || (WEXITSTATUS(ret_val) !=0))
                    {
                        printf("IEC103 SYS: del default route failed!\n");
                    }
                    else
                    {
                        default_gw_old = 0;
                        //printf("IEC103 SYS: del default route success!\n");
                    }
                    lv_route[j].Processed = 0;
                    break;
                }
            }
        }
        // 旧定值无效不处理
        else
        {
            ;
        }
    } 
    // 查看路由是否还存在，不存在则后续添加新路由
    else
    {
        // 定值有效则寻找
        if (default_gw != 0)
        {
            for (j=0; j<lv_route_cnt; j++)
            {
                if ((lv_route[j].Processed == 1)
                    && (lv_route[j].Gateway == default_gw)
                    && (lv_route[j].Destination == 0)
                    && (lv_route[j].Mask == 0))
                {
                    proc_flag = 1;
                    break;
                }
            }
        } 
        // 定值无效不处理
        else
        {
            ;
        }
    }

    if (proc_flag == 0)
    {
        snprintf(lv_shell_str, sizeof(lv_shell_str), "route add default gw %ld.%ld.%ld.%ld", LMSB(default_gw),LNMSB(default_gw),LNLSB(default_gw),LLSB(default_gw));
        ret_val = system(lv_shell_str);
        if ((ret_val < 0) || (WIFEXITED(ret_val) == 0) || (WEXITSTATUS(ret_val) !=0))
        {
            printf("IEC103 SYS: system(\"%s\") exec failed!\n", lv_shell_str);
        }
        else
        {
            //printf("IEC103 SYS: system(\"%s\") exec success!\n", lv_shell_str);
        } 
        default_gw_old = default_gw;
    }

    // 网关定值
    for (i=0; i< MAX_IP_NUM; i++)
    {
        // 定值有效则处理路由信息
        if ((route_addr[i] != 0) && (dst_net_addr[i] != 0) && (dst_net_mask[i] != 0))
        {
            proc_flag = 0;
        } 
        // 定值无效则不处理路由信息
        else
        {
            proc_flag = 1;
        }

        // 删除旧路由，后续添加新路由
        if ((route_addr_old[i] != route_addr[i]) || (dst_net_addr_old[i] != dst_net_addr[i]) || (dst_net_mask_old[i] != dst_net_mask[i]))
        {
            // 旧定值有效则需删除
            if ((route_addr_old[i] != 0) && (dst_net_addr_old[i] != 0) && (dst_net_mask_old[i] != 0))
            {
                for (j=0; j<lv_route_cnt; j++)
                {
                    if ((lv_route[j].Processed == 1)
                        && (lv_route[j].Gateway == route_addr_old[i])
                        && (lv_route[j].Destination == (dst_net_addr_old[i]&dst_net_mask_old[i]))
                        && (lv_route[j].Mask == dst_net_mask_old[i]))
                    {
                        lv_para = dst_net_addr_old[i] & dst_net_mask_old[i];   // 目标网段应与子网掩码匹配
                        snprintf(lv_netseg_str, sizeof(lv_netseg_str), "%ld.%ld.%ld.%ld", LMSB(lv_para),LNMSB(lv_para),LNLSB(lv_para),LLSB(lv_para));
                        snprintf(lv_netmask_str, sizeof(lv_netmask_str), "%ld.%ld.%ld.%ld", LMSB(dst_net_mask_old[i]),LNMSB(dst_net_mask_old[i]),LNLSB(dst_net_mask_old[i]),LLSB(dst_net_mask_old[i]));
                        snprintf(lv_gateway_str, sizeof(lv_gateway_str), "%ld.%ld.%ld.%ld", LMSB(route_addr_old[i]),LNMSB(route_addr_old[i]),LNLSB(route_addr_old[i]),LLSB(route_addr_old[i]));    
                        snprintf(lv_shell_str, sizeof(lv_shell_str), "route del -net %s netmask %s gw %s", lv_netseg_str, lv_netmask_str, lv_gateway_str);  // 清除路由记录
                        ret_val = system(lv_shell_str);
                        if ((ret_val < 0) || (WIFEXITED(ret_val) == 0) || (WEXITSTATUS(ret_val) !=0))
                        {
                            printf("IEC103 SYS: system(\"%s\") exec failed!\n", lv_shell_str);
                        }
                        else
                        {
                            route_addr_old[i] = 0;
                            dst_net_addr_old[i] = 0;
                            dst_net_mask_old[i] = 0;
                            //printf("IEC103 SYS: system(\"%s\") exec success!\n", lv_shell_str);
                        }
                        lv_route[j].Processed = 0;
                        break;
                    }
                }
            } 
            // 旧定值无效不处理
            else
            {
                ;
            }
        } 
        // 查看路由是否还存在，不存在则后续添加新路由
        else
        {
            // 定值有效则寻找
            if ((route_addr[i] != 0) && (dst_net_addr[i] != 0) && (dst_net_mask[i] != 0))
            {
                for (j=0; j<lv_route_cnt; j++)
                {
                    if ((lv_route[j].Processed == 1)
                        && (lv_route[j].Gateway == route_addr[i])
                        && (lv_route[j].Destination == (dst_net_addr[i]&dst_net_mask[i]))
                        && (lv_route[j].Mask == dst_net_mask[i]))
                    {
                        proc_flag = 1;
                        break;
                    }
                }
            } 
            // 定值无效不处理
            else
            {
                ;
            }
        }

        if (proc_flag == 0)
        {
            lv_para = dst_net_addr[i] & dst_net_mask[i];   // 目标网段应与子网掩码匹配
            snprintf(lv_netseg_str, sizeof(lv_netseg_str), "%ld.%ld.%ld.%ld", LMSB(lv_para),LNMSB(lv_para),LNLSB(lv_para),LLSB(lv_para));
            snprintf(lv_netmask_str, sizeof(lv_netmask_str), "%ld.%ld.%ld.%ld", LMSB(dst_net_mask[i]),LNMSB(dst_net_mask[i]),LNLSB(dst_net_mask[i]),LLSB(dst_net_mask[i]));
            snprintf(lv_gateway_str, sizeof(lv_gateway_str), "%ld.%ld.%ld.%ld", LMSB(route_addr[i]),LNMSB(route_addr[i]),LNLSB(route_addr[i]),LLSB(route_addr[i]));
            snprintf(lv_shell_str, sizeof(lv_shell_str), "route add -net %s netmask %s gw %s", lv_netseg_str, lv_netmask_str, lv_gateway_str);  // 增加路由记录
            ret_val = system(lv_shell_str);
            if ((ret_val < 0) || (WIFEXITED(ret_val) == 0) || (WEXITSTATUS(ret_val) !=0))
            {
                printf("IEC103 SYS: system(\"%s\") exec failed!\n", lv_shell_str);
            }
            else
            {
                //printf("IEC103 SYS: system(\"%s\") exec success!\n", lv_shell_str);
            }
            route_addr_old[i] = route_addr[i];
            dst_net_addr_old[i] = dst_net_addr[i];
            dst_net_mask_old[i] = dst_net_mask[i];
        }
    }

    if (net_card_init_enable && en_net_init_script)
    {
        netInitScript();
    }

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: resetNetcard
//      Input: Uint8 type : 0：超级终端写入； 1：定值写入 ；2：定值写入且模式切换(主动发ping报文)
//     Output: void
//     Return: void
//Description: 初始化网卡.若只有一个网卡激活,则该网卡捆绑4个IP地址
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-09 19:00    增加控制字控制ip的有效性，ip有效时才初始化其对应网卡，
//                                      否则关闭其端口，该控制字只对一个网卡挂4个ip的情况有效
//  YanDengxue      2010-06-18 19:00    修改网卡MAC时先检测当前MAC是否与待修改MAC相等,修改MAC时会将网卡disable
//                                      去除网卡初始化计数改为由net_card_init_enable直接控制,该值在initEthernet中置1
//--------------------------------------------------------------------------------
void resetNetcard(Uint8 set_flag)
{
    struct sockaddr_in lv_sockaddr_in;
    unsigned long lv_mac_ip,lv_mac_set;
    unsigned long lv_ip_buffer[MAX_IP_NUM];
    unsigned long lv_ip_used_num=0;
    unsigned long lv_wr_ip[MAX_IP_NUM];
    unsigned char lrc_code;
    int i,j;
    char **lv_ifr_name;
    
    if((nc_mode_id == ID_BOND_MODE)&&(nr1107_id == 1))
    {
        for(i=MAX_IP_NUM-1;i>=0;i--)
        {
            if(bond_config&(1<<i))
            {
                bond_back_port = i;
                break;
            }
        }        
    }

    
    if ( (nc_mode_id == ID_INDEPMAC_MODE) 
      || (nr1107_id == 1) )
    {
        lv_ifr_name = ifr_name_indep;
    }
    else
    {
        lv_ifr_name = ifr_name_share;
    }
    
    for (i=0; i<MAX_IP_NUM; i++)
    {
        if(set_flag)
        {
            lv_wr_ip[i] = ip[i];                    // 根据网络参数定值设置网卡
        }
        else                    
        {
            lv_wr_ip[i] = netcard_ip[i];            // 根据超级终端设置的IP参数设置网卡
        }
    }
    
    // 等到应用程序开放初始化允许时才能初始化网卡（保证初始化时不是每个参数的回调函数都执行，而是最后执行一次）
    if ((net_card_init_enable != 0) && (lv_wr_ip[0] != 0))
    {
        for (i=0; i<MAX_IP_NUM; i++)
        {
            if((nc_mode_id == ID_BOND_MODE)&&(i==bond_back_port)&&(nr1107_id == 1))
            {
                // printf("mac %d is backup of bond mode\n",i);
                continue;
            }
                
            if ((i==0) || (iec103_ip_use[i] != 0))      // eth0缺省检测
            {
                if (getNetMac (lv_ifr_name[i], (struct sockaddr *)&lv_sockaddr_in) < 0)
                {
                    printf("resetNetcard getNetMac error, nc_ifr_name=%s\n",lv_ifr_name[i]);
                    return;
                }
                lv_mac_ip = ntohl(lv_sockaddr_in.sin_addr.s_addr);
                
                
                if (set_flag == 2)     // 网卡模式变化时固定发ping报文
                {
                    // 独立MAC模式检测所有设备eth0、eth1、eth2、eth3
                    if ( (nc_mode_id == ID_INDEPMAC_MODE)
                      || (nr1107_id == 1) )
                    {
						#ifdef P1010_CPU_TYPE
						lv_mac_set = ((lv_wr_ip[i]>>8)&0x00FF0000) | ((((lv_wr_ip[i]>>8)&0x0000FF00) + (lv_wr_ip[i]&0x0000FF00))&0x0000FF00) | (lv_wr_ip[i]&0x000000FF);
						#else
						lv_mac_set = lv_wr_ip[i];
						#endif
                        if ( ((lv_mac_ip >> 24) != 0xC2) || ((lv_mac_ip & 0xFFFFFF) != (lv_mac_set & 0xFFFFFF)) )
                        {
                            lv_mac_ip = (lv_mac_set & 0xFFFFFF) | 0xC2000000;
                            lv_sockaddr_in.sin_addr.s_addr = htonl(lv_mac_ip);
                            if (setNetMac(lv_ifr_name[i], (struct sockaddr *)&lv_sockaddr_in) < 0)
                            {
                                printf("resetNetcard setNetMac error, nc_ifr_name=%s, mac=0x%lx\n",lv_ifr_name[i], lv_mac_ip);
                                return;
                            }
                        }
                        lv_ip_buffer[lv_ip_used_num++] = lv_wr_ip[i];
                    }
                    else      // 非独立MAC模式仅检测eth0
                    {
						#ifdef P1010_CPU_TYPE
                        lv_mac_set = ((lv_wr_ip[0]>>8)&0x00FF0000) | ((((lv_wr_ip[0]>>8)&0x0000FF00) + (lv_wr_ip[0]&0x0000FF00))&0x0000FF00) | (lv_wr_ip[0]&0x000000FF);
						#else
						lv_mac_set = lv_wr_ip[0];
						#endif
                        if ( ((lv_mac_ip >> 24) != 0xC2) || ((lv_mac_ip & 0xFFFFFF) != (lv_mac_set & 0xFFFFFF)) )
                        {
                            lv_mac_ip = (lv_mac_set & 0xFFFFFF) | 0xC2000000;
                            lv_sockaddr_in.sin_addr.s_addr = htonl(lv_mac_ip);
                            if (setNetMac(lv_ifr_name[0], (struct sockaddr *)&lv_sockaddr_in) < 0)
                            {
                                printf("resetNetcard setNetMac error, nc_ifr_name=%s, mac=0x%lx\n",lv_ifr_name[0], lv_mac_ip);
                                return;
                            }
                        }
                        
                        for (j=0; j<MAX_IP_NUM; j++)
                        {
                            if (iec103_ip_use[j] != 0)
                            {
                                lv_ip_buffer[lv_ip_used_num++] = lv_wr_ip[j];
                            }
                        }
                        break;
                    }
                }
                else     // 仅对发生变化的发ping报文
                {
                    // 独立MAC模式检测所有设备eth0、eth1、eth2、eth3
                    if ( (nc_mode_id == ID_INDEPMAC_MODE)
                      || (nr1107_id == 1) )
                    {
						#ifdef P1010_CPU_TYPE
						lv_mac_set = ((lv_wr_ip[i]>>8)&0x00FF0000) | ((((lv_wr_ip[i]>>8)&0x0000FF00) + (lv_wr_ip[i]&0x0000FF00))&0x0000FF00) | (lv_wr_ip[i]&0x000000FF);
						#else
						lv_mac_set = lv_wr_ip[i];
						#endif
                        if ( ((lv_mac_ip >> 24) != 0xC2) || ((lv_mac_ip & 0xFFFFFF) != (lv_mac_set & 0xFFFFFF)) )
                        {
                            lv_mac_ip = (lv_mac_set & 0xFFFFFF) | 0xC2000000;
                            lv_sockaddr_in.sin_addr.s_addr = htonl(lv_mac_ip);
                            if (setNetMac(lv_ifr_name[i], (struct sockaddr *)&lv_sockaddr_in) < 0)
                            {
                                printf("resetNetcard setNetMac error, nc_ifr_name=%s, mac=0x%lx\n",lv_ifr_name[i], lv_mac_ip);
                                return;
                            }
                            
                            lv_ip_buffer[lv_ip_used_num++] = lv_wr_ip[i];
                        }
                    }
                    else      // 非独立MAC模式仅检测eth0
                    {
						#ifdef P1010_CPU_TYPE
                        lv_mac_set = ((lv_wr_ip[0]>>8)&0x00FF0000) | ((((lv_wr_ip[0]>>8)&0x0000FF00) + (lv_wr_ip[0]&0x0000FF00))&0x0000FF00) | (lv_wr_ip[0]&0x000000FF);
						#else
						lv_mac_set = lv_wr_ip[0];
						#endif
                        if ( ((lv_mac_ip >> 24) != 0xC2) || ((lv_mac_ip & 0xFFFFFF) != (lv_mac_set & 0xFFFFFF)) )
                        {
                            lv_mac_ip = (lv_mac_set & 0xFFFFFF) | 0xC2000000;
                            lv_sockaddr_in.sin_addr.s_addr = htonl(lv_mac_ip);
                            if (setNetMac(lv_ifr_name[0], (struct sockaddr *)&lv_sockaddr_in) < 0)
                            {
                                printf("resetNetcard setNetMac error, nc_ifr_name=%s, mac=0x%lx\n",lv_ifr_name[0], lv_mac_ip);
                                return;
                            }
                            
                            for (j=0; j<MAX_IP_NUM; j++)
                            {
                                if (iec103_ip_use[j] != 0)
                                {
                                    lv_ip_buffer[lv_ip_used_num++] = lv_wr_ip[j];
                                }
                            }
                        }
                        
                        break;
                    }
                }
            }
        }

        for (i=0; i<MAX_IP_NUM; i++)
        {
            if((nc_mode_id == ID_BOND_MODE)&&(i==bond_back_port)&&(nr1107_id == 1))
            {
                if (ifr_status[i] == 1)
                {                    
                    if (closeEthernet(lv_ifr_name[i]) == 1)
                    {
                        ifr_status[i] = 0;                        
                    }
                }
                continue;
            }
            if ((i==0) || (iec103_ip_use[i] != 0))      // eth0缺省检测
            {
                multicast_ip[i] = (~net_mask[i]) | lv_wr_ip[i];

                if (setNetIp(lv_ifr_name[i], lv_wr_ip[i]) < 0)     // 设置网卡ip
                {
                    printf("resetNetcard setNetIp error, nc_ifr_name=%s, ip=0x%lx\n",lv_ifr_name[i], lv_wr_ip[i]);
                    return;
                }
                if (setNetMask(lv_ifr_name[i], net_mask[i]) < 0)   // 设置网卡mask
                {
                    printf("resetNetcard setNetMask error, nc_ifr_name=%s, net_mask=0x%lx\n",lv_ifr_name[i], lv_wr_ip[i]);
                    return;
                }
                if (setNetBroadcastIp(lv_ifr_name[i], multicast_ip[i]) < 0)    // 设置网卡广播地址
                {
                    printf("resetNetcard setNetBroadcastIp error, nc_ifr_name=%s, multicast_ip=0x%lx\n",lv_ifr_name[i], lv_wr_ip[i]);
                    return;
                }
                
                netcard_ip[i] = lv_wr_ip[i];       // 将修改后的IP回写入网卡IP
                ifr_status[i] = 1;
            }
            else
            {
                if (ifr_status[i] == 1)
                {                    
                    if (closeEthernet(lv_ifr_name[i]) == 1)
                    {
                        ifr_status[i] = 0;                        
                    }
                }
            }
        }

        //setNetGateway(lv_ifr_name[0], gateway[0]);          // 网关设定
        
        pingAfterMacChange(lv_ip_buffer, lv_ip_used_num);

        if (getNetMac (lv_ifr_name[0], (struct sockaddr *)&lv_sockaddr_in) < 0)
        {
            printf("resetNetcard getNetMac error, nc_ifr_name=%s\n",lv_ifr_name[0]);
            return;
        }
        lv_mac_ip = ntohl(lv_sockaddr_in.sin_addr.s_addr);
        
        // 将修改后的MAC,IP,IP_MASK,NET_GATE信息写入NVRAM中
        sram_ctrl->uboot[13]=(lv_mac_ip>>16)&0xFF;
        sram_ctrl->uboot[14]=(lv_mac_ip>>8)&0xFF;
        sram_ctrl->uboot[15]=lv_mac_ip&0xFF;
        
        sram_ctrl->uboot[16]=(lv_wr_ip[0]>>24)&0xFF;
        sram_ctrl->uboot[17]=(lv_wr_ip[0]>>16)&0xFF;
        sram_ctrl->uboot[18]=(lv_wr_ip[0]>>8)&0xFF;
        sram_ctrl->uboot[19]=lv_wr_ip[0]&0xFF;
        
        sram_ctrl->uboot[20]=(net_mask[0]>>24)&0xFF;
        sram_ctrl->uboot[21]=(net_mask[0]>>16)&0xFF;
        sram_ctrl->uboot[22]=(net_mask[0]>>8)&0xFF;
        sram_ctrl->uboot[23]=net_mask[0]&0xFF;
        
//        sram_ctrl->uboot[24]=(gateway[0]>>24)&0xFF;
//        sram_ctrl->uboot[25]=(gateway[0]>>16)&0xFF;
//        sram_ctrl->uboot[26]=(gateway[0]>>8)&0xFF;
//        sram_ctrl->uboot[27]=gateway[0]&0xFF;
        
        sram_ctrl->uboot[28] = rn_config[0];
        sram_ctrl->uboot[29] = rn_config[1];
        
        // 计算校验和
        lrc_code = 0;
        for (i=0; i<63; i++)
        {
            lrc_code += sram_ctrl->uboot[i];            
        }
        sram_ctrl->uboot[63] = lrc_code;
        
        // 经过实测:独立MAC方式下，更改A/B/C/D网对应的IP或者MASK会引起网关在对应网段的路由信息删除，其他路由信息部受影响；
        // 共享MAC方式下，只有在A网投入，B/C/D网不投入的情况下，更改A网的IP或者MASK会引起所有路由信息删除。
        updateRouterTable(NULL);
    }

    // 以A口IP地址的低2字节为网口通讯地址
    eth_comm_addr = lv_wr_ip[0] & 0x0000FFFF;
    
    sockApp103ModeSet();

    return;
}

//--------------------------------------------------------------------------------
//   Function: resetNetcardbySet
//      Input: void
//     Output: void
//     Return: void
//Description: 定值更改IP回调函数
//--------------------------------------------------------------------------------
void resetNetcardbySet(void *dp)
{
    resetNetcard(1);
    if (net_card_init_enable && en_net_init_script)
    {
        netInitScript();
    }
//    printf("--resetNetcardbySet\n");
}

//--------------------------------------------------------------------------------
//   Function: resetNetcardbyTerminal
//      Input: void
//     Output: void
//     Return: void
//Description: 从超级终端上用ifconfig命令更改IP回调函数
//--------------------------------------------------------------------------------
void resetNetcardbyTerminal(void *dp)
{
    resetNetcard(0);
//    printf("--resetNetcardbyTerminal\n");
}

//--------------------------------------------------------------------------------
//   Function: udpFrameEnalbe
//      Input: void
//     Output: void
//     Return: void
//Description: udp报文使能控制字回调函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
void udpFrameEnalbe(void)
{
	int i=0;	
	for(i=0;i<MAX_IP_NUM;i++)
	{
		udp_frame_enable[i] = udp_frame_enable_all;
	}
}

//--------------------------------------------------------------------------------
//   Function: iec103TypeSet
//      Input: void
//     Output: void
//     Return: void
//Description: 设置网络103规约类型
//    <AUTHOR>    <MODIFYTIME>    <REASON>
//    LiDewen   2011-04-14 20:00  如果是广东103规约，置全部的app103连接规约为广东规约（NARI103应用层上增加在线定值），
//                                同时支持调试口或NARI103连接；
//                                如果是浙江、华东103规约（链路层为104，两者应用稍有不同），console连接置相应的app103连接规约为1，
//                                由于不发UDP心跳，NARI103不能连接；调试口不判UDP心跳可以连接；
//                                默认是NARI103规约，不支持浙江、华东103连接，支持调试口连接；
//--------------------------------------------------------------------------------
void iec103TypeSet(void)
{
    //int i;
    
    //for(i=0;i<MAXCONSOLE;i++)
    //{
    //    if(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)
    //    {
    //        tcp_console[i].app103->special_103_type |= PT103_GD;
    //    }
    //    else
    //    {
    //        tcp_console[i].app103->special_103_type &= ~PT103_GD;
    //    }
    //}
    
//    // 广东串口规约也用该控制字;暂时不用
//    for(i=0;i<2;i++)
//    {
//        if(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)
//        {
//            uart[i].app103->is_guangdong_103 = 1;
//        }
//        else
//        {
//            uart[i].app103->is_guangdong_103 = 0;
//        }
//    }
}

void initNetIec103(void)
{
    struct sockaddr_in addr;
    int i,fd_status,optval;

    for(i=0;i<MAXCONSOLE;i++)
    {
        tcp_console[i].console_idx = i;
    }
    for(i=0;i<MAXCLIENT;i++)
    {
        tcp_client[i].client_idx = i;
    }

    if (listenTcp() == 1)                   // 成功建立监听
    {
        addFd103Node(tcplistensock, (void *)acceptTcpClient, NULL, ACTIVE_NOW);
    }
    else                                    // 失败处理
    {
        if (tcplistensock > 0) close(tcplistensock);
        tcplistensock = -1;
    }

    bzero(&addr,sizeof(addr));
    
    if((udprecvsock = socket(AF_INET,SOCK_DGRAM,0)) < 0)
    {
        perror("IEC103 SYS: udprecvsock socket()");
    }
    else
    {
        i = 1;
        if (setsockopt(udprecvsock,SOL_SOCKET,SO_REUSEADDR,&i,sizeof(i)) < 0)
        {
            perror("IEC103 SYS: udprecvsock setsockopt()");
        }
        addr.sin_family      = AF_INET;
        addr.sin_port        = htons(pIec103->udp_recv_sock_no);    // 将套接字与端口号绑定
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(udprecvsock,(struct sockaddr *)&addr,sizeof(addr)) < 0)
        {
            perror("IEC103 SYS: udprecvsock bind()");
            close(udprecvsock);
            udprecvsock = -1;
        }
        else
        {
            fd_status = fcntl(udprecvsock,F_GETFL,0);
            if(fd_status==-1)
            {
                perror("IEC103 SYS: udprecvsock fcntl(F_GETFL)");
                close(udprecvsock);
                udprecvsock = -1;
            }
            else if (fcntl(udprecvsock,F_SETFL,fd_status|O_NONBLOCK) == -1)        // 设置套接字为非阻塞态
            {
                perror("IEC103 SYS: udprecvsock fcntl(F_SETFL)");
                close(udprecvsock);
                udprecvsock = -1;
            }
            else
            {
                addFd103Node(udprecvsock,  (void *)udpReadMessage, NULL, ACTIVE_NOW);
            }
        }
    }

    if((udpsendsock = socket(AF_INET,SOCK_DGRAM,0)) < 0)
    {
        perror("IEC103 SYS: udpsendsock socket()");
    }
    else
    {
        i = 1;
        if (setsockopt(udpsendsock,SOL_SOCKET,SO_REUSEADDR,&i,sizeof(i)) < 0)
        {
            perror("IEC103 SYS: udpsendsock setsockopt()");
        }
        addr.sin_family      = AF_INET;
        addr.sin_port        = htons(pIec103->udp_send_sock_no);    // 将套接字与端口号绑定
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(udpsendsock,(struct sockaddr *)&addr,sizeof(addr)) < 0)
        {
            perror("IEC103 SYS: udpsendsock bind()");
            close(udpsendsock);
            udpsendsock = -1;
        }
        else
        {
            optval = 1;
            fd_status = fcntl(udpsendsock,F_GETFL,0);
            if (fd_status==-1)
            {
                perror("IEC103 SYS: udpsendsock fcntl(F_GETFL)");
                close(udpsendsock);
                udpsendsock = -1;
            }
            else if (fcntl(udpsendsock,F_SETFL,fd_status|O_NONBLOCK) == -1)        // 设置套接字为非阻塞态
            {
                perror("IEC103 SYS: udpsendsock fcntl(F_SETFL)");
                close(udpsendsock);
                udpsendsock = -1;
            }
            else if (setsockopt(udpsendsock,SOL_SOCKET,SO_BROADCAST,(char *)&optval,sizeof(optval)) < 0)
            {
                perror("IEC103 SYS: udpsendsock setsockopt()");
                close(udpsendsock);
                udpsendsock = -1;
            }
        }
    }
    
    if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)
     || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103)
     || (ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103))
    {
        if (zjListenTcp() == 1)             // 成功建立监听
        {
            addFd103Node(zj_tcplistensock, (void *)zjAcceptTcpClient, NULL, ACTIVE_NOW);
        }
        else                                // 失败处理
        {
            if (zj_tcplistensock > 0) close(zj_tcplistensock);
            zj_tcplistensock = -1;
        }        
    }

    return;
}

void sockApp103ModeSet(void)
{
    int i;

    for(i=0;i<MAXCONSOLE;i++)
    {
        tcp_console[i].app103->addr         = (char)eth_comm_addr;  // 先用该地址。若为浙江103规约，连接后再替换
        tcp_console[i].app103->mode_103     = 0;
        tcp_console[i].app103->time_103     = time_103;
        tcp_console[i].app103->wave_send_way= wave_send_way;
        tcp_console[i].app103->console = &tcp_console[i];
        tcp_console[i].app103->is_serial_port = 0;
    }

    return;
}

static int listenTcp()
{
    struct sockaddr_in server;
    int i;

    if ((tcplistensock = socket(AF_INET,SOCK_STREAM,0)) < 0)
    {
        perror("IEC103 SYS: tcplistensock socket()");
        return 0;
    }

    i = 1;
    if (setsockopt(tcplistensock,SOL_SOCKET,SO_REUSEADDR,&i,sizeof(i)) < 0)
    {
        perror("IEC103 SYS: tcplistensock setsockopt()");
        return 0;
    }

    memset(&server,0,sizeof(server));
    server.sin_family      = AF_INET;
    server.sin_port        = htons(pIec103->tcp_sock_no);
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(tcplistensock,(struct sockaddr *)&server,sizeof(server)) < 0)
    {
        perror("IEC103 SYS: tcplistensock bind()");
        return 0;
    }

    i = fcntl(tcplistensock,F_GETFL,0);
    if(i==-1)
    {
        perror("IEC103 SYS: tcplistensock fcntl()");
        return 0;
    }
    if (fcntl(tcplistensock,F_SETFL,i|O_NONBLOCK) == -1)
    {
        perror("IEC103 SYS: tcplistensock fcntl()");
        return 0;
    }
    
    if (listen(tcplistensock, MAXCLIENT) < 0)
    {
        perror("IEC103 SYS: tcplistensock listen()");
        return 0;
    }

    return 1;
}

static void acceptTcpClient(FD103 *dp)
{
    struct sockaddr_in local_sockaddr,client_sockaddr;
    socklen_t addrlength;
    int i,conn,fd_status,ret_val;

    addrlength = sizeof(struct sockaddr_in);
    conn = accept(tcplistensock,(struct sockaddr*)&client_sockaddr,(socklen_t *)&addrlength);
    if(conn < 0)
    {
        perror("IEC103 SYS: acceptTcpClient fail");
        closeAllConn();
        initNetIec103();
        return;
    }
    else if(conn<3)
    {
        PRINT_TIP_IEC103("accept got fd %d\n",conn);
    }
    
    // 设置非阻塞标志。当TCP强行断开时，通过TCP发送可以判出；否则会陷入阻塞
    fd_status = fcntl(conn,F_GETFL,0);
    if (fd_status==-1)
    {
        perror("IEC103 SYS: acceptTcpClient fcntl(F_GETFL)");
        close(conn);
        PRINT_TIP_IEC103("conn is %d!\n",conn);
        return;
    }
    if (fcntl(conn,F_SETFL,fd_status|O_NONBLOCK) == -1)
    {
        perror("IEC103 SYS: acceptTcpClient fcntl(F_SETFL)");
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

            printf("IEC103 TIP: Tcp client[%d] accepted, 103link, src=\"%s:%u\", ", i, inet_ntoa(tcp_client[i].client_addr), tcp_client[i].client_port);
            printf("dst=\"%s:%u\"\n", inet_ntoa(tcp_client[i].local_addr), tcp_client[i].local_port);
            
            addFd103Node(conn, (void *)tcpReadMessage, &tcp_client[i], ACTIVE_NOW);

            return;
        }
//        else
//        {
//          ---------仍有问题：当有2个节点地址不同，但IP相同时，第2个永远连接不上。故封闭。------------
//          // 若IP地址相同，则认为是同个连接再次连接(如网络中断后对侧比本侧先判断出断，再次连接)
//          // 将前个删除，启用新的
//          if(tcp_client[i].clientip==addr.sin_addr.s_addr)
//          {
//                printf("Iec103 Tcp client again connected,ip=%s\n",inet_ntoa(*((struct in_addr*)&addr.sin_addr.s_addr)) );
//
//              delFdNode(tcp_client[i].fd);
//              close(tcp_client[i].fd);
//
//              tcp_client[i].fd = conn;
//                addFdNode(conn, (void *)tcpReadMessage, &tcp_client[i],ACTIVE_NOW);
//
//              return;
//          }
//        }
    }
    
    printf("IEC103 ERR: Tcp client reach uplimit and fail to accecpt, 103link, src=\"%s:%u\", ", inet_ntoa(client_sockaddr.sin_addr), ntohs(client_sockaddr.sin_port));
    printf("dst=\"%s:%u\"\n", inet_ntoa(local_sockaddr.sin_addr), ntohs(local_sockaddr.sin_port));

    close(conn);

    return;
}

static void closeTcpClient(struct CLIENT *p_client)
{
    if( (p_client != NULL) && (p_client->iscon == 1) )
    {
        if(p_client->console != NULL)
        {
            delClientFromConsole(p_client);
        }
        
        if (p_client->fd > 0)
        {
            delFd103Node(p_client->fd);
            close(p_client->fd);
        }

        printf("IEC103 TIP: Tcp client[%d] closed, src=\"%s:%u\", ", p_client->client_idx, inet_ntoa(p_client->client_addr), p_client->client_port);
        printf("dst=\"%s:%u\"\n", inet_ntoa(p_client->local_addr), p_client->local_port);
        
        p_client->fd = -1;
        p_client->iscon = 0;
        p_client->console = NULL;
        p_client->client_addr.s_addr = 0;
        p_client->local_addr.s_addr = 0;
        p_client->client_port = 0;
        p_client->local_port = 0;
        
        p_client = NULL;
    }

    return;
}

static void closeAllConn()
{
    int i;

    if (tcplistensock > 0)
    {
        delFd103Node(tcplistensock);
        close(tcplistensock);
        tcplistensock = -1;
    }
    
    if (udprecvsock > 0)
    {
        delFd103Node(udprecvsock);
        close(udprecvsock);
        udprecvsock = -1;
    }

    if (udpsendsock > 0)
    {
        close(udpsendsock);
        udpsendsock = -1;
    }
    
    for(i=0;i<MAXCLIENT;i++)
    {
        closeTcpClient(&tcp_client[i]);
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

static void tcpReadMessage(FD103 *dp)
{
    int i,num,offset,check_result;
    Uint16 head1,head2,src_addr,dst_addr;//msg_num; // 消除cgel not used告警
    Uint32 length;
    struct CLIENT *client;

    client = (struct CLIENT *)(dp->arg);
    if (client == NULL)
    {
        PRINT_ERR_IEC103("client == NULL");
        return;
    }
    
    if (dp->rd_cursor >= sizeof(dp->buf))
    {
        PRINT_ERR_IEC103("receive_buffer is full");
        dp->rd_cursor = 0;
        return;
    }

    if (dp->fd <= 0)
    {
        PRINT_ERR_IEC103("error fd <= 0");
        return;
    }

    num = read(dp->fd,dp->buf+dp->rd_cursor,sizeof(dp->buf)-dp->rd_cursor);
    if(num>0)
    {
        dp->rd_cursor += num;
        
        if (dp->rd_cursor > sizeof(dp->buf))
        {
            PRINT_ERR_IEC103("receive_buffer is full");
            dp->rd_cursor = 0;
            return;
        }

        while(dp->rd_cursor>=8)
        {
            offset = 0;
            head1 = getInt16(dp->buf,&offset);
            length = getInt32(dp->buf,&offset);
            head2 = getInt16(dp->buf,&offset);

            if( (head1==0xEB90)&&(head2==0xEB90) )
            {
                if ((length + 8) >= sizeof(dp->buf))
                {
                    dp->rd_cursor = 0;
                    PRINT_ERR_IEC103("receice_length(=%lu) > buffer_max_length(=%u)", (length + 8), MAX_FD103_BUF_LEN);
                    return;
                }

                if( dp->rd_cursor>=(length+8) )
                {
                    getInt16(dp->buf,&offset);                   // 源厂站地址
                    src_addr=getInt16(dp->buf,&offset);          // 源设备地址
                    getInt16(dp->buf,&offset);                   // 目标厂站地址
                    dst_addr=getInt16(dp->buf,&offset);          // 目标设备地址
                    getInt16(dp->buf,&offset);          // 数据编号 // 消除cgel not used告警

                    // 有效报文帧应满足如下任意条件：1.节点地址等于装置地址；2.节点地址为广播地址；3.链路层最后一个字为0xEB90(调试软件专用)
                    if((dst_addr==eth_comm_addr) || (dst_addr==0xffff) || ((dp->buf[26]==0x90) && (dp->buf[27]==0xEB)))
                    {
                        check_result = redundancyCheck(client,dp->buf);

                        if(check_result==1)
                        {
                            client->console->app103->node_addr = src_addr;

                            // linkprocess 与 app103之间使用fifo通信
                            sendToAppFifo(dp->buf+28,length-20,client->console->app103->port);
//                            procAsdu(client->console->app103,(struct ASDU*)(dp->buf+28),length-20);

                            if(length>20)
                            {
                                tcp_recv_data_num++;
                                writeOutVarVal(&tcp_recv_data_num);
                            }
                            else
                            {
                                tcp_recv_heartbeat_num++;
                                writeOutVarVal(&tcp_recv_heartbeat_num);
                            }
                        }
                        else if(check_result==-1)
                        {
                            PRINT_ERR_IEC103("client add console fail and closeTcpClient, src_addr=%d",src_addr);
                            closeTcpClient(client);
                            
                            return;
                        }
                    }

                    // 加此判断是PMU实测，当PMU主站读取暂态文件，但procAsdu处理225发送失败后关闭端口，通过delFd103Node调用后dp->rd_cursor=0;
                    // 若不加入本判断会导致非法退出(HTM RELEASE)
                    if( dp->rd_cursor>=(length+8) )
                    {
                        dp->rd_cursor -= (length+8);
                        memmove(dp->buf,dp->buf+length+8,dp->rd_cursor);
                    }
                }
                else break;
            }
            else
            {
                PRINT_ERR_IEC103("the head char was not 0xEB90");
                
                for(i=0;i<(dp->rd_cursor-8);i++)
                {
                    offset = i;
                    head1 = getInt16(dp->buf,&offset);
                    length = getInt32(dp->buf,&offset);
                    head2 = getInt16(dp->buf,&offset);
                    if( (head1==0xEB90) && (head2==0xEB90) && ((length + 8) < sizeof(dp->buf)) )
                    {
                        dp->rd_cursor -= i;
                        memmove(dp->buf,dp->buf+i,dp->rd_cursor);
                        break;
                    }
                }

                if((i+8)==dp->rd_cursor)
                    dp->rd_cursor = 0;
            }
        }
    }
    else if(num==0)
    {
        PRINT_TIP_IEC103("passive close");
        closeTcpClient(client);
    }
    else if(num<0)
    {
        if((errno!=EINTR) && (errno!=EAGAIN))
        {
            perror("IEC103 SYS: tcpReadMessage(), read failure");
            closeTcpClient(client);
        }
    }

    checkMsgToSend();

    return;
}

static Uint16 udp_console_connected_addr=0;
// UDP校验数据编号
static int checkUdpFrameValid(Uint32 recv_ip,Uint16 src_addr,char *buf)
{
    int ret = 0,i,flag=0;
    Uint16 msg_num,console_index=0;

    msg_num = (buf[17]<<8)|buf[16];

    for(i=0;i<MAXCONSOLE;i++)
    {
        // 已经接收过UDP数据的后台
        if( src_addr==udp_console[i].addr )
        {
            //如果该后台已经超时，则重新保存数据编号，本次不校验
            if(udp_console[i].used==0)
            {
            	udp_console[i].used = 1;
            	udp_console[i].msg_num = msg_num;
            	udp_console[i].clientip = recv_ip;
            	udp_console[i].udp_timeout = 0;
            	flag = 1;
            }
            console_index = i;
            break;
        }
    }
    
    if(flag==1) return 1;

    // 新后台
    if(i == MAXCONSOLE)
    {
        udp_console[udp_console_connected_addr].msg_num = msg_num;
        udp_console[udp_console_connected_addr].clientip = recv_ip;
        udp_console[udp_console_connected_addr].addr = src_addr;
        udp_console[udp_console_connected_addr].udp_timeout = 0;
        udp_console[udp_console_connected_addr].used = 1;

        udp_console_connected_addr++;
        if(udp_console_connected_addr>=MAXCONSOLE)
            udp_console_connected_addr = 0;

        return 1;
    }
    // 已经连接的后台则需要校验数据编号
    else
    {
// 数据编号从0—65535循环计数，其接收报文数据编号的合法性判别是：
// X为新收到报文的数据编号；Y为原来保留的数据编号：
// 1.   X > Y 若 (X – Y) > 10000则X编号无效该报文不处理；若（X – Y）<= 10000则X编号有效该报文处理，同时刷新Y编号。
// 2.   X < = Y若 （Y – X）< 45535则X编号无效该报文不处理；若（Y – X）>= 45535则X编号有效该报文处理，同时刷新Y编号。
        if(msg_num > udp_console[console_index].msg_num)
        {
            if( (msg_num-udp_console[console_index].msg_num)<=10000 ) ret = 1;
        }
        else
        {
            if( (udp_console[console_index].msg_num-msg_num)>=45535 ) ret = 1;
        }
        if(ret==1)
        {
            udp_console[console_index].msg_num = msg_num;
            udp_console[console_index].udp_timeout = 0;
        }
    }

    return ret;
}

//--------------------------------------------------------------------------------
//   Function: udpReadMessage
//      Input: FD103 *dp
//     Output: FD103 *dp
//     Return: void
//Description: 判断UDP接收端口是否有收到新的数据
//             UDP接收后台下发的心跳报文及处理如"信号复归"等RCS-9700通过UDP下发的命令(信号复归RCS-9700为广播报文下发来的)
//             RCS-9698C的网络对时也是UDP广播报文
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-07-08 16:00   udp对时及命令报文处理与TCP分开,以避免传递的NULL指针出现问题
//--------------------------------------------------------------------------------
static void udpReadMessage(FD103 *dp)
{
    struct sockaddr_in addr;
    int length,addr_len,offset,check_result;
    Uint16 head1,head2,src_addr,dst_addr;//msg_num; // 消除cgel not used告警
    struct ASDU *asdu_p;

    addr_len = sizeof(struct sockaddr);
    
    if (dp->fd <= 0)
    {
        PRINT_ERR_IEC103("error fd <= 0");
        return;
    }
    dp->rd_cursor = recvfrom(dp->fd,dp->buf,sizeof(dp->buf),0,(struct sockaddr *)&addr,(socklen_t *)&addr_len);

    if(dp->rd_cursor > 0)
    {
        offset  = 0;
        head1   = getInt16(dp->buf,&offset);
        length  = getInt32(dp->buf,&offset);
        head2   = getInt16(dp->buf,&offset);
        getInt16(dp->buf,&offset);
        src_addr = getInt16(dp->buf,&offset);
        getInt16(dp->buf,&offset);
        dst_addr = getInt16(dp->buf,&offset);
        getInt16(dp->buf,&offset); // 消除cgel not used告警

        if((head1==0xEB90)&&(head2==0xEB90)&&(dp->rd_cursor==(length+8)) )
        {
            // 有效报文帧应满足如下任意条件：1.节点地址等于装置地址；2.节点地址为广播地址；3.链路层最后一个字为0xEB90(调试软件专用)
            if(dst_addr==eth_comm_addr || dst_addr==0xffff || ((dp->buf[26]==0x90) && (dp->buf[27]==0xEB)))
            {
                check_result = checkUdpFrameValid(addr.sin_addr.s_addr,src_addr,dp->buf);
                if( check_result==1 ) 
                {
                    if (dp->rd_cursor > 28)
                    {
                        asdu_p = (struct ASDU *)(dp->buf + 28);
                        if (6 == asdu_p->type)
                        {
                            timeSynchrUdp((ASDU6 const *)asdu_p);
                        }
                        else if (20 == asdu_p->type)
                        {
                            commandTrUdp((ASDU20 const *)asdu_p);
                        }
                    }
                }
                else if(check_result==-1)
                    return;
            }
        }

        // 报文统计
        if(length>20)
        {
            udp_recv_data_num++;
            writeOutVarVal(&udp_recv_data_num);
        }
        else
        {
            udp_recv_heartbeat_num++;
            writeOutVarVal(&udp_recv_heartbeat_num);
        }
    }

    checkMsgToSend();

    return;
}

//--------------------------------------------------------------------------------
//   Function: sendTcpFrame
//      Input: struct CONSOLE *console :
//             char *asdu :
//             int length :
//     Output: void
//     Return: int : 函数执行情况
//Description: TCP报文发送函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-06-24 21:00   增加TCP报文重发机制,增强容错处理
//   YanDengxue     2010-08-18 15:00   103上送报文发现有丢数据现象,增加对发送字节的检测
//                                     若有客户端需多次发送另外客户端发送失败,则保证未发完数据的客户端把数据发完
//--------------------------------------------------------------------------------
static int sendTcpFrame(struct CONSOLE *p_console, char *asdu, int length)
{
    int8 lv_client_send_success[4];
    int8 lv_client_send_failed;
    int8 lv_client_send_not_finish;
    Uint16 lv_resend_times;
    int32 lv_client_send_length[4];
    char const *lv_client_p_msg[4];
    struct timespec lv_elapse_time;
    struct TCPMSG msg;
    int i,ret,errsv;
    
    if(p_console == NULL)
    {
        PRINT_ERR_IEC103("p_console == NULL");
        return -1;
    }

    msg.head1[0]             = 0x90;
    msg.head1[1]             = 0xEB;
    msg.length[0]            = LLSB(length+20);
    msg.length[1]            = LNLSB(length+20);
    msg.length[2]            = LNMSB(length+20);
    msg.length[3]            = LMSB(length+20);
    msg.head2[0]             = 0x90;
    msg.head2[1]             = 0xEB;
    msg.src_factory_id[0]    = LSB(server_factory_id);
    msg.src_factory_id[1]    = MSB(server_factory_id);
    msg.src_addr[0]          = LSB(p_console->server_addr);
    msg.src_addr[1]          = MSB(p_console->server_addr);
    msg.dst_factory_id[0]    = LSB(p_console->factory_id);
    msg.dst_factory_id[1]    = MSB(p_console->factory_id);
    msg.dst_addr[0]          = LSB(p_console->client_addr);
    msg.dst_addr[1]          = MSB(p_console->client_addr);
    msg.data_num[0]          = LSB(p_console->tcp_send_msg_num);
    msg.data_num[1]          = MSB(p_console->tcp_send_msg_num);
    msg.device_type[0]       = LSB(43);
    msg.device_type[1]       = MSB(43);
    msg.device_state[0]      = LSB(0x0050);
    msg.device_state[1]      = MSB(0x0050);
    msg.first_router_addr[0] = 0;
    msg.first_router_addr[1] = 0;
    msg.last_router_addr[0]  = 0;
    msg.last_router_addr[1]  = 0;
    msg.reserve1[0]          = LSB(0xffff);
    msg.reserve1[1]          = MSB(0xffff);
    memcpy(msg.data,asdu,length);
 
    // 重发次数清零
    lv_resend_times = 0;

    for(i=0; i<4; i++)
    {
        // 发送成功标识清零
        lv_client_send_success[i] = 0;
    
        // 初始化发送长度及发送指针
        lv_client_send_length[i] = length + 28;
        lv_client_p_msg[i] = (char const *)&msg;
    }
    
    do
    {
        lv_client_send_failed = 0;// 清零发送失败标识
        lv_client_send_not_finish = 0;// 报文后续帧标识清零

        // 当前client发送成功标识为0,则发送数据
        for(i=0; i<4; i++)
        {
            if ((NULL != p_console) && (NULL != p_console->client[i]) && (p_console->client[i]->fd > 0) && (0 == lv_client_send_success[i]))
            {
                
                // 发送数据,若失败则置失败标识,成功置当前client成功标识为1
                ret = write(p_console->client[i]->fd, lv_client_p_msg[i], lv_client_send_length[i]);
                if (ret <= 0)
                {
                    errsv = errno;
                    perror("IEC103 SYS: sendTcpFrame");
                    if ((p_console != NULL) && (p_console->client[i] != NULL))
                    {
                        printf("IEC103 ERR: client%d%c[%s:%u]-- ", p_console->console_idx, i+'A', inet_ntoa(p_console->client[i]->client_addr), p_console->client[i]->client_port);

                        if ((ECONNRESET == errsv) || (EPIPE == errsv))
                        {
                            printf("encounter ECONNRESET or EPIPE (errno=%d), close the connection\n", errsv);
                            closeTcpClient(p_console->client[i]);
                            return -1;
                        }
                        else if(lv_resend_times > MAX_TCP_RESEND_TIMES)
                        {
                            printf("resend_times = %u > %u, close the connection\n", lv_resend_times, MAX_TCP_RESEND_TIMES);
                            closeTcpClient(p_console->client[i]);
                            return -1;
                        }
                        else
                        {
                            printf("resend_times = %u\n", lv_resend_times);
                            lv_client_send_failed = 1;// 置发送失败标识
                        }
                    }
                    else
                    {
                        PRINT_ERR_IEC103("client has been closed, p_console=%ld, p_console->client[i]=%ld", (Uint32)p_console, (Uint32)p_console->client[i]);
                        return -1;
                    }
                }
                else
                {
                    lv_client_send_length[i] -= ret;
                    if (lv_client_send_length[i] > 0)
                    {
                        lv_client_p_msg[i] += ret;
                        lv_client_send_not_finish = 1;// 报文未发完,有后续帧
                    }
                    else
                    {
                        lv_client_send_success[i] = 1;// 置当前client成功标识为1
                    }
                }
            }
        }

        // 若有client发送失败或未发送完成,则等待100ms后重发(先判断未发送完成,保证未发完数据的客户端把数据发完)
        if (0 != lv_client_send_not_finish)
        {
            // 等待100ms后重发
            lv_elapse_time.tv_sec  = 0;
            lv_elapse_time.tv_nsec = 100000000;
            nanosleep(&lv_elapse_time, NULL);
            lv_resend_times = 0;// 重发计数清0
        }
        else if (0 != lv_client_send_failed)
        {
            // 等待100ms后重发
            lv_elapse_time.tv_sec  = 0;
            lv_elapse_time.tv_nsec = 100000000;
            nanosleep(&lv_elapse_time, NULL);
            lv_resend_times++;// 重发计数
        }
    } while ((0 != lv_client_send_failed) || (0 != lv_client_send_not_finish));

    p_console->tcp_send_msg_num++;      // 同一个节点（node或console）不论是单网还是多网，其数据编号是相同的。

    if(length)
    {
        tcp_send_data_unbroad_num++;
        writeOutVarVal(&tcp_send_data_unbroad_num);
    }
    else
    {
        tcp_send_heartbeat_num++;
        writeOutVarVal(&tcp_send_heartbeat_num);
    }

    return 0;
}

static void sendUdpFrame(char *asdu, int length,Uint32 cast_ip)
{
    struct sockaddr_in to_addr;
    static Uint16 udp_send_msg_num=0;
    struct TCPMSG msg;
    int i;
   
    memset(&msg,0,length+28);// length=0
    
    msg.head1[0]             = 0x90;
    msg.head1[1]             = 0xEB;
    msg.length[0]            = LLSB(length+20);
    msg.length[1]            = LNLSB(length+20);
    msg.length[2]            = LNMSB(length+20);
    msg.length[3]            = LMSB(length+20);
    msg.head2[0]             = 0x90;
    msg.head2[1]             = 0xEB;
    msg.src_factory_id[0]    = LSB(server_factory_id);
    msg.src_factory_id[1]    = MSB(server_factory_id);
    msg.src_addr[0]          = LSB(eth_comm_addr);
    msg.src_addr[1]          = MSB(eth_comm_addr);
    msg.dst_factory_id[0]    = 0;
    msg.dst_factory_id[1]    = 0;
    msg.dst_addr[0]          = LSB(0xffff);
    msg.dst_addr[1]          = MSB(0xffff);
    msg.data_num[0]          = LSB(udp_send_msg_num);
    msg.data_num[1]          = MSB(udp_send_msg_num);
    udp_send_msg_num++;
    msg.device_type[0]       = LSB(43);
    msg.device_type[1]       = MSB(43);
    msg.device_state[0]      = LSB(0x0050);
    msg.device_state[1]      = MSB(0x0050);
    msg.first_router_addr[0] = 0;
    msg.first_router_addr[1] = 0;
    msg.last_router_addr[0]  = 0;
    msg.last_router_addr[1]  = 0;
    msg.reserve1[0]          = LSB(0xffff);
    msg.reserve1[1]          = MSB(0xffff);

    bzero((char *)&to_addr, sizeof(to_addr));
    to_addr.sin_family = AF_INET;
    to_addr.sin_port = htons(pIec103->udp_send_sock_no);
    to_addr.sin_addr.s_addr = htonl(cast_ip);

    if (udpsendsock <= 0)
    {
        PRINT_ERR_IEC103("udpsendsock <= 0");
        return;
    }
    i = sendto(udpsendsock,(const void *)&msg,length+28,0,(struct sockaddr *)&to_addr,sizeof(to_addr));
    if(i<0) perror("IEC103 SYS: sendUdpFrame(), udp sendto");

    udp_send_heartbeat_num++;
    writeOutVarVal(&udp_send_heartbeat_num);

    return;
}

//--------------------------------------------------------------------------------
//   Function: checkMsgToSend
//      Input: void
//     Output: void
//     Return: void
//Description: TCP报文发送函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                      造成此处buffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
void checkMsgToSend(void)
{
    static char asdu[SOCK_BUFFER_MAX_LENGTH];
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
        
        if( (tcp_console[lv_idx].used == 1) && (tcp_console[lv_idx].is_104_link == 0) )
        {
            p_app103 = tcp_console[lv_idx].app103;
            pthread_mutex_lock(&(p_app103->msg_send_mutex));            
            while(msg_cnt < 20)
            {
                asdu_len = getAsdu1(p_app103, asdu);
                if(asdu_len <= 0) break;

                if(sendTcpFrame(&tcp_console[lv_idx], asdu, asdu_len) < 0)
                {
                    PRINT_ERR_IEC103("console[%d] send lv1 data failed", lv_idx);
                	pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                	return;
                }
                msg_cnt++;
                if(msg_cnt == 20)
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
        
        if( (tcp_console[lv_idx].used == 1) && (tcp_console[lv_idx].is_104_link == 0) )
        {
            p_app103 = tcp_console[lv_idx].app103;
            pthread_mutex_lock(&(p_app103->msg_send_mutex));
            while(msg_cnt < 20)
            {
                asdu_len = getAsdu2(p_app103, asdu);
                if(asdu_len <= 0) break;

                if(sendTcpFrame(&tcp_console[lv_idx], asdu, asdu_len) < 0)
                {
                    PRINT_ERR_IEC103("console[%d] send lv2 data failed", lv_idx);
                	pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                	return;
                }
                msg_cnt++;
                if(msg_cnt == 20)
                {
                	pthread_mutex_unlock(&(p_app103->msg_send_mutex));
                	return;
                }
            }
            pthread_mutex_unlock(&(p_app103->msg_send_mutex));
        }
    }
	
	return;
}

static struct CONSOLE* addClientToConsole(struct CLIENT *p_client, char *buf)
{
    int i,offset=8;
    Uint16 client_equip_addr,client_factory_id,server_equip_addr;   //,server_factory_id;
//    Uint16 src_node_addr,local_src_factory_id;

    client_factory_id = getInt16(buf,&offset);
    client_equip_addr = getInt16(buf,&offset);
    offset += 2;
    server_equip_addr = getInt16(buf,&offset);

    for(i=0;i<MAXCONSOLE;i++)
    {
        if( tcp_console[i].used==1 && tcp_console[i].client_addr==client_equip_addr && tcp_console[i].is_104_link==0 )
        {
            if(tcp_console[i].client[0]==NULL)
            {
                tcp_console[i].client[0] = p_client;       // 此时认为是重连A网
                printf("IEC103 TIP: client[%d] add to console[%d] as net A connection, src_addr=%u\n", p_client->client_idx, i, client_equip_addr);
                return &tcp_console[i];
            }
            else
            {
                if(tcp_console[i].client[1]==NULL)
                {
                    tcp_console[i].client[1] = p_client;       // 此时认为是双网
                    printf("IEC103 TIP: client[%d] add to console[%d] as net B connection, src_addr=%u\n", p_client->client_idx, i, client_equip_addr);
                    return &tcp_console[i];
                }
                else
                {
                    if(tcp_console[i].client[2]==NULL)
                    {
                        tcp_console[i].client[2] = p_client;       // 此时认为是三网
                        printf("IEC103 TIP: client[%d] add to console[%d] as net C connection, src_addr=%u\n", p_client->client_idx, i, client_equip_addr);
                        return &tcp_console[i];
                    }
                    else
                    {
                        if(tcp_console[i].client[3]==NULL)
                        {
                            tcp_console[i].client[3] = p_client;       // 此时认为是四网
                            printf("IEC103 TIP: client[%d] add to console[%d] as net D connection, src_addr=%u\n", p_client->client_idx, i, client_equip_addr);
                            return &tcp_console[i];
                        }
                        else
                        {
                            printf("IEC103 ERR: client[%d] will be rejected because console[%d] has enough connections, src_addr=%u\n", p_client->client_idx, i, client_equip_addr);
//                            closeTcpClient(client);
                            return NULL;
                        }
                    }
                }
            }
        }
    }
    
    for(i=0;i<MAXCONSOLE;i++)
    {
        if(tcp_console[i].used==0)
        {
            if( (buf[26]==0x90) && (buf[27]==0xEB) )
                tcp_console[i].app103->is_uapc_debug = 1;
            else
                tcp_console[i].app103->is_uapc_debug = 0;
            if( (buf[26]==0x16) && (buf[27]==0x68) )
                tcp_console[i].app103->is_intime_pmu_console = 1;
            else
                tcp_console[i].app103->is_intime_pmu_console = 0;
            if( (buf[26]==0x17) && (buf[27]==0x69) )
                tcp_console[i].app103->is_pmu_console = 1;
            else
                tcp_console[i].app103->is_pmu_console = 0;
            if( (buf[26]==0xAA) && (buf[27]==0x55) )
                tcp_console[i].app103->is_recorder_console = 1;
            else
                tcp_console[i].app103->is_recorder_console = 0;

            // 非主PPC且非PMU连接，则不接受该节点连接
            if( (my_address != mcpu_address) && (tcp_console[i].app103->is_pmu_console == 0) )
            {
                printf("IEC103 ERR: client[%d] will be rejected because slave cpu_board only allow PMU-996G connection\n", p_client->client_idx);

                tcp_console[i].app103->is_uapc_debug = 0;
                tcp_console[i].app103->is_intime_pmu_console = 0;
                tcp_console[i].app103->is_recorder_console = 0;
                
                return NULL;
            }

            tcp_console[i].used       = 1;
            tcp_console[i].client[0]  = p_client;          // 此时是单网
            if ((server_equip_addr != 0xffff) && (server_equip_addr != 0))
            {
                tcp_console[i].server_addr = server_equip_addr;
            }
            else
            {
                tcp_console[i].server_addr = eth_comm_addr;
            }
            tcp_console[i].client_addr = client_equip_addr;
            tcp_console[i].factory_id = client_factory_id;
            tcp_console[i].tcp_send_msg_num = 0;
            tcp_console[i].tcp_timeout = 0;
            tcp_console[i].tcp_msg_num = 0xffff;         // TCP接收数据编号初始值为-1
            tcp_console[i].app103->active = 1;
            tcp_console[i].app103->wave_send_way = wave_send_way;
            tcp_console[i].is_104_link = 0;
            tcp_console[i].app103->edit_set_section_modified = 0;
            tcp_console[i].app103->edit_set_section = pIec103->sys_to_app.p_settinggrps->current_section; // 编辑定值区号等于当前运行定值区号
            tcp_console[i].app103->special_103_type = 0;
            
            if(tcp_console[i].app103->is_intime_pmu_console)
            {
                strcpy(tcp_console[i].type_str, "PMU-996 intime");
            }
            else if(tcp_console[i].app103->is_pmu_console)
            {
                strcpy(tcp_console[i].type_str, "PMU-996G device");
            }
            else if(tcp_console[i].app103->is_recorder_console)
            {
                strcpy(tcp_console[i].type_str, "DFR-996R device");
            }
            else if(tcp_console[i].app103->is_uapc_debug)
            {
                strcpy(tcp_console[i].type_str, "UAPC_DBG");
            }                
            else
            {
                strcpy(tcp_console[i].type_str, "RCS-9700");
            } 

            printf("IEC103 TIP: %s nodeRegister, client[%d] add to console[%d] as net A connection, src_addr=%d,dst_addr=%d\n"
                    ,tcp_console[i].type_str
                    ,p_client->client_idx
                    ,i
                    ,client_equip_addr
                    ,server_equip_addr);

            return &tcp_console[i];
        }
    }
    
    // 达到节点连接上限
    printf("IEC103 ERR: client[%d] will be rejected because all consoles already in use, src_addr=%u\n", p_client->client_idx, client_equip_addr);

    return NULL;
}

static void delClientFromConsole(struct CLIENT *p_client)
{
    int i,j;

    for(i=0; i<MAXCONSOLE; i++)
    {   
        for(j=0; j<4; j++)
        {
            if(tcp_console[i].client[j] == p_client)
            {
                printf("IEC103 TIP: client[%d] deleted from console[%d] and net %c disconnected\n", p_client->client_idx, tcp_console[i].console_idx, j+'A');
//                printf("console[%d] net A connected, src_addr=%u, ip=%s\n", i, client_equip_addr, inet_ntoa(p_client->client_addr));
                tcp_console[i].client[j] = NULL;

                if( (tcp_console[i].client[0] == NULL) && (tcp_console[i].client[1] == NULL) && (tcp_console[i].client[2] == NULL) && (tcp_console[i].client[3] == NULL) )
                {
                    tcp_console[i].used = 0;
                    tcp_console[i].app103->active = 0;
                    tcp_console[i].app103->is_uapc_debug = 0;
					tcp_console[i].server_addr = 0;                 // 服务器节点地址
                    tcp_console[i].client_addr = 0;                 // 节点地址
                    tcp_console[i].factory_id = 0;                  // 厂站地址
        
                    // 清空一二级数据缓存
                    pthread_mutex_lock(&(tcp_console[i].app103->l1_mutex));
                    delListBuflAll(tcp_console[i].app103,tcp_console[i].app103->l1_list_buf);
                    pthread_mutex_unlock(&(tcp_console[i].app103->l1_mutex));
            
                    pthread_mutex_lock(&(tcp_console[i].app103->l2_mutex));
                    delListBuflAll(tcp_console[i].app103,tcp_console[i].app103->l2_list_buf);
                    pthread_mutex_unlock(&(tcp_console[i].app103->l2_mutex));
                }

                return;
            }
        }
    }

    return;
}

static int redundancyCheck(struct CLIENT *client,char *buf)
{
    int ret = 0;
    Uint16 msg_num;

    if (client == NULL)
    {
        PRINT_ERR_IEC103("client == NULL");
        return -1;
    }

    msg_num = (buf[17]<<8)|buf[16];
    if(client->console == NULL)
    {
        client->console = addClientToConsole(client,buf);
        if(client->console == NULL) return -1;         //add to console failed
        if(client->console->tcp_msg_num == 0)
        {
            ret = 1;
            client->console->tcp_msg_num  = msg_num;
        }
    }

// 数据编号从0—65535循环计数，其接收报文数据编号的合法性判别是：
// X为新收到报文的数据编号；Y为原来保留的数据编号：
// 1.   X > Y 若 (X – Y) > 10000则X编号无效该报文不处理；若（X – Y）<= 10000则X编号有效该报文处理，同时刷新Y编号。
// 2.   X < = Y若 （Y – X）< 45535则X编号无效该报文不处理；若（Y – X）>= 45535则X编号有效该报文处理，同时刷新Y编号。

    if(msg_num > client->console->tcp_msg_num)
    {
        if( (msg_num-client->console->tcp_msg_num)<=10000 ) ret = 1;
    }
    else
    {
        if( (client->console->tcp_msg_num-msg_num)>=45535 ) ret = 1;
    }
    if(ret==1)
    {
        client->console->tcp_msg_num  = msg_num;
        client->console->tcp_timeout = 0;
    }

    return ret;
}

//--------------------------------------------------------------------------------
//   Function: checkSockActivity
//      Input: void
//     Output: void
//     Return: void
//Description: 检查网卡ip的有效性及ip的变化
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-09 19:00    增加对ip使能及对应ip无效的检测
//--------------------------------------------------------------------------------
static int send_timeout=0;
void  checkSockActivity(void)
{
    char buf[1];
    int i,init_flag=0,connect_node_num=0;
    Uint32 new_ip[MAX_IP_NUM];
    APP103 *dp;
    char **lv_ifr_name;
       
    checkMsgToSend();

    // 判断TCP超时断开连接
    for(i=0;i<MAXCONSOLE;i++)               //timeout check
    {
        if( (tcp_console[i].is_104_link==0) &&  tcp_console[i].used)
        {
            if(pIec103->disable_timeout==1) tcp_console[i].tcp_timeout = 0;

            connect_node_num++;
            tcp_console[i].tcp_timeout++;
            if(tcp_console[i].tcp_timeout>TIMER_SOCK_BREAK_NUM)
            {
                PRINT_ERR_IEC103("Tcp timeout, console[%d] will be disconnected! src_addr=%u", tcp_console[i].console_idx, tcp_console[i].client_addr);
                closeTcpClient(tcp_console[i].client[0]);
                closeTcpClient(tcp_console[i].client[1]);
                closeTcpClient(tcp_console[i].client[2]);
                closeTcpClient(tcp_console[i].client[3]);
                // 防止comsole没有清除掉
                if (tcp_console[i].used)
                {
                    tcp_console[i].used = 0;
                    tcp_console[i].app103->active = 0;
                    tcp_console[i].app103->is_uapc_debug = 0;
                    tcp_console[i].server_addr = 0;                 // 服务器节点地址
                    tcp_console[i].client_addr = 0;                 // 客户端节点地址
                    tcp_console[i].factory_id = 0;                  // 厂站地址

                    // 清空一二级数据缓存
                    pthread_mutex_lock(&(tcp_console[i].app103->l1_mutex));
                    delListBuflAll(tcp_console[i].app103,tcp_console[i].app103->l1_list_buf);
                    pthread_mutex_unlock(&(tcp_console[i].app103->l1_mutex));

                    pthread_mutex_lock(&(tcp_console[i].app103->l2_mutex));
                    delListBuflAll(tcp_console[i].app103,tcp_console[i].app103->l2_list_buf);
                    pthread_mutex_unlock(&(tcp_console[i].app103->l2_mutex));
                }
            }
        }
        writeOutVarVal(&(tcp_console[i].client_addr));
        
        //增加UDP超时判断
        if(udp_console[i].used)
        {
        	udp_console[i].udp_timeout++;
            if(udp_console[i].udp_timeout>TIMER_UDP_SOCK_BREAK_NUM)
            {
                //PRINT_ERR_IEC103("Udp timeout, udp_console addr=%d will be disconnected!",udp_console[i].addr);
                udp_console[i].used = 0;
                udp_console[i].udp_timeout = 0;
            }
        }
    }
    tcp_connected_node_num = connect_node_num;
    writeOutVarVal(&tcp_connected_node_num);

    // 发送TCP/UDP心跳报文
    send_timeout++;
    if(send_timeout>TIMER_SOCK_HEADBEAT_NUM)
    {
        if ( (nc_mode_id == ID_INDEPMAC_MODE) 
          || (nr1107_id == 1) )
        {
            lv_ifr_name = ifr_name_indep;
        }
        else
        {
            lv_ifr_name = ifr_name_share;
        }

        // 检查是否有IP发生变化
        for (i=0; i<MAX_IP_NUM; i++)
        {                    
            if ((nc_mode_id == ID_BOND_MODE)&&(i==bond_back_port)&&(nr1107_id == 1))
            {
                continue;
            }
            
            if ((i==0) || (iec103_ip_use[i] != 0))
            {
                // 若网卡ip无效或ip发生变化则置重新初始化网卡标识
                if (getNetIp(lv_ifr_name[i], &new_ip[i]) < 0)
                {
                    init_flag = 1;
                }
                else if (new_ip[i] != netcard_ip[i])
                {
                    init_flag = 1;
                    netcard_ip[i] = new_ip[i];
                }                
            }    
        }

        // 若有重新初始化网卡标识则重新初始化网卡
        if(init_flag)
        {
            closeAllConn();
            if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)
             || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103)
             || (ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103) )
                zjCloseAllConn();
            clearFd103Node();
            resetNetcardbyTerminal(NULL);
            usleep(300000);                     // 延迟300ms等待网卡设置生效
            initNetIec103();
        }

        send_timeout = 0;
        for(i=0;i<MAXCONSOLE;i++)               //timeout check
        {
            if ( tcp_console[i].used 
             && ((ethernet_protocol==ETHERNET_PROTOCOL_NARI_103)||(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)) )
            {
                dp=tcp_console[i].app103;
                pthread_mutex_lock(&(dp->msg_send_mutex));
                sendTcpFrame(&tcp_console[i],buf,0);
                pthread_mutex_unlock(&(dp->msg_send_mutex));
            }
        }

        // 若为NARI103规约或者广东103规约则判断是否需发送UDP广播报文
        if ( (ETHERNET_PROTOCOL_NARI_103 == ethernet_protocol)
          || (ETHERNET_PROTOCOL_GD_103 == ethernet_protocol) )
        {
            for (i=0; i<MAX_IP_NUM; i++)
            {
			    if((nc_mode_id == ID_BOND_MODE)&&(i==bond_back_port)&&(nr1107_id == 1))
	            {
	                continue;
	            }
                if ((udp_frame_enable[i] != 0) && (iec103_ip_use[i] != 0))
                {
                    sendUdpFrame(buf, 0, multicast_ip[i]);
                }
            }
        }
    }

    return;
}

//--------------------------------------------------------------------------------
//   Function: newEthernet
//      Input: void
//     Output: void
//     Return: void
//Description: 网络相关注册函数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-18 19:00    增加udp_frame_enable_all控制字控制103udp心跳报文是否发送,默认值为1(发送),数字化变电站应置0
//--------------------------------------------------------------------------------
void newEthernet(Component* dp)
{
    int i;
    char local_buf[64];
    unsigned int local_value;
    IEC103 *dp_iec103;

    for(i=0;i<MAXCLIENT;i++)
    {
        tcp_client[i].iscon = 0;
        tcp_client[i].fd = -1;
    }
    for(i=0;i<MAXCONSOLE;i++)
        tcp_console[i].app103 = &app103[i+3];

    dp_iec103 = (IEC103 *)dp;
    // 根据Args参数获得TCP、UDP端口号
    if(getSignalAttribute(dp_iec103->component_args,1,local_buf)<0)
    {
        PRINT_TIP_IEC103("getSignalAttribute component_args,  ethernet sock no is fixed!");
        dp_iec103->tcp_sock_no = TCP_PORT;
        dp_iec103->udp_send_sock_no = UDP_SEND_PORT;
        dp_iec103->udp_recv_sock_no = UDP_RECV_PORT;
    }
    else
    {
        if(getSignalName(dp_iec103->component_args,local_buf)<0)
        {
            PRINT_ERR_IEC103("getSignalName component_args error!");
            return;
        }
        if(sscanf(local_buf,"%u",&local_value)==0) return;
        dp_iec103->tcp_sock_no = local_value;

        if(getSignalAttribute(dp_iec103->component_args,1,local_buf)<0)
        {
            PRINT_ERR_IEC103("getSignalAttribute component_args 1 error!");
            return;
        }
        if(sscanf(local_buf,"%u",&local_value)==0) return ;
        dp_iec103->udp_send_sock_no = local_value;

        if(getSignalAttribute(dp_iec103->component_args,2,local_buf)<0)
        {
            PRINT_ERR_IEC103("getSignalAttribute component_args 2 error!");
            return;
        }
        if(sscanf(local_buf,"%u",&local_value)==0) return;
        dp_iec103->udp_recv_sock_no = local_value;

        PRINT_TIP_IEC103("tcp_sock=%d, udp_send_sock=%d, udp_recv_sock=%d",dp_iec103->tcp_sock_no,dp_iec103->udp_send_sock_no,dp_iec103->udp_recv_sock_no);
    }

    defineSignalOut((Component*)dp,(void*)&(udp_send_heartbeat_num),      "udp_send_heartbeat_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(udp_recv_heartbeat_num),      "udp_recv_heartbeat_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(udp_recv_data_num),           "udp_recv_data_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_send_heartbeat_num),      "tcp_send_heartbeat_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_send_data_broad_num),     "tcp_send_data_broad_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_send_data_unbroad_num),   "tcp_send_data_unbroad_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_recv_heartbeat_num),      "tcp_recv_heartbeat_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_recv_data_num),           "tcp_recv_data_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_connected_node_num),      "tcp_connected_node_num type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[0].client_addr),    "tcp_node1_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[1].client_addr),    "tcp_node2_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[2].client_addr),    "tcp_node3_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[3].client_addr),    "tcp_node4_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[4].client_addr),    "tcp_node5_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[5].client_addr),    "tcp_node6_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[6].client_addr),    "tcp_node7_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[7].client_addr),    "tcp_node8_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[8].client_addr),    "tcp_node9_addr type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(ip[0]),                       "ethernet_ip_addrA type=lu level=3");
    defineSignalOut((Component*)dp,(void*)&(recorder_udp_send_realdata_enable), "recorder_udp_send_realdata_enable type=b level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[0].tcp_timeout),  "tcp_node1_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[1].tcp_timeout),  "tcp_node2_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[2].tcp_timeout),  "tcp_node3_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[3].tcp_timeout),  "tcp_node4_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[4].tcp_timeout),  "tcp_node5_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[5].tcp_timeout),  "tcp_node6_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[6].tcp_timeout),  "tcp_node7_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[7].tcp_timeout),  "tcp_node8_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(tcp_console[8].tcp_timeout),  "tcp_node9_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(send_timeout),  "send_timeout type=iu level=3");
    defineSignalOut((Component*)dp,(void*)&(port_bond_work),  "port_bond_work type=cu level=3");
    defineSignalOut((Component*)dp,(void*)&(port_bond_link),  "port_bond_link type=cu level=3");

    // parameter
    defineParameterWithCallback((Component*)dp,&ip[0],        "ethernet_ip_addrA type=n min=0 max=4294967295",  (void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&ip[1],        "ethernet_ip_addrB type=n min=0 max=4294967295",  (void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&ip[2],        "ethernet_ip_addrC type=n min=0 max=4294967295",  (void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&ip[3],        "ethernet_ip_addrD type=n min=0 max=4294967295",  (void *)resetNetcardbySet,NULL);
    #ifdef P1010_CPU_TYPE
	defineParameterWithCallback((Component*)dp,&ip[4],        "ethernet_ip_addrE type=n min=0 max=4294967295 option=1 default=0",  (void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&ip[5],        "ethernet_ip_addrF type=n min=0 max=4294967295 option=1 default=0",  (void *)resetNetcardbySet,NULL);
    #endif
	
	defineParameterWithCallback((Component*)dp,&net_mask[0],  "ethernet_mask_addrA type=n min=0 max=4294967295",(void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&net_mask[1],  "ethernet_mask_addrB type=n min=0 max=4294967295",(void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&net_mask[2],  "ethernet_mask_addrC type=n min=0 max=4294967295",(void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&net_mask[3],  "ethernet_mask_addrD type=n min=0 max=4294967295",(void *)resetNetcardbySet,NULL);
    #ifdef P1010_CPU_TYPE
	defineParameterWithCallback((Component*)dp,&net_mask[4],  "ethernet_mask_addrE type=n min=0 max=4294967295 option=1 default=4294967040",(void *)resetNetcardbySet,NULL);
    defineParameterWithCallback((Component*)dp,&net_mask[5],  "ethernet_mask_addrF type=n min=0 max=4294967295 option=1 default=4294967040",(void *)resetNetcardbySet,NULL);
	#endif

    defineParameterWithCallback((Component*)dp,&default_gw,  "gateway_addrA type=n min=0 max=4294967295 option=1 default=0", (void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_addr[0],"dst_net_addrA type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_addr[1],"dst_net_addrB type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_addr[2],"dst_net_addrC type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_addr[3],"dst_net_addrD type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    #ifdef P1010_CPU_TYPE
	defineParameterWithCallback((Component*)dp,&dst_net_addr[4],"dst_net_addrE type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_addr[5],"dst_net_addrF type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    #endif
	
	defineParameterWithCallback((Component*)dp,&dst_net_mask[0],"dst_net_maskA type=n min=0 max=4294967295 option=1 default=4294967040",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_mask[1],"dst_net_maskB type=n min=0 max=4294967295 option=1 default=4294967040",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_mask[2],"dst_net_maskC type=n min=0 max=4294967295 option=1 default=4294967040",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_mask[3],"dst_net_maskD type=n min=0 max=4294967295 option=1 default=4294967040",(void *)updateRouterTable,NULL);
    #ifdef P1010_CPU_TYPE
	defineParameterWithCallback((Component*)dp,&dst_net_mask[4],"dst_net_maskE type=n min=0 max=4294967295 option=1 default=4294967040",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&dst_net_mask[5],"dst_net_maskF type=n min=0 max=4294967295 option=1 default=4294967040",(void *)updateRouterTable,NULL);
    #endif
	
	defineParameterWithCallback((Component*)dp,&route_addr[0],"route_addrA type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&route_addr[1],"route_addrB type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&route_addr[2],"route_addrC type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&route_addr[3],"route_addrD type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
	#ifdef P1010_CPU_TYPE
	defineParameterWithCallback((Component*)dp,&route_addr[4],"route_addrE type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
    defineParameterWithCallback((Component*)dp,&route_addr[5],"route_addrF type=n min=0 max=4294967295 option=1 default=0",(void *)updateRouterTable,NULL);
	#endif
	
    defineParameterWithCallback((Component*)dp,&bond_config, "bond_config type=cu min=0 max=255 option=1 default=0",(void *)configBond,NULL);

    defineParameterWithCallback((Component*)dp,&rn_config[0], "rn0_config type=cu min=0 max=255 option=1 default=0",(void *)configRn,NULL);
    defineParameterWithCallback((Component*)dp,&rn_config[1], "rn1_config type=cu min=0 max=255 option=1 default=0",(void *)configRn,NULL);

    defineParameterWithCallback((Component*)dp,&eth_comm_addr_unuse,"ethernet_addr type=iu min=0 max=65535 option=1 default=0", (void *)sockApp103ModeSet,NULL);
    defineParameterWithCallback((Component*)dp,&time_103,     "ethernet_103_form type=b min=0 max=1",      (void *)sockApp103ModeSet,NULL);
    defineParameterWithCallback((Component*)dp,&wave_send_way,"wave_send_way_ethernet type=cu min=0 max=1",(void *)sockApp103ModeSet,NULL);
    defineParameterWithCallback((Component*)dp,&iec103_ip_use[0], "iec103_ip1_use type=cu min=0 max=1 option=1 default=1", NULL, NULL);
    defineParameterWithCallback((Component*)dp,&iec103_ip_use[1], "iec103_ip2_use type=cu min=0 max=1 option=1 default=1", (void *)resetNetcardbySet, NULL);
    defineParameterWithCallback((Component*)dp,&iec103_ip_use[2], "iec103_ip3_use type=cu min=0 max=1 option=1 default=0", (void *)resetNetcardbySet, NULL);
    defineParameterWithCallback((Component*)dp,&iec103_ip_use[3], "iec103_ip4_use type=cu min=0 max=1 option=1 default=0", (void *)resetNetcardbySet, NULL);
    #ifdef P1010_CPU_TYPE
	defineParameterWithCallback((Component*)dp,&iec103_ip_use[4], "iec103_ip5_use type=cu min=0 max=1 option=1 default=0", (void *)resetNetcardbySet, NULL);
    defineParameterWithCallback((Component*)dp,&iec103_ip_use[5], "iec103_ip6_use type=cu min=0 max=1 option=1 default=0", (void *)resetNetcardbySet, NULL);
    #endif
	
	defineParameterWithCallback((Component*)dp,&udp_frame_enable_all, "iec103_udp_enable type=cu min=0 max=1 option=1 default=1", (void *)udpFrameEnalbe, NULL);
    defineParameterWithCallback((Component*)dp,&ethernet_protocol, "ethernet_protocol type=sl option=1 default=0 list=南瑞继保103 浙江103 华东103 广东103 稳控103 备用1 备用2 备用3 备用4 备用5", (void *)iec103TypeSet, NULL);
    defineParameter((Component*)dp,&tcp_port_number,"tcp_port_number type=iu min=0 max=65535 option=1 default=2404");
    defineParameter((Component*)dp,&server_factory_id,"source_factory_id type=iu min=0 max=65535");
    defineParameter((Component*)dp,&client_factory_id,"destination_factory_id type=iu min=0 max=65535");  //not used
    defineParameter((Component*)dp,&comm_device_type,"comm_device_typ type=iu min=0 max=65535 default=41");
    defineParameter((Component*)dp,&en_net_init_script,"en_net_init_script type=b min=0 max=1 option=1 default=0");

    // 老程序eth_use_org_mac为1时表示使用生产的原始MAC（固定加1），为0时使用IP修改MAC地址；现在不再使用该参数，固定使用IP来修改MAC地址
    defineParameter((Component*)dp,&eth_use_org_mac_unuse,"eth_use_org_mac type=cu min=0 max=1 option=1 default=0");

    // 此定值的回调一定要在所有网络相关参数的最后位置，起到最后调用网卡初始化的作用，参数本身无作用;由于GOOSE需要在init阶段前完成网卡模式设置，所以移至init前
    defineParameterWithCallback((Component*)dp,&net_flash, "net_flash type=cu min=0 max=255 option=1 default=0",(void *)initNetcard,NULL);

    return;
}

//--------------------------------------------------------------------------------
//   Function: initNetcard
//      Input: void
//     Output: void
//     Return: void
//Description: 网卡初始化：上电时回调执行一次
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  houxiandong      2013-12-05 19:00    将网卡模式的检测及重启时的网卡初始化放于该处
//                                       并在初始化网卡之前net_card_init_enable置1
//  houxiandong      2013-12-05 19:00    由于GOOSE需要在init阶段前完成网卡模式设置，所以移至init前
//--------------------------------------------------------------------------------
void initNetcard(Component* dp)
{
    
    if(getNetcardMode(&nc_mode_id) == NORMAL_SUCCESS)                   // 新boot+新板卡
    {
        if(nr1107_id==0)
        {// 1102板卡刚上电时即为共享MAC模式
            closeEthernetByMode(ID_SHAREMAC_MODE);
        }
        
        do
        {
            if ( (bond_config != 0)
              && (setNetcardMode(ID_BOND_MODE) == NORMAL_SUCCESS) )
                break;
                
            if ( ((rn_config[0] != 0) || (rn_config[1] != 0))    
              && (setNetcardMode(ID_LOOPNET_MODE) == NORMAL_SUCCESS) )
                break;
                
            if(setNetcardMode(ID_INDEPMAC_MODE) == NORMAL_SUCCESS)
                break;
            
            nc_mode_id = ID_SHAREMAC_MODE;
            
        }while(0);
    }
    else // 注意：有可能是环网模式，由于103程序对环网模式和共享MAC模式设置网络参数一样，此处置共享MAC模式；旧boot,新boot+旧板卡，by houxd 2015-01-28
    {
        do
        {   // 新boot旧板卡，如果配置了bind定值，则尝试设置bind模式
            if ( (bond_config != 0) 
              && (boot_id == 1)
              && (setNetcardMode(ID_BOND_MODE) == NORMAL_SUCCESS) )
                break;
            
            nc_mode_id = ID_SHAREMAC_MODE;
            
        }while(0);
    }
    nc_mode_id_old = nc_mode_id;

    // 初始化网卡
    net_card_init_enable = 1; // 网卡初始化允许
    resetNetcard(2);
    if (net_card_init_enable && en_net_init_script)
    {
        netInitScript();
    }
    
    usleep(100000);           // 延迟100ms等待网卡设置生效
}
//--------------------------------------------------------------------------------
//   Function: initEthernet
//      Input: void
//     Output: void
//     Return: void
//Description: 以太网通讯功能初始化
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  houxiandong     2013-12-05 19:00    网卡设置的初始化提前至最后一个回调函数initNetcard中执行
//--------------------------------------------------------------------------------
void initEthernet(Component* dp)
{
    initNetIec103();    // 初始化网络103使用的socket

    return;
}

//--------------------------------------------------------------------------------
//   Function: configBond
//      Input: void
//     Output: void
//     Return: void
//Description: bond配置回调函数
//--------------------------------------------------------------------------------
void configBond(void)
{
    // 新板卡+新BOOT,支持不重启的情况下设置环网定值。由于应用人员无法确认现场使用板卡的型号，所以此定值要求设置为重启，此处只为未来可能用到准备
    if ((net_card_init_enable != 0) && (boot_id == 1) && (nc_id == 1))
    {
        if(nr1107_id==0)
        {
            closeEthernetByMode(nc_mode_id);
        }
        
        do
        {
            if ( (bond_config != 0)
              && (setNetcardMode(ID_BOND_MODE) == NORMAL_SUCCESS) )
                break;
                
            if ( ((rn_config[0] != 0) || (rn_config[1] != 0))    
              && (setNetcardMode(ID_LOOPNET_MODE) == NORMAL_SUCCESS) )
                break;
                
            if (setNetcardMode(ID_INDEPMAC_MODE) == NORMAL_SUCCESS)
                break;
            
            nc_mode_id_old = nc_mode_id;
            nc_mode_id = ID_SHAREMAC_MODE;
            
        }while(0);

        if (nc_mode_id_old != nc_mode_id)
        {
            resetNetcard(2);
        }
    }
    // 旧板卡+新BOOT
    else if ((net_card_init_enable != 0) && (boot_id == 1) && (nc_id == 0))
    {
        ;// 旧板卡情况下，定值应设置为重启
    }
    // 旧板卡+旧BOOT，实际情况是出现该情况不能确定就是旧板卡+旧boot，因为旧boot的情况下，无法获取新旧板卡信息
    else if ((net_card_init_enable != 0) && (boot_id == 0) && (nc_id == 0))
    {
        ;// 旧boot情况下，不支持设置bond
    }
    // 新板卡+旧BOOT，实际无法出现该情况，因为旧boot的情况下，无法获取新旧板卡信息
    else if ((net_card_init_enable != 0) && (boot_id == 0) && (nc_id == 1))
    {
        ;// 不支持该情况
    }
    // 未初始化
    else
    {
        ;
    }
}
//--------------------------------------------------------------------------------
//   Function: configRn
//      Input: void
//     Output: void
//     Return: void
//Description: 环网配置回调函数
//--------------------------------------------------------------------------------
void configRn(void)
{
    int i;
    unsigned char lrc_code;
    
    sram_ctrl->uboot[28] = rn_config[0];
    sram_ctrl->uboot[29] = rn_config[1];
    lrc_code = 0;
    for(i=0; i<63; i++)
    {
        lrc_code += sram_ctrl->uboot[i];
    }
    sram_ctrl->uboot[63] = lrc_code;

    // 新板卡+新BOOT,支持不重启的情况下设置环网定值。由于应用人员无法确认现场使用板卡的型号，所以此定值要求设置为重启，此处只为未来可能用到准备
    if ((net_card_init_enable != 0) && (boot_id == 1) && (nc_id == 1))
    {
        if(nr1107_id==0)
        {
            closeEthernetByMode(nc_mode_id);
        }
        
        do
        {                
            if ( ((rn_config[0] != 0) || (rn_config[1] != 0))    
              && (setNetcardMode(ID_LOOPNET_MODE) == NORMAL_SUCCESS) )
                break;
                
            if ( (bond_config != 0)
              && (setNetcardMode(ID_BOND_MODE) == NORMAL_SUCCESS) )
                break;
                
            if(setNetcardMode(ID_INDEPMAC_MODE) == NORMAL_SUCCESS)
                break;
            
            nc_mode_id_old = nc_mode_id;
            nc_mode_id = ID_SHAREMAC_MODE;
            
        }while(0);
        
        if (nc_mode_id_old != nc_mode_id)
        {
            resetNetcard(2);
        }
    }
    // 旧板卡+新BOOT
    else if ((net_card_init_enable != 0) && (boot_id == 1) && (nc_id == 0))
    {
        ;// 旧板卡情况下，定值应设置为重启
    }
    // 旧板卡+旧BOOT，实际情况是出现该情况不能确定就是旧板卡+旧boot，因为旧boot的情况下，无法获取新旧板卡信息
    else if ((net_card_init_enable != 0) && (boot_id == 0) && (nc_id == 0))
    {
        ;// 旧boot情况下，定值应设置为重启
    }
    // 新板卡+旧BOOT，实际无法出现该情况，因为旧boot的情况下，无法获取新旧板卡信息
    else if ((net_card_init_enable != 0) && (boot_id == 0) && (nc_id == 1))
    {
        ;// 不支持该情况
    }
    // 未初始化
    else
    {
        ;
    }
}

//--------------------------------------------------------------------------------
//   Function: getNetcardMode
//      Input: void
//     Output: void
//     Return: NORMAL_ERROR:异常或者旧板卡，后续置共享MAC模式，NORMAL_SUCCESS：新板卡+新BOOT三种正常模式
//Description: 网卡工作模式识别函数
//--------------------------------------------------------------------------------
int getNetcardMode(char* p_mode_id)
{
    unsigned char tmp8,mode_val;
    int ret,fd;
    
    fd = open("/dev/vm", O_RDWR);
    if(fd < 0) // 一定是旧BOOT（旧板卡，新板卡上无法运行旧BOOT）或者新BOOT异常：非独立MAC模式
    {
        printf("IEC103 TIP: /dev/vm not exist, share mac or looped mode!\n");
        return NORMAL_ERROR;
    }

    boot_id = 1;// 有/dev/vm设备即是新boot
    
    ret = ioctl(fd, GET_TYPE, &tmp8);
    if (ret < 0) // 新BOOT异常：非独立MAC模式
    {
        PRINT_ERR_IEC103("getNetcardMode ioctl failed, ret=%d", ret);
        close(fd);
        return NORMAL_ERROR;
    }
    else if ((tmp8&NETCARD_TYPE_MASK) == NETCARD_TYPE_BCM5325) // 新BOOT+旧板卡：非独立MAC模式
    {
        close(fd);
        return NORMAL_ERROR;
    }
    else // 新BOOT+新板卡：如果非环网则后续默认使能独立MAC模式
    {
        nc_id = 1;

        if ((tmp8&NETCARD_TYPE_MASK) == NETCARD_TYPE_NR1107) // NR1107：完整的独立MAC模式
        {
            nr1107_id = 1;
        }
        
        mode_val = tmp8 & NETCARD_MODE_MASK;
        if (mode_val == NETCARD_MODE_SHAREMAC)
        {
            *p_mode_id = ID_SHAREMAC_MODE;
        }
        else if (mode_val == NETCARD_MODE_LOOPNET)
        {
            *p_mode_id = ID_LOOPNET_MODE;
        }
        else if (mode_val == NETCARD_MODE_INDEPMAC)
        {
            *p_mode_id = ID_INDEPMAC_MODE;
        }
        else if (mode_val == NETCARD_MODE_BOND)
        {
            *p_mode_id = ID_BOND_MODE;
        }
        else
        {
            close(fd);
            return NORMAL_ERROR;
        }
    }
    
    close(fd);
    return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: setNetcardMode
//      Input: void
//     Output: void
//     Return: void
//Description: 网卡工作模式设置函数
//--------------------------------------------------------------------------------
int setNetcardMode(char mode_id)
{
    unsigned short tmp16;
    int ret,fd;
    
    if(mode_id == nc_mode_id) // 如果和当前模式一样，则不再设置模式
    {
        nc_mode_id_old = nc_mode_id;
        return NORMAL_SUCCESS;
    }
    
    fd = open("/dev/vm", O_RDWR);
    if(fd < 0)
    {
        printf("IEC103 TIP: /dev/vm not exist, share mac or looped mode!\n");
        return NORMAL_ERROR;
    }

    if (mode_id == ID_LOOPNET_MODE)      // 设置环网模式
    {
//        // 关闭独立MAC模式
//        ret = ioctl(fd, VM_DISABLE, NULL);
//        if (ret < 0)
//        {
//            printf("setNetcardMode ioctl(VM_DISABLE) failed, ret=%d\n", ret);
//            close(fd);
//            return NORMAL_ERROR;
//        }
        
        // 使能环网模式
        tmp16 = (rn_config[1] << 8) | rn_config[0];
        ret = ioctl(fd, RN_ENABLE, &tmp16);
        if(ret < 0)
        {
            PRINT_ERR_IEC103("ioctl RN_ENABLE failed, ret=%d", ret);
            close(fd);
            return NORMAL_ERROR;
        }
    }
    else if (mode_id == ID_INDEPMAC_MODE)      // 设置独立MAC模式
    {
//        // 关闭环网模式
//        ret = ioctl(fd, RN_DISABLE, NULL);
//        if (ret < 0)
//        {
//            printf("setNetcardMode ioctl(RN_DISABLE) failed, ret=%d\n", ret);
//            close(fd);
//            return NORMAL_ERROR;
//        }
        
        // 使能独立MAC模式
        ret = ioctl(fd, VM_ENABLE, NULL);
        if(ret < 0)
        {
            PRINT_ERR_IEC103("ioctl VM_ENABLE failed, ret=%d", ret);
            close(fd);
            return NORMAL_ERROR;
        }
    }
    else if (mode_id == ID_BOND_MODE)      // 设置bond模式
    {
        // 使能特殊双网模式
        ret = ioctl(fd, SET_ETHER_BOND_PORT, (unsigned long)&bond_config);
        if(ret < 0)
        {
            PRINT_ERR_IEC103("ioctl SET_ETHER_BOND_PORT %d failed, ret=%d", bond_config, ret);
            close(fd);
            return NORMAL_ERROR;
        }
    }
//    else if (mode_id == NETCARD_MODE_SHAREMAC)      // 设置共享MAC模式
//    {
//        // 关闭独立MAC模式
//        ret = ioctl(fd, VM_DISABLE, NULL);
//        if (ret < 0)
//        {
//            printf("setNetcardMode ioctl(VM_DISABLE) failed, ret=%d\n", ret);
//            close(fd);
//            return NORMAL_ERROR;    
//        }
//        
//        // 关闭环网模式
//        ret = ioctl(fd, RN_DISABLE, NULL);
//        if (ret < 0)
//        {
//            printf("setNetcardMode ioctl(RN_DISABLE) failed, ret=%d\n", ret);
//            close(fd);
//            return NORMAL_ERROR;
//        }
//    }
    else        // 其它模式不支持
    {
        close(fd);
        return NORMAL_ERROR;
    }

    nc_mode_id_old = nc_mode_id;
    nc_mode_id = mode_id;
    
    close(fd);
    return NORMAL_SUCCESS;
}

//************************************
// Method:    getNetBondMode
// FullName:  getNetBondMode
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: void
//************************************
int getNetBondMode(void)
{
    int ret,fd;

    fd = open("/dev/vm", O_RDWR);
    if(fd < 0)
    {
        //printf("IEC103 TIP: /dev/vm not exist, share mac or looped mode!\n");
        return NORMAL_ERROR;
    }

    if (nc_mode_id == ID_BOND_MODE)      // 获取bond模式相关信息
    {
        // 获取工作端口
        ret = ioctl(fd, GET_ETHER_WORK_PORT, &port_bond_work);
        if(ret < 0)
        {
            //PRINT_ERR_IEC103("ioctl GET_ETHER_WORK_PORT %ld failed, ret=%d", port_bond_work, ret);
            close(fd);
            return NORMAL_ERROR;
        }
        writeOutVarVal(&port_bond_work);

        // 获取link端口
        ret = ioctl(fd, GET_ETHER_LINK_PORT, &port_bond_link);
        if(ret < 0)
        {
            //PRINT_ERR_IEC103("ioctl GET_ETHER_LINK_PORT %ld failed, ret=%d", port_bond_link, ret);
            close(fd);
            return NORMAL_ERROR;
        }
        writeOutVarVal(&port_bond_link);
    }

    close(fd);
    return NORMAL_SUCCESS;
}

void printConsoleCommInfo(void)
{
    int i,j;
    struct CLIENT *p_client;
    const char *headline = "*------------------------------------------------------------------------------*\n";
    const char *headinfo = "|                             IEC103 TCP LINK INFO                             |\n";
        
    printf("\n");
    printf(headline);
    printf(headinfo);
    printf(headline);

    printf("tcplistensock=%d\n", tcplistensock);
    printf("udprecvsock=%d\n", udprecvsock);
    printf("udpsendsock=%d\n", udpsendsock);

    for(i=0;i<MAXCLIENT;i++)
    {
        printf("Tcp_client[%d], iscon=%d, fd=%d, src=\"%s:%u\", ", i, tcp_client[i].iscon, tcp_client[i].fd, inet_ntoa(tcp_client[i].client_addr), tcp_client[i].client_port);
        printf("dst=\"%s:%u\"\n", inet_ntoa(tcp_client[i].local_addr), tcp_client[i].local_port);
    }

    for(i=0;i<MAX_FD103;i++)
    {
        // ACTIVE_NOW=1, ACTIVE_LATER=0
        printf("fdt_103[%d], active=%d, fd=%d, rd_cursor=%d\n",i,fdt_103[i].active,fdt_103[i].fd,fdt_103[i].rd_cursor);
    }
    
    for(i=0;i<MAXCONSOLE;i++)
    {        
        if(tcp_console[i].used == 1)
        {
            printf("console[%d]: used, ", i);
            printf("src_addr=%d, ",tcp_console[i].client_addr);
            printf("node_type=\"%s\", ",tcp_console[i].type_str);
            if(tcp_console[i].is_104_link == 0)
            {
                printf("link_layer=103 ");
            }
            else
            {
                printf("link_layer=104 ");
            }
            printf("\n");
            
            for(j=0;j<4;j++)
            {
                p_client = tcp_console[i].client[j];
                if(p_client != NULL)
                {
                    printf("    %c network: src=\"%s:%u\", ", j+'A', inet_ntoa(p_client->client_addr), p_client->client_port);
                    printf("dst=\"%s:%u\", loc=client[%d]\n", inet_ntoa(p_client->local_addr), p_client->local_port, p_client->client_idx);
                }                          
            }
            printf("\n");
        }
        else
        {
            printf("console[%d]: unused\n", i);
        }        
    }
       
    printf(headline);
    printf("\n");
}

static int closeEthernetByMode(char mode_id)
{
    int i = 0;
    char **lv_ifr_name;
    
    if (mode_id == ID_INDEPMAC_MODE) 
    {
        lv_ifr_name = ifr_name_indep;
    }
    else
    {
        lv_ifr_name = ifr_name_share;
    }

    for (i=1; i<MAX_IP_NUM; i++)
    {
        closeEthernet(lv_ifr_name[i]);
        ifr_status[i] = 0;
    }  
    return 0;
}

//************************************
// Method:    netInitScript
// FullName:  netInitScript
// Access:    public 
// Returns:   int
// Parameter: void
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  HOUxiandong      2014-09-13 14:00    当进行了网卡设置后，IEC103负责形成对应的脚本信息放置在/etc/uapc目录下，当master无法正常启动时，采用该脚本进行相关网卡设置
//************************************
int netInitScript(void)
{
    FILE *fp;
    int i;
    unsigned long lv_para;
    char lv_ip[20],lv_netseg_str[20],lv_netmask_str[20],lv_gateway_str[20],lv_mac_str[26],lv_shell_str[128];
    char **lv_ifr_name;
    unsigned long lv_mac_set;

    if(mkdir("/etc/uapc/",S_IREAD|S_IWRITE|S_IRGRP|S_IROTH)<0)
    {
        if(errno!=EEXIST)
        {
            perror("mkdir /etc/uapc/ failed\n");
            return -1;
        }
    }

    fp = fopen("/etc/uapc/network","w+");
    if(fp==NULL)
    {
        PRINT_ERR_IEC103("/etc/uapc/network failed");
        return 0;
    }

    fprintf(fp,"#!/bin/sh\n");

    if ((nc_mode_id == ID_INDEPMAC_MODE) || (nr1107_id == 1))
    {
        lv_ifr_name = ifr_name_indep;
    }
    else
    {
        lv_ifr_name = ifr_name_share;
    }
    // mac设置
    if ((nc_mode_id == ID_INDEPMAC_MODE) || (nr1107_id == 1))
    {
        for (i = 0 ;i < MAX_IP_NUM ;i++)
        {
            if ((i != 0) && (iec103_ip_use[i] == 0))
            {
                continue;
            }
#ifdef P1010_CPU_TYPE
            lv_mac_set = ((ip[i]>>8)&0x00FF0000) | ((((ip[i]>>8)&0x0000FF00) + (ip[i]&0x0000FF00))&0x0000FF00) | (ip[i]&0x000000FF);
#else
            lv_mac_set = ip[i];
#endif
            snprintf(lv_mac_str, sizeof(lv_mac_str), "B4:4C:C2:%lX:%lX:%lX", LNMSB(lv_mac_set),LNLSB(lv_mac_set),LLSB(lv_mac_set));
            snprintf(lv_shell_str, sizeof(lv_shell_str), "ifconfig %s hw ether %s\n", lv_ifr_name[i], lv_mac_str);
            fprintf(fp,lv_shell_str);
        }
    }
    else
    {
#ifdef P1010_CPU_TYPE
        lv_mac_set = ((ip[0]>>8)&0x00FF0000) | ((((ip[0]>>8)&0x0000FF00) + (ip[0]&0x0000FF00))&0x0000FF00) | (ip[0]&0x000000FF);
#else
        lv_mac_set = ip[0];
#endif
        snprintf(lv_mac_str, sizeof(lv_mac_str), "B4:4C:C2:%lX:%lX:%lX", LNMSB(lv_mac_set),LNLSB(lv_mac_set),LLSB(lv_mac_set));
        snprintf(lv_shell_str, sizeof(lv_shell_str), "ifconfig %s hw ether %s\n", lv_ifr_name[0], lv_mac_str);
        fprintf(fp,lv_shell_str);
    }
    // ip,mask设置
    for (i = 0 ;i < MAX_IP_NUM ;i++)
    {
        if ((i != 0) && (iec103_ip_use[i] == 0))
        {
            continue;
        }
        snprintf(lv_ip, sizeof(lv_ip), "%ld.%ld.%ld.%ld", LMSB(ip[i]),LNMSB(ip[i]),LNLSB(ip[i]),LLSB(ip[i]));
        snprintf(lv_shell_str, sizeof(lv_shell_str), "ifconfig %s %s\n", lv_ifr_name[i], lv_ip);
        fprintf(fp,lv_shell_str);

        snprintf(lv_netmask_str, sizeof(lv_netmask_str), "%ld.%ld.%ld.%ld", LMSB(net_mask[i]),LNMSB(net_mask[i]),LNLSB(net_mask[i]),LLSB(net_mask[i]));
        snprintf(lv_shell_str, sizeof(lv_shell_str), "ifconfig %s netmask %s\n", lv_ifr_name[i], lv_netmask_str);
        fprintf(fp,lv_shell_str);
    }
    // 路由表
    for (i = 0 ;i < MAX_IP_NUM ;i++)
    {
        if ((route_addr[i] != 0) && (dst_net_addr[i] != 0) && (dst_net_mask[i] != 0))
        {
            lv_para = dst_net_addr[i] & dst_net_mask[i];   // 目标网段应与子网掩码匹配
            snprintf(lv_netseg_str, sizeof(lv_netseg_str), "%ld.%ld.%ld.%ld", LMSB(lv_para),LNMSB(lv_para),LNLSB(lv_para),LLSB(lv_para));
            snprintf(lv_netmask_str, sizeof(lv_netmask_str), "%ld.%ld.%ld.%ld", LMSB(dst_net_mask[i]),LNMSB(dst_net_mask[i]),LNLSB(dst_net_mask[i]),LLSB(dst_net_mask[i]));
            snprintf(lv_gateway_str, sizeof(lv_gateway_str), "%ld.%ld.%ld.%ld", LMSB(route_addr[i]),LNMSB(route_addr[i]),LNLSB(route_addr[i]),LLSB(route_addr[i]));
            snprintf(lv_shell_str, sizeof(lv_shell_str), "route add -net %s netmask %s gw %s\n", lv_netseg_str, lv_netmask_str, lv_gateway_str);
            fprintf(fp,lv_shell_str);
        }
    }
    // 默认路由
    if (default_gw != 0)
    {
        snprintf(lv_shell_str, sizeof(lv_shell_str), "route add default gw %ld.%ld.%ld.%ld\n", LMSB(default_gw),LNMSB(default_gw),LNLSB(default_gw),LLSB(default_gw));
        fprintf(fp,lv_shell_str);
    }

    fclose(fp);
    system("chmod 755 /etc/uapc/network");

    return 1;
}

