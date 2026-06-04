#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <unistd.h>
#include "TypeDefine.h"
#include "FuncUdp.h"
#include    "ModBackDoor.h"

BACK_DOOR_MODULE g_BACK_DOOR_MODULE;

BACK_DOOR_MODULE * newBackDoor(BACK_DOOR_MODULE *dp,Component *Parent,const char *Name)
{
    dp->type_name = "Assist101";
    dp->parent = Parent;
    dp->name = Name;
    dp->InitComponent = initBackDoor;

    defineComponent((Component*)dp);

    defineSignalOut((Component*)dp, (void*)&(dp->out_cmd),"out_cmd type=cu level=3");

    return dp;
}


int initBackDoor(BACK_DOOR_MODULE *dp)
{
    //memset(dp,0,sizeof(BACK_DOOR_MODULE));
    dp->out_cmd = MEAS_ADJ_NULL;
    dp->ui_start_flag = 0x5555;
    dp->i_fd_udp_socket = createUdpServerSocket(BACK_DOOR_IP,BACK_DOOR_PORT);
    //printf("back door socket = %d\n",dp->i_fd_udp_socket);

    if(newThread(0,40,runBackDoor,dp))
    {
        printf("runBackDoor newThread failed\n");
        return -1;
    }

    return dp->i_fd_udp_socket;
}

void recv_BackDoor(BACK_DOOR_MODULE *dp)
{
    int ret,len=sizeof(dp->str_client_socket_addr);
    //OBJ_DATA data;
    //char *pt;
    memset(dp->c_recv_buff,0,BACK_DOOR_BUFF_LEN);
    memset(dp->c_send_buff,0,BACK_DOOR_BUFF_LEN);

    dp->c_recv_buff[0] =0;
    dp->c_send_buff[0]=0;
    //writeLog_Plat(_DEBUG_,"recv back door response start.fd = %d,len=%d\n",dp->i_fd_udp_socket,len);
    ret = recvfrom(dp->i_fd_udp_socket,dp->c_recv_buff,BACK_DOOR_BUFF_LEN,0,(struct sockaddr *)&(dp->str_client_socket_addr),(socklen_t *)&len);
    if(ret > 0)
    {
        if(strlen(dp->c_recv_buff)<BACK_DOOR_BUFF_LEN)
            printf("recv %s\n",dp->c_recv_buff);
        else
            return;
        dp->ui_send_flag = 0xaaaa;
        if(dp->ui_start_flag != 0xaaaa)
        {
            if(strcmp(BACK_DOOR_CMD_OPEN,dp->c_recv_buff)==0)
            {
                dp->ui_start_flag = 0xaaaa;
                sprintf((dp->c_send_buff),"Open BackDoor.\n");
            }
            else
            {
                sprintf((dp->c_send_buff),"BackDoor is not open.\n");
            }
        }
        else
        {
            if(strcmp(BACK_DOOR_CMD_CLOSE,dp->c_recv_buff)==0)
            {
                dp->ui_start_flag = 0x5555;
                sprintf((dp->c_send_buff),"Close BackDoor.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_ADJ_PWR_GAIN,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_PWR_GAIN;//sendAdjCmd_Inner(MEAS_ADJ_PWR_GAIN);
                sprintf((dp->c_send_buff),"Trigger Auto-adj Pwr Gain One time.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_ADJ_PHASE,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_PHASE;//sendAdjCmd_Inner(MEAS_ADJ_PHASE);
                sprintf((dp->c_send_buff),"Trigger Auto-adj Phase One time.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_ADJ_PWR_OFFSET,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_PWR_OFFSET;//sendAdjCmd_Inner(MEAS_ADJ_PWR_OFFSET);
                sprintf((dp->c_send_buff),"Trigger Auto-adj Pwr Offset One time.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_ADJ_RMS_OFFSET,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_RMS_OFFSET;//sendAdjCmd_Inner(MEAS_ADJ_RMS_OFFSET);
                sprintf((dp->c_send_buff),"Trigger Auto-adj Rms Offset One time.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_ADJ_RMS_GAIN,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_RMS_GAIN;//sendAdjCmd_Inner(MEAS_ADJ_RMS_GAIN);
                sprintf((dp->c_send_buff),"Trigger Auto-adj Rms Gain One time.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_CLR_AUTOADJ_PARA,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_CLEAR;//sendAdjCmd_Inner(MEAS_ADJ_CLEAR);
                sprintf((dp->c_send_buff),"Clear Auto-adj Parameter.\n");
            }
            else if(strcmp(BACK_DOOR_CMD_ADJ_SAVE,dp->c_recv_buff)==0)
            {
                dp->out_cmd = MEAS_ADJ_NULL;//sendAdjCmd_Inner(MEAS_ADJ_CLEAR);
                sprintf((dp->c_send_buff),"Clear Auto-adj Parameter.\n");
            }
//            else if(strncmp(BACK_DOOR_CMD_CTRL,dp->c_recv_buff,4)==0)
//            {
//                pt = &(dp->c_recv_buff[5]);
//                sscanf(pt,"%d %d %d",&(data.dev_id),&(data.dev_no),&(data.id));
//                data.dt = DT_UINT8;
//                data.val = setVar_I(data.val,1);
//                data.q.i = 0;
//                data.fc  = FC_CO;
//                getSysTime(&(data.t));
//                //updateItemsInRtTblByID(NAME_TBL_RT_CO,&data,1);
//                setOneObjData_hiredis(&data);
//                sprintf((dp->c_send_buff),"ctrl dev_id=%d dev_no=%d id=%d recv.\n",data.dev_id,data.dev_no,data.id);
//                freeVar(data.val);
//            }
            else
            {
                sprintf((dp->c_send_buff),"BackDoor is open. But the cmd recv is wrong\n");
            }
            writeOutVarVal(&(dp->out_cmd));
            printf("out cmd = %d\n",dp->out_cmd);
        }
    }
    return;
}

void send_BackDoor(BACK_DOOR_MODULE *dp)
{
    int ret,len=sizeof(dp->str_client_socket_addr);
    if(dp->ui_send_flag == 0xaaaa)
    {
        dp->ui_send_flag = 0x5555;
        ret = sendto(dp->i_fd_udp_socket,dp->c_send_buff,strlen(dp->c_send_buff),0,(struct sockaddr *)&(dp->str_client_socket_addr),(socklen_t)len);
        if(ret < 0)
        {
            perror("sendto err:");
        }
    }
    return;
}

void * runBackDoor(void * args)
{
    BACK_DOOR_MODULE *dp = (BACK_DOOR_MODULE *)args;
    //int ret;
    //UINT32 t_cnt = time(NULL);
    //printThreadAlive(THREAD_PERIOD_PRINT,NULL,"Thread Assist");
//    ret = initBackDoor(&(g_BACK_DOOR_MODULE));
//    if(ret < 0)
//    {
//        printf("Assist built err.So Assist exit.\n");
//        return NULL;
//    }
    while(1)
    {
        recv_BackDoor(&(g_BACK_DOOR_MODULE));
        usleep(200000);
        send_BackDoor(&(g_BACK_DOOR_MODULE));
        usleep(200000);
        if(dp->ui_close_flag == 0xaaaa)
        {
            close(dp->i_fd_udp_socket);
            return NULL;
        }
        //pthread_testcancel();
    }

    return NULL;
}
