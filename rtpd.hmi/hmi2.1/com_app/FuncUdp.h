#ifndef     _FUNC_UDP_
#define    _FUNC_UDP_

extern void createUdpSocketAddrIn(char *ip,unsigned short port,struct sockaddr_in   *servaddr);
extern int createUdpServerSocket(char *ip,unsigned short port);
extern int createUdpClientSocket();

#endif // _UDP_FUNC_
