/***************************************************************************
                          rtx.h  -  description
                             -------------------
    begin                : Thu Nov 15 2001
    copyright            : (C) 2001 by liy
    email                : leehappy00@mails.tsinghua.edu.cn
 ***************************************************************************/
#ifndef _sock_h
#define _sock_h

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "fd.h"
#include "enums.h"
#include "app103.h"

#define TCP_PORT                   6000                     // TCP端口
#define UDP_RECV_PORT              6002                     // UDP接收端口（监视方向）
#define UDP_SEND_PORT              6001                     // UDP发送端口（监视方向）

#define RSETHERNET                 3                        // 以太网口

#define PING_TIMES_OF_MAC_CHANGE   "2"// MAC改变时ping的次数
#define PING_BYTES_OF_MAC_CHANGE   "2"// MAC改变时ping包的大小

#define SOCK_HEADBEAT_TIME         10000                    // 10s 心跳报文发送时间间隔
#define SOCK_BREAK_TIME            40000                    // 40s 以太网断开超时时间
#define UDP_SOCK_BREAK_TIME        30000                    // 30s 以太网UDP断开超时时间
#define TIMER_SOCK_HEADBEAT_NUM   (SOCK_HEADBEAT_TIME/TIMER_MS)
#define TIMER_SOCK_BREAK_NUM      (SOCK_BREAK_TIME/TIMER_MS)
#define TIMER_UDP_SOCK_BREAK_NUM  (UDP_SOCK_BREAK_TIME/TIMER_MS)
#define SOCK_BUFFER_MAX_LENGTH     8192

#define MAXCONSOLE                 9
#define MAXCLIENT                  36

#define ETHERNET_PROTOCOL_NARI_103             0     // 南瑞继保网络103
#define ETHERNET_PROTOCOL_ZJ_103               1     // 浙江网络103
#define ETHERNET_PROTOCOL_HD_103               2     // 华东网络103，和浙江103链路层一样（类104链路层），应用层稍有不同
#define ETHERNET_PROTOCOL_GD_103               3     // 广东网络103，和南瑞继保103链路层一样，应用层增加了在线定值区概念
#define ETHERNET_PROTOCOL_GDWK_103             4     // 广东稳控网络103
#define ETHERNET_PROTOCOL_HB_103               5     // 华北网络103，暂时未用
#define ETHERNET_PROTOCOL_GW_103               6     // 国网网络103，暂时未用

#define MAX_TCP_RESEND_TIMES    5               // TCP报文重发次数

#ifdef	P1010_CPU_TYPE
#define MAX_IP_NUM              6               // 最大IP个数，前网口独立
#else
#define MAX_IP_NUM              4               // 最大IP个数，前网口独立
#endif

#define ID_SHAREMAC_MODE        0x00            // 共享MAC模式标识
#define ID_LOOPNET_MODE         0x01            // 环网模式标识
#define ID_INDEPMAC_MODE        0x02            // 独立MAC模式标识
#define ID_BOND_MODE            0x03            // 特殊主备bond模式标识

#define VM_ENABLE 			    0x6001
#define VM_DISABLE			    0x6002
#define RN_ENABLE			    0x6003
#define RN_DISABLE			    0x6004
#define GET_TYPE			    0x6005
#define SET_ETHER_BOND_PORT	    0x600A
#define GET_ETHER_WORK_PORT		0x600B
#define GET_ETHER_LINK_PORT		0x600C

// 通过ioctl向"/dev/vm"发送0x6005命令可以获取网卡的工作模式信息
#define NETCARD_TYPE_MASK       0x03
#define NETCARD_TYPE_BCM5325    0               // 旧板卡使用的switch芯片为BCM5325
#define NETCARD_TYPE_BCM53101   1               // 新板卡使用的switch芯片为BCM53101
#define NETCARD_TYPE_NR1107     2               // NR1107，由FPGA实现完整的独立MAC
#define NETCARD_TYPE_RESERV2    3               // 保留定义

#define NETCARD_MODE_MASK       0x0c
#define NETCARD_MODE_SHAREMAC   (0<<2)          // 共享MAC工作模式状态值
#define NETCARD_MODE_LOOPNET    (1<<2)          // 环网工作模式状态值
#define NETCARD_MODE_INDEPMAC   (2<<2)          // 独立MAC工作模式状态值
#define NETCARD_MODE_BOND       (3<<2)          // 特殊主备bond模式标识

