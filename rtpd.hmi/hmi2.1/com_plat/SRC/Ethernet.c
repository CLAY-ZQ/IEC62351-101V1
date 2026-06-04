
/**********************************************************************
* FileName:                    Ethernet.c
*
* Hardware:                    NR1101-3
*                              
* Description:                 以太网接口通用程序
*                              
* Author:                      ZhangHongbo, Nari-Relays
*                              
* History:                     Created at 2008.11.04
*                              
* Version:                     1.0
*
* Rev History:  
*       <Author>        <Data>        <Version>        <Description>
*     ZhangHongbo      2008/11/04       1.00             Created--copy from IEC103.sock.c
**********************************************************************/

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
#include <net/route.h>

#include "Ethernet.h"

int getIfindex(char *net_name,int *p_ifindex)
{
    int local_socket;
    struct ifreq ifstruct;
    
    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        printf("get mac cannot open socket\n");
        return -1;
    }

    strcpy(ifstruct.ifr_name,net_name);   
    if(ioctl(local_socket, SIOCGIFINDEX,&ifstruct) < 0)
    {
        perror("ioctl SIOCGIFINDEX error\n");
        close(local_socket);
        return -1;
    }
    
    *p_ifindex = ifstruct.ifr_ifindex;
    close(local_socket);
    
    return 0;
}

int getNetMac(char *net_name,struct sockaddr *arp_ha)
{ 
    int local_socket;
    struct ifreq ifr;
  
    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        printf("get mac cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));                            
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);
    
    if(ioctl(local_socket,SIOCGIFHWADDR,&ifr) < 0)
    {
        perror("ioctl SIOCGIFHWADDR error\n");
        close(local_socket);
        return -1;
    }
    memcpy(arp_ha, &ifr.ifr_hwaddr, sizeof(struct sockaddr));
    close(local_socket);

    return 1;
}

int setNetMac(char *net_name,struct sockaddr *arp_ha)
{
    //zynq
    printf("No Modification of Network Hwaddr:%s\n",net_name);
    
    return 1;
#if 0
    int local_socket;
    struct ifreq ifr;
    
    #if defined(P1010_CPU_TYPE) || defined(DRA62X_CPU_TYPE)
    char eth_up_str[64],eth_down_str[64];    
    snprintf(eth_up_str, 64, "ifconfig %s up", net_name);
    snprintf(eth_down_str, 64, "ifconfig %s down", net_name);
    #endif 
    
    local_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if(local_socket < 0)
    {
    	perror("setNetMac socket");
    	return -1;
    }
    
    bzero(&ifr,sizeof(ifr));
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);
    memcpy(&ifr.ifr_hwaddr,arp_ha,sizeof(struct sockaddr));

    #if defined(P1010_CPU_TYPE) || defined(DRA62X_CPU_TYPE)
    system(eth_down_str);
    #endif
    if(ioctl(local_socket,SIOCSIFHWADDR,&ifr) < 0)
    {
        perror("ioctl SIOCSIFHWADDR\n");
        close(local_socket);
        #if defined(P1010_CPU_TYPE) || defined(DRA62X_CPU_TYPE)
        system(eth_up_str);
        #endif
        return -1;
    }
    close(local_socket);
    
    #if defined(P1010_CPU_TYPE) || defined(DRA62X_CPU_TYPE)
    system(eth_up_str);
    #endif
    return 1;
#endif 
}



int getNetIp(char *net_name,unsigned long *p_net_ip)
{   
    struct ifreq ifr;
    struct sockaddr_in *addr;
    int local_socket;

    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: get ip cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));                            
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);

    if (ioctl(local_socket,SIOCGIFADDR,&ifr) < 0)
    {
        perror("ERROR: ioctl SIOCGIFADDR error\n");
        close(local_socket);
        return -1;
    }
    
    addr = (struct sockaddr_in *)&ifr.ifr_addr;
    *p_net_ip = ntohl(addr->sin_addr.s_addr);
    
    close(local_socket);
    
    return 1;
}

//--------------------------------------------------------------------------------
//   Function: setNetIp
//      Input: char *net_name : 待修改ip的网卡名称
//             unsigned long net_ip :待修改的ip
//     Output: void
//     Return: int : 函数执行情况
//Description: 修改或设置ip，使网卡有效
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-09 19:00     在原来只修改ip的基础上增加设置ip后使该ip有效的功能
//--------------------------------------------------------------------------------
int setNetIp(char *net_name,unsigned long net_ip)
{
    struct ifreq ifr;
    struct sockaddr_in *addr;
    int local_socket;

    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: set ip cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));
    strncpy(ifr.ifr_name, net_name, sizeof(ifr.ifr_name) - 1);
    addr = (struct sockaddr_in *)&ifr.ifr_addr;
    addr->sin_family = AF_INET;
    addr->sin_addr.s_addr = htonl(net_ip);

    if (ioctl(local_socket,SIOCSIFADDR,&ifr) < 0)
    {
        perror("ERROR: ioctl SIOCSIFADDR error\n");
        close(local_socket);
        return -1;
    }

    // 设置ip后置ip有效
    strncpy(ifr.ifr_name, net_name, sizeof(ifr.ifr_name) - 1);
    ioctl(local_socket, SIOCGIFFLAGS, &ifr);
    strncpy(ifr.ifr_name, net_name, sizeof(ifr.ifr_name) - 1);
    ifr.ifr_flags |= (IFF_UP | IFF_RUNNING);
    ioctl(local_socket, SIOCSIFFLAGS, &ifr);

    close(local_socket);

    return 1;
}

