/*
 * @Author: clay
 * @Date: 2025-07-01 17:14:56
 * @LastEditors: clay
 * @LastEditTime: 2026-04-24 11:09:20
 * @FilePath: \IEC101_IEC62351-2026年3月24日140451\rtpd.hmi\hmi2.1\app_101S\src\AppInit.c
 * @Description: 
 * 
 * Copyright (c) 2025 by ${git_name_email}, All Rights Reserved. 
 */

/***************************AppInit.c*******************************
*                                                                  *
*    This file is to provide interface to initilize the application*
*Compoents, and init some system variable which needed to be set by*
*Application                                                       *
*                                                                  *
********************************************************************/

#include "uapcslave.h"
#include "TypeDefine.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "HMISub.h"
#include "setting.h"
#include "WaveExtern.h"
#include "EventExtern.h"
#include "SRAMManager.h"
#include "version.h"
#include "FuncTcp.h"
#include "FuncClock.h"
#include "ModDataManage_60870.h"
#include "ModProtocal_101S.h"
#include "ModBackDoor.h"
#include "uart.h"
#include "_security.h"
#include "log.h"


UART_DEV *p_UART_DEV;
// FILE *s101Log;

int appNewComponent()
{
    //this board, the first htm create interrupt signal
    //at least and at most ,one master
    setHtmInterruptMode(1,1);

    p_UART_DEV = newUart(&g_UART_DEV,NULL,"UART");
    if (p_UART_DEV == NULL)
    {
        printf("newUart failed!\n");
        return -1;
    }
    else
    {
        printf("newUart success!\n");
    }

    if (newModDataManage_60870(&g_MOD_DATAMANAGE_60870,NULL,"Data60870_101") == NULL)
    {
        printf("MOD_DATAMANAGE_60870_101 failed!\n");
        return -1;
    }
    else
    {
        printf("MOD_DATAMANAGE_60870_101 success!\n");
    }

    if (newModProtocal_101S(&(g_MOD_PROTOCAL_101S[0]),NULL,"Iec101S_A",0) == NULL)
    {
        printf("MOD_PROTOCAL_101S_A failed!\n");
        return -1;
    }
    else
    {
        printf("MOD_PROTOCAL_101S_A success!\n");
    }

    if (newModProtocal_101S(&(g_MOD_PROTOCAL_101S[1]),NULL,"Iec101S_B",1) == NULL)
    {
        printf("MOD_PROTOCAL_101S_B failed!\n");
        return -1;
    }
    else
    {
        printf("MOD_PROTOCAL_101S_B success!\n");
    }

    if (newBackDoor(&(g_BACK_DOOR_MODULE),NULL,"Assist101") == NULL)
    {
        printf("Assist101 failed!\n");
        return -1;
    }
    else
    {
        printf("Assist101 success!\n");
    }

    //defineSignalOut((Component *)p_UART_DEV, (void *)&version, "version type=l level=4");

  // defineSignalOut((Component *)pModbusMaster, (void *)&lib_version, "lib_version type=l level=4");
    return 0;
}

int appInitComponent()
{
    /*Init component*/
    // addTimerTask(200,(void*)updataCurrentTime,NULL);

    // s101Log = fopen("/home/wave/101S.log","w");
    // if(s101Log != NULL)
    // {
    //     log_add_fp(s101Log,LOG_TRACE);
    // }

    if(initUart(p_UART_DEV) < 0)
    {
        printf("initUart failed!\n");
    }
    else
    {
        printf("initUart success.\n");
    }

    if(initModDataManage_60870(&g_MOD_DATAMANAGE_60870) < 0)
    {
        printf("initModDataManage_60870 failed!\n");
        return -1;
    }
    else
    {
        printf("initModDataManage_60870 success %lu\n",sizeof(g_MOD_DATAMANAGE_60870));
    }

    if (initModProtocal_101S(&g_MOD_PROTOCAL_101S[0],0) < 0)  //串口A
    {
        printf("initModProtocal_101S_A failed!\n");
        return -1;
    }
    else
    {
        printf("initModProtocal_101S_A success %lu\n",sizeof(MOD_PROTOCAL_101S));
    }

    if (initModProtocal_101S(&g_MOD_PROTOCAL_101S[1],1) < 0)  //串口B
    {
        printf("initModProtocal_101S_B failed!\n");
        return -1;
    }
    else
    {
        printf("initModProtocal_101S_B success %lu\n",sizeof(MOD_PROTOCAL_101S));
    }

    if (initBackDoor(&(g_BACK_DOOR_MODULE)) < 0)
    {
        printf("initAssist failed!\n");
        return -1;
    }
    else
    {
        printf("initAssist %lu\n",sizeof(g_BACK_DOOR_MODULE));
    }
    return 0;
}
