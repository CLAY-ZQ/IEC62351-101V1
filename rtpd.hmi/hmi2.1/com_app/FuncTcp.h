#ifndef    _FUNC_TCP_
#define    _FUNC_TCP_

extern void createTcpSocketAddrIn(char *ip,unsigned short port,struct sockaddr_in   *servaddr);
extern int createTcpServerSocket(char *ip,unsigned short port,int listen_num);
extern int createTcpClientSocket();
extern void setSocketNonBlock(int socket_fd);
extern int reconnectProc(int socket_tcp_client,struct sockaddr_in tcp_servaddr);
extern int connectTcpServer(int socket,char *ip,unsigned short port);
extern int createTcpClientSocketReuse();

#define MAX_CONNECTEOR_NUM     4

typedef struct
{
    //连接属性
    struct sockaddr_in     addr_socket;          // 地址：TCP/IP 端口 结构体
    INT32                   fd_socket;            // 句柄：连接者的连接socket，非监听socket
    INT32                   idx;                  // 下标：该connector在其所在数组中的下标
    UINT8                   flag_connect;         // 标志：连接状态
    UINT8                   reserved[3];
} CONNECTOR_TCP;

typedef struct
{
    INT32                   fd_socket;                 // 句柄：本体的监听socket
    CONNECTOR_TCP           array_connector[MAX_CONNECTEOR_NUM];
    INT32                   num_connectors;            // 当前连接者数量
} OBJ_TCP_SERVER;

//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接   //返回0，表示本次没有收到报文   //返回正数，表示接收到了报文
extern int recvData_TCP_CONNECTOR(CONNECTOR_TCP *dp,char *buff,int len);
//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接   //返回-2，表示发送遇到其他问题，可以通过打印信息查看问题，   //返回非负值，表示发送成功
extern int sendData_TCP_CONNECTOR(CONNECTOR_TCP *dp,char *buff,int len);
//本函数用于初始化客户端连接结构体 //客户端完成一次初始化后，以后一旦遇到发送或接收失败，直接调用连接函数即可
extern int initLink_TCP_CLIENT(CONNECTOR_TCP *dp,char *ip,int port);
//本函数用于客户端连接服务器，//返回-1表示连接失败，可以等待一定时间或立即开始重连   //返回1表示连接成功
extern int connectServer_TCP_CLIENT(CONNECTOR_TCP *dp);
//关闭客户端
extern void exitLink_TCP_CLIENT(CONNECTOR_TCP *dp);
//本函数用于初始化服务器连接结构体 初始化ip地址可以使用字符串"INADDR_ANY"匹配主机的任意IP
extern int initLink_TCP_SERVER(OBJ_TCP_SERVER *dp,char *ip,int port);
//本函数周期运行，检测是否有空闲连接位置，如果没有，返回,-2，//如果有空闲连接位置，进行一次监听：没有监听到，返回-1；监听到，返回索引号
extern int runLink_TCP_SERVER(OBJ_TCP_SERVER *dp);
//关闭服务器
extern void exitLink_TCP_SERVER(OBJ_TCP_SERVER *dp);

extern UINT8 getConnectorSta(CONNECTOR_TCP *dp);
extern void showAddrAndPort(CONNECTOR_TCP *dp,char *buff);
#endif // _FUNC_TCP_