//--------------------------------------------------------------------------------
//   Function: closeEthernet
//      Input: char *net_name : 待关闭的网卡名称
//     Output: void
//     Return: int : 函数执行情况
//Description: 关闭ip，使其无效，关闭过程不检测错误
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-09 19:00           create
//--------------------------------------------------------------------------------
int closeEthernet(char *net_name)
{   
    struct ifreq ifr;
    int local_socket;

    if ((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: set ip cannot open socket\n");
        return -1;
    }

    bzero(&ifr, sizeof(ifr));
    strncpy(ifr.ifr_name, net_name, sizeof(ifr.ifr_name) - 1);
    if (ioctl(local_socket, SIOCGIFFLAGS, &ifr) < 0)
    {
        perror("ioctl SIOCGIFFLAGS error\n");
        close(local_socket);
        return -1;
    }
    strncpy(ifr.ifr_name, net_name, sizeof(ifr.ifr_name) - 1);
    ifr.ifr_flags &= ~IFF_UP;
    if (ioctl(local_socket, SIOCSIFFLAGS, &ifr) < 0)
    {
        perror("ioctl SIOCSIFFLAGS error\n");
        close(local_socket);
        return -1;
    }

    close(local_socket);

    return 1;
}

int setNetMask(char *net_name,unsigned long mask)
{ 
    struct ifreq ifr;
    struct sockaddr_in *addr;
    int local_socket;
    
    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: set mask cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));                            
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);
    addr = (struct sockaddr_in *)&ifr.ifr_addr;
    addr->sin_family = AF_INET;
    addr->sin_addr.s_addr = htonl(mask);
    
    if(ioctl(local_socket,SIOCSIFNETMASK,&ifr) < 0)
    {
        perror("ERROR: ioctl SIOCSIFNETMASK error\n");
        close(local_socket);
        return -1;
    }
    close(local_socket);
    
    return 1;
}

int getNetBroadcastIp(char *net_name,unsigned long *p_net_broadcast_ip)
{   
    struct ifreq ifr;
    struct sockaddr_in *addr;
    int local_socket;

    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: get broadcast ip cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));                            
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);

    if (ioctl(local_socket,SIOCGIFBRDADDR,&ifr) < 0)
    {
        perror("ERROR: ioctl SIOCGIFBRDADDR error\n");
        close(local_socket);
        return -1;
    }
    
    addr = (struct sockaddr_in *)&ifr.ifr_addr;
    *p_net_broadcast_ip = ntohl(addr->sin_addr.s_addr);
    
    close(local_socket);
    
    return 1;
}

int setNetBroadcastIp(char *net_name,unsigned long net_broadcast_ip)
{   
    struct ifreq ifr;
    struct sockaddr_in *addr;
    int local_socket;

    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: set broadcast ip cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));                            
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);
    addr = (struct sockaddr_in *)&ifr.ifr_addr;
    addr->sin_family = AF_INET;
    addr->sin_addr.s_addr = htonl(net_broadcast_ip);

    if (ioctl(local_socket,SIOCSIFBRDADDR,&ifr) < 0)
    {
        perror("ERROR: ioctl SIOCSIFBRDADDR error\n");
        close(local_socket);
        return -1;
    }
    close(local_socket);
    
    return 1;
}


int setNetGateway(char *net_name,unsigned long gateway) 
{ 
    struct rtentry rt; 
    int local_socket; 

    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) == -1) 
    { 
        perror("ERROR: set gateway cannot open socket" ); 
        return -1; 
    }
    
    bzero(&rt,sizeof(rt)); 
     
    rt.rt_dev = net_name; 
    rt.rt_flags = RTF_UP | RTF_GATEWAY; 

    rt.rt_dst.sa_family = AF_INET; 
    ((struct sockaddr_in *)&rt.rt_dst)->sin_addr.s_addr = 0L; 

    rt.rt_gateway.sa_family = AF_INET; 
    ((struct sockaddr_in *)&rt.rt_gateway)->sin_addr.s_addr = htonl(gateway); 

    rt.rt_genmask.sa_family = AF_INET; 
    ((struct sockaddr_in *)&rt.rt_genmask)->sin_addr.s_addr = 0L; 

    if (ioctl(local_socket, SIOCADDRT, &rt) < 0) //设置网关 
    { 
//        perror("ERROR: set gateway ioctl SIOCADDRT error"); 
        close(local_socket); 
        return -1; 
    } 
    close(local_socket); 
    
    return 0; 
} 


