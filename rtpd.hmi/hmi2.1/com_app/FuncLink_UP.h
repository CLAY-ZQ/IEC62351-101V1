#ifndef _FUNC_LINK_UP_
#define _FUNC_LINK_UP_

typedef struct
{
    char               server_ip[16];
    int                server_port;

    UINT8              work_mode; //1 client 0 server
    UINT8              reserved[3];
    OBJ_TCP_SERVER     obj_server;
    CONNECTOR_TCP      obj_client;
}LINK_UP_TCP;


//如果配置服务器IP地址为127.0.0.1，则工作在服务器模式，否则工作在客户端模式
extern int initLink_UP_TCP(LINK_UP_TCP *dp,UINT32 ip_32,UINT32 port);
//返回值（在该MOD中，该返回值定义为fd）：-1：没有连接；>=0，表示已获得连接，返回值表示连接的下标，可用于应用调用该MOD的收发函数(recvData_UP_TCP、sendData_UP_TCP)时作为传递参数
extern int getConnect_UP_TCP(LINK_UP_TCP *dp);
//返回值有两种：#define  FLAG_VISITOR_DISCONNECTED            0  // 未连接    //#define  FLAG_VISITOR_CONNECTED               1  // 已连接
extern int getLinkSta_UP_TCP(LINK_UP_TCP *dp,int fd);
//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接   //返回0，表示本次没有收到报文   //返回正数，表示接收到了报文
extern int recvData_UP_TCP(LINK_UP_TCP *dp,int fd,char *buff,int len);
//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接   //返回-2，表示发送遇到其他问题，可以通过打印信息查看问题，   //返回非负值，表示发送成功
extern int sendData_UP_TCP(LINK_UP_TCP *dp,int fd,char *buff,int len);
//向所有有效的链接发送
extern void sendDataToAll_UP_TCP(LINK_UP_TCP *dp,char *buff,int len);
//显示该fd的信息
extern void showFdMsg_UP_TCP(LINK_UP_TCP *link,int fd);
//
extern void exitLink_UP_TCP(LINK_UP_TCP *dp);
#endif // _MOD_LINK_TCP_
