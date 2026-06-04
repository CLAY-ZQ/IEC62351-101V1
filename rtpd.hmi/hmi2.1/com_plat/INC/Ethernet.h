

#ifndef _Ethernet_H
#define _Ethernet_H

#ifdef __cplusplus
extern "C" {
#endif

#include "uapcslave.h"

extern int getIfindex(char *net_name,int *p_ifindex);
extern int getNetMac(char *net_name,struct sockaddr *arp_ha);
extern int setNetMac(char *net_name,struct sockaddr *arp_ha);
extern int getNetIp(char *net_name,unsigned long *p_net_ip);
extern int setNetIp(char *net_name,unsigned long net_ip);
extern int closeEthernet(char *net_name);
extern int setNetMask(char *net_name,unsigned long mask);
extern int getNetBroadcastIp(char *net_name,unsigned long *p_net_broadcast_ip);
extern int setNetBroadcastIp(char *net_name,unsigned long net_broadcast_ip);
extern int setNetGateway(char *net_name,unsigned long gateway);
extern int getEthUpStatus(char *net_name);
extern int sendArpReply(char *p_mac,char *p_ip,int ifindex);
extern int selectMax(int *p_fd,int num);

#ifdef __cplusplus
}
#endif

#endif /* _HMISub_H */

