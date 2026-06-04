#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include "FuncUdp.h"

void createUdpSocketAddrIn(char *ip,unsigned short port,struct sockaddr_in   *servaddr)
{
    memset(servaddr, 0, sizeof(struct sockaddr_in));
    servaddr->sin_family = AF_INET;
    if(strcmp(ip,"INADDR_ANY") == 0)
    {
        servaddr->sin_addr.s_addr = htonl(INADDR_ANY);//IP地址设置成INADDR_ANY,让系统自动获取本机的IP地址。
    }
    else
    {
        servaddr->sin_addr.s_addr = inet_addr(ip);//
    }
    servaddr->sin_port = htons(port);//设置的端口为DEFAULT_PORT

    return;
}

int createUdpServerSocket(char *ip,unsigned short port)
{
    int    socket_fd;
    struct sockaddr_in     servaddr;
    int    opt = 1;

    //初始化Socket
    if( (socket_fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1 )
    {
        printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }
    //设置IP和Port可重复使用，可在socket被close后立即被重新使用
    if ( setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt) ) == -1 )
    {
        perror("IP and Port reuse err.\n");
        close(socket_fd);
        return -1;
    }
    //初始化
    createUdpSocketAddrIn(ip,port,&servaddr);
    //将本地地址绑定到所创建的套接字上
    if( bind(socket_fd, (struct sockaddr*)&servaddr, sizeof(servaddr)) == -1)
    {
        printf("bind socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }

    //printf("======UDP Server built======\n");
    return socket_fd;
}

int createUdpClientSocket()
{
    int    socket_fd;

    //初始化Socket
    if( (socket_fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1 )
    {
        printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }

    printf("======UDP Client built======\n");
    return socket_fd;
}
