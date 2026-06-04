#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <unistd.h>
#include <netinet/tcp.h>
#include "TypeDefine.h"
#include "FuncNorm.h"
#include "FuncTcp.h"

void createTcpSocketAddrIn(char *ip,unsigned short port,struct sockaddr_in   *servaddr)
{
    printf("Tcp Client IP = %s, PORT = %d\n",ip,port);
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

int createTcpServerSocket(char *ip,unsigned short port,int listen_num)
{
    int    socket_fd;
    struct sockaddr_in     servaddr;
    int	Opt = 1;
    //printf("Tcp Server IP = %s, PORT = %d, listen num = %d\n",ip,port,listen_num);
    //初始化Socket
    if( (socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1 )
    {
        printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }
    //设置IP地址和端口可在该socket处于TIME_WAIT时被其他socket重复绑定。close该socket后，无需等待，其他socke即可立即绑定该端口和IP
    if ( setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&Opt, sizeof(Opt) ) == -1 )
    {
        perror("set the socket rebind err.\n");
        close(socket_fd);
        return -1;
    }
    //初始化
    createTcpSocketAddrIn(ip,port,&servaddr);
    //将本地地址绑定到所创建的套接字上
    if( bind(socket_fd, (struct sockaddr*)&servaddr, sizeof(servaddr)) == -1)
    {
        printf("bind socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }
    //开始监听是否有客户端连接
    if( listen(socket_fd, listen_num) == -1)
    {
        printf("listen socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }
    //printf("======TCP Server built======\n");
    return socket_fd;
}

int createTcpClientSocket()
{
    int    socket_fd;

    //初始化Socket
    if( (socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1 )
    {
        printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }

    //printf("======TCP Client built======\n");
    return socket_fd;
}

int enableKeepalive(int socket_fd)
{
    int keepalive = 1; // 开启keepalive属性

    int keepidle = 30;//60; // 如该连接在60秒内没有任何数据往来,则进行探测

    int keepinterval = 1;//5; // 探测时发包的时间间隔为5 秒

    int keepcount = 3; // 探测尝试的次数.如果第1次探测包就收到响应了,则后2次的不再发.

    setsockopt(socket_fd, SOL_SOCKET, SO_KEEPALIVE, (void *)&keepalive, sizeof(keepalive ));

    setsockopt(socket_fd, SOL_TCP, TCP_KEEPIDLE, (void*)&keepidle, sizeof(keepidle ));

    setsockopt(socket_fd, SOL_TCP, TCP_KEEPINTVL, (void *)&keepinterval, sizeof(keepinterval ));

    setsockopt(socket_fd, SOL_TCP, TCP_KEEPCNT, (void *)&keepcount, sizeof(keepcount ));
    return 0;
}

int createTcpClientSocketReuse()
{
    int socket_fd;
    int opt = 1;

    if( (socket_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1 )
    {
        printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }

    if ( setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt) ) == -1 )
    {
        perror("IP and Port reuse err.\n");
        close(socket_fd);
        return -1;
    }

    return socket_fd;
}


void setSocketNonBlock(int socket_fd)
{
    int flags;

    flags = fcntl(socket_fd,F_GETFL,0);//获取建立的sockfd的当前状态（非阻塞）
    fcntl(socket_fd,F_SETFL,flags|O_NONBLOCK);//将当前sockfd设置为非阻塞
    return;
}

int reconnectProc(int socket_tcp_client,struct sockaddr_in tcp_servaddr)
{
    if( connect(socket_tcp_client, (struct sockaddr*)&tcp_servaddr, sizeof(tcp_servaddr)) < 0)
    {
        printf("connect error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }
    return 0;
}

int connectTcpServer(int socket,char *ip,unsigned short port)
{
    struct sockaddr_in     servaddr;

    memset(&servaddr, 0, sizeof(struct sockaddr_in));
    servaddr.sin_family = AF_INET;
    if(strcmp(ip,"INADDR_ANY") == 0)
    {
        servaddr.sin_addr.s_addr = htonl(INADDR_ANY);//IP地址设置成INADDR_ANY,让系统自动获取本机的IP地址。
    }
    else
    {
        servaddr.sin_addr.s_addr = inet_addr(ip);//
    }
    servaddr.sin_port = htons(port);//设置的端口为DEFAULT_PORT

    if( connect(socket, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0)
    {
        printf("connect error: %s(errno: %d)\n",strerror(errno),errno);
        return -1;
    }
    return 0;
}


//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接
//返回-2，表示发送遇到其他问题，可以通过打印信息查看问题，
//返回非负值，表示发送成功
int sendData_TCP_CONNECTOR(CONNECTOR_TCP *dp,char *buff,int len)
{
    int ret;//,i;
    if(dp->fd_socket < 0)
    {
        printf("Tcp send data ERROR.Socket dose not exist.And connector %d was disconnected.\n",dp->idx);
        dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
        return -1;
    }
    ret = send(dp->fd_socket, buff, len, 0);

    if(ret == -1)
    {
        if(errno == EPIPE)
        {
            printf("Tcp send data ERROR.error no = EPIPE.\n");
            printf("IP:%s port:%d client disconnected.And connector %d was disconnected.\n",inet_ntoa(dp->addr_socket.sin_addr),ntohs(dp->addr_socket.sin_port),dp->idx);

            close(dp->fd_socket);
            printf("Closed socket value = %d\n",dp->fd_socket);
            if(dp->fd_socket >= 0)
            {
                dp->fd_socket = -1;
            }
            dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
            return -1;
        }
        printf("Tcp send apdu ERROR.error no = %d.\n",errno);
        return -2;
    }

//    if(ret >= 0)
//    {
//        printf("Tcp send to IP:%s port:%d len = %d:",inet_ntoa(dp->addr_socket.sin_addr),ntohs(dp->addr_socket.sin_port),ret);
//        for(i=0; i<ret; i++)
//        {
//            printf(" %02x",buff[i]);
//        }
//        printf("\n");
//    }

    return ret;
}

//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接
//返回0，表示本次没有收到报文
//返回正数，表示接收到了报文
int recvData_TCP_CONNECTOR(CONNECTOR_TCP *dp,char *buff,int len)
{
    int recvbytes;//,i;

    if(dp->fd_socket < 0)
    {
        printf("Tcp recv data ERROR.Socket dose not exist.And connector %d was disconnected.\n",dp->idx);
        dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
        return -1;
    }

    recvbytes = recv(dp->fd_socket, buff, len, MSG_DONTWAIT);
    if(recvbytes > 0)
    {
//        printf("Tcp recv len = %d:",recvbytes);
//        for(i=0; i<recvbytes; i++)
//        {
//            printf(" %02x",buff[i]);
//        }
//        printf("\n");
        return recvbytes;
    }
    else if(recvbytes == -1 && errno == EAGAIN)
    {
        //printf( "Tcp recv apdu WARN.recvbytes = %d,error no = %d.\n",recvbytes,errno);
        return 0;
    }
    else
    {
        //断开连接
        printf("Tcp recv apdu ERROR.recvbytes = %d,error no = %d. fd = %d, idx = %d\n",recvbytes,errno,dp->fd_socket,dp->idx);
        printf("IP:%s port:%d client disconnected.And thread %d exit.\n",inet_ntoa(dp->addr_socket.sin_addr),ntohs(dp->addr_socket.sin_port),dp->idx);
        close(dp->fd_socket);
        printf("Closed socket value = %d\n",dp->fd_socket);
        if(dp->fd_socket >= 0)
        {
            dp->fd_socket = -1;
        }
        dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
        return -1;
    }
}

//本函数用于初始化客户端连接结构体
//客户端完成一次初始化后，以后一旦遇到发送或接收失败，直接调用连接函数即可
int initLink_TCP_CLIENT(CONNECTOR_TCP *dp,char *ip,int port)
{
    memset(dp,0,sizeof(CONNECTOR_TCP));

    dp->fd_socket = -1;
    //创建客户端socket
    dp->fd_socket = createTcpClientSocketReuse();
    //创建目标地址结构
    createTcpSocketAddrIn(ip,port,&(dp->addr_socket));

    return 0;
}
//本函数用于客户端连接服务器，服务器地址和端口号等信息在客户端结构体初始化的时候已经初始化完成
//返回-1表示连接失败，可以等待一定时间或立即开始重连
//返回0表示连接成功
int connectServer_TCP_CLIENT(CONNECTOR_TCP *dp)
{
    if(dp->fd_socket < 0)
    {
        //创建客户端socket
        dp->fd_socket = createTcpClientSocketReuse();
    }
    if( connect(dp->fd_socket, (struct sockaddr*)&(dp->addr_socket), sizeof(dp->addr_socket)) < 0)
    {
        //printf("TCP client fd %d connect error: %s(errno: %d)\n",dp->fd_socket,strerror(errno),errno);
        close(dp->fd_socket);
        //printf("Closed socket value = %d\n",dp->fd_socket);
        if(dp->fd_socket >= 0)
        {
            dp->fd_socket = -1;
        }
        dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
        return -1;
    }
    else
    {
        //连接成功
        dp->flag_connect = FLAG_VISITOR_CONNECTED;
        printf("IP:%s port:%d connected.\n",inet_ntoa(dp->addr_socket.sin_addr),ntohs(dp->addr_socket.sin_port));
        return 0;
    }
}

//本函数用于初始化服务器连接结构体 初始化ip地址可以使用字符串"INADDR_ANY"匹配主机的任意IP
int initLink_TCP_SERVER(OBJ_TCP_SERVER *dp,char *ip,int port)
{
    int i;
    memset(dp,0,sizeof(OBJ_TCP_SERVER));

    dp->fd_socket = -1;
    for(i=0;i<MAX_CONNECTEOR_NUM;i++)
    {
        dp->array_connector[i].fd_socket = -1;
    }

    //创建服务器socket
    dp->fd_socket = createTcpServerSocket(ip,port,MAX_CONNECTEOR_NUM);
    if(dp->fd_socket == -1)
    {
        printf("Link TCP SERVER socket created failed.\n");
        return -1;
    }
    setSocketNonBlock(dp->fd_socket);//socket设置为非阻塞模式

    return 0;
}

//本函数周期运行，检测是否有空闲连接位置，如果没有，返回,-2，//如果有空闲连接位置，进行一次监听：没有监听到，返回-1；监听到，返回索引号
int runLink_TCP_SERVER(OBJ_TCP_SERVER *dp)
{
    int i,idx_ready=0,sin_addr_size;
    //遍历访问者对象 寻找可以使用的访问者对象 并统计当前连接的数量
    dp->num_connectors = 0;
    for(i=MAX_CONNECTEOR_NUM-1; i>=0; i--)
    {
        if(dp->array_connector[i].flag_connect == FLAG_VISITOR_DISCONNECTED)
        {
            idx_ready = i;
        }
        else
        {
            dp->num_connectors ++;
        }
    }

    if(dp->num_connectors >= MAX_CONNECTEOR_NUM)
    {
        return -2;
    }
    sleep(3);
    //等待连接
    sin_addr_size = sizeof(struct sockaddr_in);
    if((dp->array_connector[idx_ready].fd_socket = accept(dp->fd_socket, (struct sockaddr*)(&(dp->array_connector[idx_ready].addr_socket)), (socklen_t *)&sin_addr_size)) == -1)
    {
        return -1;
    }
    else
    {
        //连接成功
        dp->array_connector[idx_ready].flag_connect = FLAG_VISITOR_CONNECTED;
        dp->array_connector[idx_ready].idx  = idx_ready;
        printf("New connect established. Index = %d, fd = %d, Addr = %s, Port = %d.\n",idx_ready,dp->array_connector[idx_ready].fd_socket,inet_ntoa(dp->array_connector[idx_ready].addr_socket.sin_addr),dp->array_connector[idx_ready].addr_socket.sin_port);
        return idx_ready;
    }
}

void exitLink_TCP_SERVER(OBJ_TCP_SERVER *dp)
{
    int i;

    for(i=0; i<dp->num_connectors; i++)
    {
        if(dp->array_connector[i].fd_socket >= 0)
        {
            close(dp->array_connector[i].fd_socket);
            dp->array_connector[i].fd_socket = -1;
        }
    }
    if(dp->fd_socket >= 0)
    {
        close(dp->fd_socket);
        dp->fd_socket = -1;
    }
}

UINT8 getConnectorSta(CONNECTOR_TCP *dp)
{
    return dp->flag_connect;
}

void exitLink_TCP_CLIENT(CONNECTOR_TCP *dp)
{
    if(dp->fd_socket >= 0)
    {
        close(dp->fd_socket);
        dp->fd_socket = -1;
    }
    dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
}
