#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <math.h>
#include <unistd.h>
#include "TypeDefine.h"
#include "FuncNorm.h"
#include "FuncTcp.h"
#include "FuncLink_UP.h"

int initLink_UP_TCP(LINK_UP_TCP *dp,UINT32 ip_32,UINT32 port)
{
    char buff[256];

    memset(buff,0,256);

    convertUINT32toIP(dp->server_ip,&ip_32);
    dp->server_port = port;
//    sprintf(buff,"select val from tbl_cfg_sg where dev_id=%d and dev_no=%d and id=%d;",0,SG_RUN_NO,SG_RUN_SERVER_IP);
//    prepareAndStepOneSql(NAME_DB_CFG,buff,1,dp->server_ip);
//    dp->server_port = getSgByID_8B(0,SG_RUN_NO,SG_RUN_SERVER_PORT).ui;

    if(strcmp(dp->server_ip,"127.0.0.1") == 0)
    {
        dp->work_mode = 0;
    }
    else
    {
        dp->work_mode = 1;
    }

    if(dp->work_mode == 0) //服务器模式
    {
        initLink_TCP_SERVER(&(dp->obj_server),"INADDR_ANY",dp->server_port);
    }
    else                   //客户端模式
    {
        initLink_TCP_CLIENT(&(dp->obj_client),dp->server_ip,dp->server_port);
    }

    printf("server ip = %s, port = %u, work_mode = %u\n",dp->server_ip,dp->server_port,dp->work_mode);

    return 0;
}

//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接   //返回-2，表示发送遇到其他问题，可以通过打印信息查看问题，   //返回非负值，表示发送成功
int sendData_UP_TCP(LINK_UP_TCP *dp,int fd,char *buff,int len)
{
    if(dp->work_mode == 0) //服务器模式
    {
        return sendData_TCP_CONNECTOR(&(dp->obj_server.array_connector[fd]),buff,len);
    }
    else                   //客户端模式
    {
        return sendData_TCP_CONNECTOR(&(dp->obj_client),buff,len);
    }
}

void sendDataToAll_UP_TCP(LINK_UP_TCP *dp,char *buff,int len)
{
    int i,num;

    if(dp->work_mode == 0) //服务器模式
    {
        num = MAX_CONNECTEOR_NUM;
        for(i=0; i<num; i++)
        {
            if(dp->obj_server.array_connector[i].flag_connect == FLAG_VISITOR_CONNECTED)
            {
                sendData_TCP_CONNECTOR(&(dp->obj_server.array_connector[i]),buff,len);
            }
        }
    }
    else                   //客户端模式
    {
        if(dp->obj_client.flag_connect == FLAG_VISITOR_CONNECTED)
        {
            sendData_TCP_CONNECTOR(&(dp->obj_client),buff,len);
        }
    }
    return;
}
//返回-1，表示连接已关闭或不存在，需要退出当前线程，重新建立连接   //返回0，表示本次没有收到报文   //返回正数，表示接收到了报文
int recvData_UP_TCP(LINK_UP_TCP *dp,int fd,char *buff,int len)
{
    if(dp->work_mode == 0) //服务器模式
    {
        return recvData_TCP_CONNECTOR(&(dp->obj_server.array_connector[fd]),buff,len);
    }
    else                   //客户端模式
    {
        return recvData_TCP_CONNECTOR(&(dp->obj_client),buff,len);
    }
}

//返回值有两种：#define  FLAG_VISITOR_DISCONNECTED            0  // 未连接    //#define  FLAG_VISITOR_CONNECTED               1  // 已连接
int getLinkSta_UP_TCP(LINK_UP_TCP *dp,int fd)
{
    if(dp->work_mode == 0) //服务器模式
    {
        return dp->obj_server.array_connector[fd].flag_connect;
    }
    else                   //客户端模式
    {
        return dp->obj_client.flag_connect;
    }
}

int getConnect_UP_TCP(LINK_UP_TCP *dp)
{
    int ret=-1;
    if(dp->work_mode == 0) //服务器模式
    {
        ret = runLink_TCP_SERVER(&(dp->obj_server));
    }
    else                   //客户端模式
    {
        if(dp->obj_client.flag_connect == FLAG_VISITOR_DISCONNECTED)
        {
            sleep(3);
            ret = connectServer_TCP_CLIENT(&(dp->obj_client));
        }
    }
    return ret;
}

void exitLink_UP_TCP(LINK_UP_TCP *dp)
{
    if(dp->work_mode == 0) //服务器模式
    {
        exitLink_TCP_SERVER(&(dp->obj_server));
    }
    else                   //客户端模式
    {
        exitLink_TCP_CLIENT(&(dp->obj_client));
    }
}

void showFdMsg_UP_TCP(LINK_UP_TCP *link,int fd)
{
    CONNECTOR_TCP *dp;
    if(link->work_mode == 0) //服务器模式
    {
        dp = &(link->obj_server.array_connector[fd]);
    }
    else                   //客户端模式
    {
        dp = &(link->obj_client);
    }

    printf("LINK_TCP_FD %d MSG: IP = %s, port = %d, sta = %d.\n",fd,inet_ntoa(dp->addr_socket.sin_addr),dp->addr_socket.sin_port,dp->flag_connect);
}