struct TCPMSG                
{
    Uint8 head1[2];                        // 0xEB90H
    Uint8 length[4];                       // 数据长度     
    Uint8 head2[2];                        // 0xEB90H
    Uint8 src_factory_id[2];               // 源厂站地址
    Uint8 src_addr[2];                     // 源设备地址 
    Uint8 dst_factory_id[2];               // 目标厂站地址
    Uint8 dst_addr[2];                     // 目标设备地址
    Uint8 data_num[2];                     // 数据编号
    Uint8 device_type[2];                  // 设备类型
    Uint8 device_state[2];                 // 设备网络状态 
    Uint8 first_router_addr[2];            // 传输路径首级路由装置地址
    Uint8 last_router_addr[2];             // 传输路径末级路由装置地址
    Uint8 reserve1[2];                     // 保留字节0xFFFF   --UPAC DEBUG 为0xEB90H
    unsigned char data[8192];
} __attribute__((packed));

struct CONSOLE
{
    APP103* app103;
    struct  CLIENT * client[4];
    Uint16  server_addr;                  // 该节点的服务器端地址
    Uint16  client_addr;                  // 该节点的客户端地址（未被注册的地址为0xffff，注册过的为接收到TCP报文的源设备地址，即后台地址）
    Uint16  factory_id;                   // 该节点的厂站地址（为接收到TCP报文的源厂站地址）
    Uint16  tcp_send_msg_num;             // 通过该节点发送出去的报文数据编号
    Uint16  tcp_timeout;                  // 该节点tcp端口超时没有接收到数据的时间计数器
//  Uint16  udp_timeout;                  // 该节点udp端口超时没有接收到数据的时间计数器
    Uint16  tcp_msg_num;                  // 该节点收到上次recv_msg_num[0]--TCP，recv_msg_num[1]--UDP报文的数据编号
//  Uint16  udp_msg_num;                  // 该节点收到上次recv_msg_num[0]--TCP，recv_msg_num[1]--UDP报文的数据编号
    Uint8   console_idx;                  // 节点索引，范围0~(MAX_NODE_NUM-1)
    char    used;

    char   type_str[32];                 // 链接类型的标识字符串

    // 104链路规约（包括浙江103和华东103）
    Uint8   is_104_link;                  // 为浙江或者华东后台连接
    Uint8   data_trans_active;            // 数据传输激活

    Uint16  send_msg_no;                  // 发送数据编号
    Uint16  rcv_msg_no;                   // 接收数据编号
    Uint8   k_value_cnt;                  // 连续发送k个I帧都没有收到对侧确认帧，则发送方停止传送。（作用在发送方）
    Uint8   w_value_cnt;                  // 最迟接收到w个I格式的APDU后给出确认。（作用在接收方）

    Uint16  t0_timeout;                   // T0 建立连接的超时 30s
    Uint16  t1_timeout;                   // T1 发送或测试APDU的超时 15s
    Uint16  t2_timeout;                   // T2 无数据报文时确认的超时，T2<T1 10s
    Uint16  t3_timeout;                   // T3 长期空闲状态下发送测试帧的超时 20s
};

struct CLIENT
{
    struct  CONSOLE * console;
    struct  in_addr client_addr;          // TCP链接客户端IP地址(网络字节序)
    struct  in_addr local_addr;           // TCP链接本地IP地址(网络字节序)
    Uint16  client_port;                  // TCP链接客户端端口(主机字节序)
    Uint16  local_port;                   // TCP链接本地端口(主机字节序)
    int     fd;
    Uint8   iscon;
    Uint8   client_idx;                   // 索引信息
};

// 由于9785C对时报文是不建立TCP连接的，为了处理双网情况下对时只接收一个，增加对UDP数据编号的处理
typedef struct 
{
    Uint32  clientip;
    Uint16  addr;
    Uint16  msg_num;                      // 数据编号
    Uint16  udp_timeout;                  // udp端口超时没有接收到数据的时间计数器
    char    used;
} UDP_CONSOLE;

typedef struct 
{
    char    Iface[64];
    Uint32  Destination;
    Uint32  Gateway;
    Uint16  Flags;
    Uint32  Mask;
    Uint16  RefCnt;
    Uint16  Use;
    Uint16  Metric;
    Uint16  MTU;
    Uint16  Window;
    Uint16  IRTT;
    Uint16  Eth;
    Uint16  Processed;
} ROUTE_INFO;

extern Uint32 ethernet_protocol;
extern Uint8  recorder_udp_send_realdata_enable;
extern Uint8  time_103,wave_send_way;
extern char nc_mode_id;

extern int  connectionInit();
extern void newEthernet(Component* dp);
extern void initEthernet(Component* dp);
extern void initNetcard(Component* dp);
extern void initNetIec103(void);

extern void checkMsgToSend(void);
extern void checkSockActivity(void);

extern void sockApp103ModeSet(void);
extern int  getNetBondMode(void);
extern void printConsoleCommInfo(void);
extern int netInitScript(void);

#endif