int getEthUpStatus(char *net_name)
{
    struct ifreq ifr;
    int local_socket;

    if((local_socket = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("ERROR: getEthUpStatus cannot open socket\n");
        return -1;
    }
    
    bzero(&ifr,sizeof(ifr));                            
    strncpy(ifr.ifr_name,net_name,sizeof(ifr.ifr_name)-1);
    if(ioctl(local_socket, SIOCGIFFLAGS, &ifr) < 0)
    {
//        perror("ERROR: getEthUpStatus ioctl SIOCGIFFLAGS error\n");
        close(local_socket);
        return -1;
    }
    
    
    if( (ifr.ifr_flags & IFF_UP)==0 )
    {
        ifr.ifr_flags |= IFF_UP;
        if (ioctl(local_socket,SIOCSIFFLAGS,&ifr) < 0)
        {
            perror("ERROR: setEthUseStatus ioctl SIOCSIFFLAGS error\n");
            close(local_socket);
            return -1;
        }
    }
    close(local_socket);
    
    return 1;
}

int sendArpReply(char *p_mac,char *p_ip,int ifindex)
{
    int local_socket;
    struct sockaddr_ll source_hard_addr,dest_hard_addr;
    struct arphdr *arp_header;
	const char dest_mac[6]={0xff,0xff,0xff,0xff,0xff,0xff};
    
    local_socket = socket(AF_PACKET, SOCK_DGRAM, htons(ETH_P_ARP));
    if(local_socket < 0)
    {
        perror("ERROR: sendArpReply cannot open socket\n");
        return -1;
    }

	memset(&source_hard_addr,0,sizeof(struct sockaddr_ll));
	source_hard_addr.sll_family = AF_PACKET;
	source_hard_addr.sll_protocol = htons(ETH_P_ARP);
	source_hard_addr.sll_ifindex = ifindex;
	source_hard_addr.sll_hatype = ARPHRD_ETHER;
	source_hard_addr.sll_halen = 6;
	memcpy(source_hard_addr.sll_addr,p_mac,6);

	if (bind(local_socket,(struct sockaddr *)&source_hard_addr,sizeof(struct sockaddr_ll)) < 0 )
    {
        perror("ERROR: sendArpReply() bind:");
        close(local_socket);
        return -1;
    }

	memset(&dest_hard_addr,0,sizeof(struct sockaddr_ll));
	dest_hard_addr.sll_family = AF_PACKET;
	dest_hard_addr.sll_protocol = htons(ETH_P_ARP);
	dest_hard_addr.sll_ifindex = ifindex;
	dest_hard_addr.sll_hatype = ARPHRD_ETHER;
	dest_hard_addr.sll_halen = 6;
    dest_hard_addr.sll_pkttype = PACKET_BROADCAST;
	memcpy(dest_hard_addr.sll_addr,dest_mac,6);

	arp_header = (struct arphdr *)calloc(1,sizeof(struct arphdr)+2*(6+4)+60);
	arp_header->ar_hrd = htons(ARPHRD_ETHER);  // 0x0001
	arp_header->ar_pro = htons(ETH_P_IP);      // 0x0800
	arp_header->ar_hln = 6;                    // 0x06
	arp_header->ar_pln = 4;                    // 0x04
	arp_header->ar_op = htons(ARPOP_REPLY);    // 0x0002
	
	memcpy((char*)arp_header+sizeof(struct arphdr), p_mac, 6);
	memcpy((char*)arp_header+sizeof(struct arphdr)+6, (char*)p_ip, 4);
	memcpy((char*)arp_header+sizeof(struct arphdr)+6+4, dest_mac, 6);
	memcpy((char*)arp_header+sizeof(struct arphdr)+6+4+6, (char*)p_ip, 4);
	
	memset((char*)arp_header+sizeof(struct arphdr)+6+4+6+4, 0, 60); // 补齐以太网最短64字节帧长

	if (sendto(local_socket, arp_header, sizeof(struct arphdr)+2*(6+4), 0, 
			(struct sockaddr *)&dest_hard_addr, sizeof(struct sockaddr_ll)) < 0)    
    {
        perror("ERROR: sendArpReply(), sendto:");
    }
//	printf("send arp:\n");
//	int i;
//	for(i=0;i<sizeof(struct arphdr)+2*(6+4)+60;i++)
//	{
//	    printf("%02X,",*((char*)arp_header+i));
//	    if((i+1)%16==0) printf("\n");
//	}
//	printf("\nsend arp end,ifindex=%d\n",ifindex);
	free(arp_header);
	arp_header = NULL;

	close(local_socket);
	
    return 0;
}

// 得到描述字符集合中字宽度（用于select函数，不用FD_SETSIZE以减少遍历时间）
int selectMax(int *p_fd,int num)
{
    int i,select_max_num;
    
    select_max_num = *p_fd;
    for(i=1;i<num;i++) 
    {
        if(select_max_num<*(p_fd+i)) 
            select_max_num = *(p_fd+i);
    }
    
    return (select_max_num+1);
}


