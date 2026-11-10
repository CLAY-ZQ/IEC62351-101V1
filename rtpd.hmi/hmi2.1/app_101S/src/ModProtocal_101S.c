/*
 * @Author: clay
 * @Date: 2025-07-01 17:14:56
 * @LastEditors: clay
 * @LastEditTime: 2026-06-25 09:49:16
 * @FilePath: \IEC101_IEC62351-2026Äê6ÔÂ4ÈÕ121934\rtpd.hmi\hmi2.1\app_101S\src\ModProtocal_101S.c
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <termios.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <net/if.h>
#include <math.h>
#include <stdarg.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "TypeDefine.h"
#include "FuncNorm.h"
#include "FuncClock.h"
#include "HMISub.h"
#include "WaveExtern.h"
#include "EventExtern.h"
#include "SRAMManager.h"
#include "uart.h"
#include "ModDataManage_60870.h"
#include "ModProtocal_101S.h"
#include "print_hex.h"
#include "_security.h"
#include "log.h"
#include "FuncNorm.h"

MOD_PROTOCAL_101S g_MOD_PROTOCAL_101S[2];
UINT8                  flag_comm[2];
pthread_mutex_t         uart_lock;

static Uint8 frameLength = 0;   /*?????*/
static Uint8 totalBytes = 0;    /*????????????*/


/**
 * @brief ??????????????
 * 
 * @param self ???????????
 */
static void show_rx_fixed_frame(OBJ_FIX_APDU_101 *self)
{
    char showText[512] = {0};
    char tmp[256];
    sprintf(tmp, "Fixed Frame DIR=%d PRM=%d FCB=%d FCV=%d Function<%d>", 
            CHECK_BIT(self->ctrl, CTRL_AREA_DIR_POS),
            CHECK_BIT(self->ctrl, CTRL_AREA_PRM_POS),
            CHECK_BIT(self->ctrl, CTRL_AREA_FCB_POS),
            CHECK_BIT(self->ctrl, CTRL_AREA_FCV_POS),
            CHECK_FUNC(self->ctrl)
    );
    strcat(showText, tmp);

    switch (CHECK_FUNC(self->ctrl))
    {
    case FUN_CODE_C_RESTART:        strcat(showText, ",Reset of remote link"); break;
    case FUN_CODE_C_RESET_PROC:     strcat(showText, ",Reset of user process"); break; 
    case FUN_CODE_C_SENDDATA:       strcat(showText, ",SEND/CONF user data"); break;
    case FUN_CODE_C_SENDDATA_NACK:  strcat(showText, ",SEND/NO REPLY user data"); break;
    case FUN_CODE_C_CALL_REQ:       strcat(showText, ",REQUEST for access demand"); break;
    case FUN_CODE_C_CALL_LINK_STA:  strcat(showText, ",REQUEST/RESP request status of link"); break;
    case FUN_CODE_C_CALL_DATA1:     strcat(showText, ",REQUEST/RESP request user data class 1"); break;  
    case FUN_CODE_C_CALL_DATA2:     strcat(showText, ",REQUEST/RESP request user data class 2"); break;  
    default:
        break;
    }

    sprintf(tmp, ",Link address=%d", self->addr[0] + (self->addr[1] * 256));
    strcat(showText, tmp);
    // log_debug("%s", showText);
}

/**
 * @brief ??????????????
 * 
 * @param self ???????????
 */
static void show_tx_fixed_frame(OBJ_FIX_APDU_101 *self)
{
    char showText[512] = {0};
    char tmp[256];
    sprintf(tmp, "Fixed Frame DIR=%d PRM=%d ACD=%d DFC=%d Function<%d>", 
            CHECK_BIT(self->ctrl, CTRL_AREA_DIR_POS),
            CHECK_BIT(self->ctrl, CTRL_AREA_PRM_POS),
            CHECK_BIT(self->ctrl, CTRL_AREA_FCB_POS),
            CHECK_BIT(self->ctrl, CTRL_AREA_FCV_POS),
            CHECK_FUNC(self->ctrl)
    );
    strcat(showText, tmp);

    switch (CHECK_FUNC(self->ctrl))
    {
    case FUN_CODE_M_CON_CONFIRM:    strcat(showText, ",CONFIRM: ACK"); break;
    case FUN_CODE_M_CON_BUSY:       strcat(showText, ",CONFIRM: NACK"); break;
    case FUN_CODE_M_RESP_LINK_STA:  strcat(showText, ",RESPOND: status of link"); break;
    case FUN_CODE_M_RESP_NO_DATA:   strcat(showText, ",RESPOND: requested data not available"); break;
    default:
        break;
    }

    sprintf(tmp, ",Link address=%d", self->addr[0] + (self->addr[1] * 256));
    strcat(showText, tmp);
    log_debug("\r\b %s \r\n", showText);
}

/**
 * @brief ??????????????    
 * 
 * @param self ???????????
 */
static void show_rx_var_frame(OBJ_APDU_101 *self)
{
    char showText[1024] = {0};
    char tmp[256] = {0};
    
    sprintf(tmp, "Variable Frame DIR=%d PRM=%d FCB=%d FCV=%d ACD=%d DFC=%d Function<%d>", 
            CHECK_BIT(self->apci.ctrl, CTRL_AREA_DIR_POS),
            CHECK_BIT(self->apci.ctrl, CTRL_AREA_PRM_POS),
            CHECK_BIT(self->apci.ctrl, CTRL_AREA_FCB_POS),
            CHECK_BIT(self->apci.ctrl, CTRL_AREA_FCV_POS),
            CHECK_BIT(self->apci.ctrl, CTRL_AREA_ACD_POS),
            CHECK_BIT(self->apci.ctrl, CTRL_AREA_DFC_POS),
            CHECK_FUNC(self->apci.ctrl)
    );
    strcat(showText, tmp);

    sprintf(tmp, ",Link address=%d \n", self->apci.addr[0] + (self->apci.addr[1] * 256));
    strcat(showText, tmp);

    switch (self->asdu.type)
    {
    case ASDU_TYPE_60870_CALL_ALL:  sprintf(tmp, "ASDU  <%d> interrogation command (C_IC_NA_1)\n", self->asdu.type); strcat(showText, tmp); break;
    case ASDU_TYPE_60870_TIME_SYNC: sprintf(tmp, "ASDU  <%d> clock synchronization command (C_CS_NA_1)\n", self->asdu.type); strcat(showText, tmp); break;
    case ASDU_TYPE_60870_TEST:      sprintf(tmp, "ASDU  <%d> test command (C_TS_NA_1)\n", self->asdu.type); strcat(showText, tmp); break;
    case ASDU_TYPE_60870_CMD_SP:    sprintf(tmp, "ASDU  <%d> single command (C_SC_NA_1)\n", self->asdu.type); strcat(showText, tmp); break;
    default:
        break;
    }

    sprintf(tmp, "SQ=%d Number of elements=%d \n", ((self->asdu.vsq >> 7) & 0X01), self->asdu.vsq & 0x7f);
    strcat(showText, tmp);
    
    UINT16 COT = self->asdu.val[0] + (self->asdu.val[1] * 256);
    UINT16 CAA = self->asdu.val[2] + (self->asdu.val[3] * 256);
    UINT16 IOA = self->asdu.val[4] + (self->asdu.val[5] * 256);

    sprintf(tmp, "Cause of transmission: <%d> \n", COT & 0x0f);
    strcat(showText, tmp);
    sprintf(tmp, "Originator address: %d \n", (COT >> 8) & 0x0f);
    strcat(showText, tmp);
    sprintf(tmp, "Common address: %d \n", CAA);
    strcat(showText, tmp);
    sprintf(tmp, "IOA: %d", IOA);
    strcat(showText, tmp);

    log_debug("\r\n %s \r\n", showText);
}

///??¡¦???? ???
//??¡¦?? ???????
void makeFixApdu_101S(LINK_101S *dp,OBJ_FIX_APDU_101 *fix,UINT8 ctrl,int flag_ext_ctrl)
{
    UINT16 addr_device = dp->addr_device;
    int len = dp->len_addr;

    fix->head = 0x10;
    if(dp->port_protocol == PROT_B101S)
    {
#ifdef CTRL_DIR_REV_101
        fix->ctrl = ctrl;
#else
        fix->ctrl = LPCI_DIR_S(ctrl);
#endif
    }
    else if(flag_ext_ctrl == 0)
    {
        if(dp->queue_asdu_r1.pt_in != dp->queue_asdu_r1.pt_out) /*??????????????????*/
        {
            fix->ctrl = LPCI_ACD_S(ctrl);
        }
        else
        {
            fix->ctrl = LPCI_ACD_C(ctrl);
        }
    }

    fix->addr[0] = (addr_device) & 0xff;
    fix->addr[1] = ((addr_device) >> 8) & 0xff;
    if(len == 1)
    {
        fix->crc  = fix->ctrl + fix->addr[0];
    }
    else
    {
        fix->crc  = fix->ctrl + fix->addr[0] + fix->addr[1];
    }

    fix->tail = 0x16;
}
//??¡¦?? ???????
void makeFlexApdu_101S(LINK_101S *dp,OBJ_APDU_101 *apdu,OBJ_ASDU_60870 *asdu)
{
    UINT16 addr_device = dp->addr_device;
    int pt,len_addr;
    char buff[512];
    apdu->asdu = *asdu;

    //?????????????apci
    apdu->apci.head_1 = 0x68;
    apdu->apci.length_1 = asdu->len + 3;
    apdu->apci.length_2 = apdu->apci.length_1;
    apdu->apci.head_2 = 0x68;
    apdu->apci.addr[0] = addr_device & 0xff;
    apdu->apci.addr[1] = (addr_device >> 8) & 0xff;
    //????ctrl
    if(dp->port_protocol == PROT_B101S)
    {
#ifdef CTRL_DIR_REV_101
        apdu->apci.ctrl = FUN_CODE_C_SENDDATA;
#else
        apdu->apci.ctrl = LPCI_DIR_S(FUN_CODE_C_SENDDATA);
#endif // CTRL_DIR_REV_101
    }
    else
    {
        apdu->apci.ctrl = FUN_CODE_M_RESP_DATA;
        if(dp->queue_asdu_r1.pt_in != dp->queue_asdu_r1.pt_out)
        {
            apdu->apci.ctrl = LPCI_ACD_S(apdu->apci.ctrl);
        }
        else
        {
            apdu->apci.ctrl = LPCI_ACD_C(apdu->apci.ctrl);
        }
    }

    // apdu->apci.ctrl = LPCI_PRM_S(apdu->apci.ctrl);
    // if(dp->port_protocol == PROT_B101S)
    // {
    //     apdu->apci.ctrl = LPCI_FCV_S(apdu->apci.ctrl);
    //     if (dp->fcb_send == 0)
    //     {
    //         apdu->apci.ctrl = LPCI_FCB_C(apdu->apci.ctrl);
    //     }
    //     else
    //     {
    //         apdu->apci.ctrl = LPCI_FCB_S(apdu->apci.ctrl);
    //     }
    //     dp->fcb_send = (dp->fcb_send + 1) % 2;
    // }

    pt = asdu->len - 2;

    len_addr = dp->len_addr;
    if(len_addr == 1)
    {
        apdu->apci.length_1 = apdu->apci.length_1 - 1;
        apdu->apci.length_2 = apdu->apci.length_2 - 1;
        memcpy(buff,(char *)&(apdu->apci.head_1),6);
        memcpy(&(buff[6]),(char *)&(apdu->asdu.type),sizeof(OBJ_ASDU_60870));
        //???????
        apdu->asdu.val[pt] = getCheckSum((UINT8 *)&(buff[4]),apdu->apci.length_1);
    }
    else
    {
        //???????
        apdu->asdu.val[pt] = getCheckSum((UINT8 *)&(apdu->apci.ctrl),apdu->apci.length_1);
    }
    //TRACE_DEBUG("101 TI %d pt = %d cksum = %02x\n",apdu->asdu.type,pt,apdu->asdu.val[pt]);
    pt++;
    //????????
    apdu->asdu.val[pt] = 0x16;
    return;
}
//??¡¦?? ???????????
int sendOneApci_101S(LINK_101S *dp,OBJ_FIX_APDU_101 *apci)
{
    //LINK_101S *dp = &(g_MOD_PROTOCAL_101S.layer_link);
    int len,len_addr = dp->len_addr;
    char *buff;
    ssize_t ret;
    //char buff_raw[2*SIZE_RECV_BUFF_60870];
    //char msg_buff[256];

    //sprintf(msg_buff,"New connect was broken. Addr = %s, Port = %d.",inet_ntoa(dp->addr_socket.sin_addr),dp->addr_socket.sin_port);

    buff = (char *)apci;
    if(len_addr == 1)
    {
        len  = 5;
        apci->addr[1] = apci->crc;//0x16;
        apci->crc = 0x16;
    }
    else
    {
        len  = 6;
    }

    dp->fix_apdu_send = *apci;

    //????
//    if(dp->enable_esam != 0)
//    {
//        ret = SendEsamFrame((UINT8 *)buff,len,1,(UINT8 *)buff_raw);
//        ret = send_Uart(dp->fd_uart, buff_raw, ret);
//    }
//    else
//    {    
//    }
    ret = send_Uart(uart[dp->fd_uart].fd, buff, len);
    if(ret < 0)
    {
        TRACE_DEBUG("Uart send apdu not all.error no = %d.\n",errno);
        return -1;
    }

#if (ENABLE_DEBUG_PROTOCAL_101S == 1)    
    OBJ_TIME t;
    getSysTime(&t);
    char prifex[64] = {0};
    sprintf(prifex, "<<<< %02d:%02d:%02d.%03d \n", t.hour,t.min,t.sec,t.ms);

    char string[255] = {0};
    hex_to_string(buff,len,string,255);
    log_trace("%s%s",prifex,string);
#endif

    // printHex(prifex, buff, len, 32);

    //TRACE_DEBUG("Thread 101S_%c: send 0x10 frame. ctrl = 0x%02x,\tlen = %d.\n",'A'+dp->fd_uart,apci->ctrl,ret);
    dp->cnt_connect = getMonoSec();
//    TRACE_DEBUG("101S send %d bytes:",ret);
//    for(i=0; i<ret; i++)
//    {
//        writeLog_App(""," %02x",buff[i]);
//    }
//    writeLog_App("","\n");
    usleep(5000);       
    return 0;
}


//??¡¦?? ???????????
int sendOneApdu_101S(LINK_101S *dp,OBJ_APDU_101 *apdu)
{
    int len;
    char *buff;
    ssize_t ret;
    //char buff_raw[2*SIZE_RECV_BUFF_60870];
    int len_addr;
    char data[512];
    //char msg_buff[256];

    //sprintf(msg_buff,"New connect was broken. Addr = %s, Port = %d.",inet_ntoa(dp->addr_socket.sin_addr),dp->addr_socket.sin_port);

    len_addr = dp->len_addr;

    if(len_addr == 1)
    {
        memcpy(data,(char *)&(apdu->apci.head_1),6);
        memcpy(&(data[6]),(char *)&(apdu->asdu.type),sizeof(OBJ_ASDU_60870));
        buff = data;
    }
    else
    {
        buff = (char *)apdu;
    }

    len  = apdu->apci.length_1 + 6;
    if(dp->port_protocol == PROT_B101S)
    {
        dp->flag_wait_ack = 0xaa;
    }

    //????
//    if(dp->enable_esam != 0)
//    {
//        ret = SendEsamFrame((UINT8 *)buff,len,1,(UINT8 *)buff_raw);
//        ret = send_Uart(dp->fd_uart, buff_raw, ret);
//    }
//    else
//    {

    ret = send_Uart(uart[dp->fd_uart].fd, buff, len);
//    }
    if(ret < 0)
    {
        dp->flag_wait_ack = 0x55;
        TRACE_DEBUG("Uart send apdu not all.error no = %d.\n",errno);
        return -1;
    }

#if (ENABLE_DEBUG_PROTOCAL_101S == 0) 
    char prifex[64] = {0};
    OBJ_TIME t;
    getSysTime(&t);
    sprintf(prifex, "<<<< %02d:%02d:%02d.%03d \n", t.hour,t.min,t.sec,t.ms);
    char string[1024] = {0};
    hex_to_string(buff,len,string,1024);
    log_trace("%s%s",prifex,string);
    // printHex(prifex, buff, len, 32);
#endif

    if(dp->port_protocol == PROT_U101S)
    {
        dp->flag_wait_ack = 0x55;
    }

    TRACE_EXCEPTION_PRINT("Thread 101S_%c: send 0x68 frame. ctrl = 0x%02x,\tTI = %d,\tCOT = 0x%02x,\tlen = %d.\n",'A'+dp->fd_uart,apdu->apci.ctrl,apdu->asdu.type,apdu->asdu.val[0],ret);
    dp->cnt_wait_ack = (UINT32)getMonoSec();
    dp->cnt_connect = dp->cnt_wait_ack;
    dp->apdu_send = *apdu;

    struct timeval tv;
    gettimeofday(&tv, NULL);   
    time_t current_time = tv.tv_sec * 1000 + tv.tv_usec / 1000;

    APP_60870 *pAppLayer = &g_MOD_PROTOCAL_101S[dp->fd_uart].layer_app; 
    SecurityEX_setTimestampResend(pAppLayer->security_ex, current_time);

    if(apdu->asdu.type == S_CH_NA_1)
    {
        SecurityEX_startChangerReplyTimer(pAppLayer->security_ex);
    }

    if(apdu->asdu.type == S_RP_NA_1)
    {
        SecurityEX_startChangerReplyTimer(pAppLayer->security_ex);
    }
    
    // dp->serial_resend_flag = 1;   //?????????????

    // APP_60870 *pAppLayer = &g_MOD_PROTOCAL_101S[dp->fd_uart].layer_app; /*?????¨¾????*/
    // if(SecurityEX_isResend(pAppLayer->security_ex))
    // {
       
    // }
    

//    TRACE_DEBUG("101S send %d bytes:",ret);
//    for(i=0; i<ret; i++)
//    {
//        writeLog_App(""," %02x",buff[i]);
//    }
//    writeLog_App("","\n");
    usleep(5000);
    return 0;
}

/**
 * @brief   ??????????????????¡¦??????
 */
void recvProcess_LinkLayer_101S(LINK_101S *dp)
{
    int i,num,pt,pt_last;
    RECV_BUFF_60870  *recv_buf = &(dp->buff_recv);
    QUEUE_BYTE *uart_buff = &(uart[dp->fd_uart].queue_recv);                    //????????????

    num  = (uart_buff->pt_in + MAX_BUFF_NUM - uart_buff->pt_out) & MASK_BUFF;   //???????
    pt_last = recv_buf->pt_in;

    /*????????????????????¡¦??????*/
    for(i=0; i<num; i++)
    {
        pt = (i + uart_buff->pt_out) & MASK_BUFF;
        recv_buf->buff[recv_buf->pt_in] = uart_buff->buff[pt];
        recv_buf->pt_in = (recv_buf->pt_in + 1) & MASK_RECV_BUFF_60870;
    }

    if(num > 0)
    {
        //RefreshComFlag(COMM_STA_RECV);
        uart_buff->pt_out = (uart_buff->pt_out + num) & MASK_BUFF;
        // if(recv_buf->buff[pt_last] == 0x68) /*????????????????*/
        // {
        //     dp->recvFrameTimestamp = local_sys_sec;
        // }
#if (ENABLE_DEBUG_PROTOCAL_101S == 1)
        char prifex[64] = {0};
        OBJ_TIME t;
        getSysTime(&t);
        sprintf(prifex, ">>>> %02d:%02d:%02d.%03d \n", t.hour,t.min,t.sec,t.ms);
        char string[1024] = {0};
        hex_to_string(&(recv_buf->buff[pt_last]),num,string,1024);
        log_trace("%s%s",prifex,string);
#endif
        // printHex(prifex, &recv_buf->buff[pt_last], num, 32);
        // printf_CharArray((char *)&(recv_buf->buff[pt_last]),num,0,dp->fd_uart);
    }
    return;
}

/**
 * @brief   ?????????????
 * @return  ????0???????????????????-1??????????????
 */
int frame_check(LINK_101S *dp, Uint8 messageLenMin)
{
    Uint16 frameLen;
    Uint16 pout = 0;
    RECV_BUFF_60870 *recvBuffer = &dp->buff_recv;

    Uint16 recvedLength = recvBuffer->pt_in - recvBuffer->pt_out;

    if(recvBuffer->buff[pout] == 0x10)
    {
        frameLen = messageLenMin;
        dp->recving_flag = 1;
    }
    else if((recvBuffer->buff[pout] == 0x68)&&
            (recvBuffer->buff[pout+1] == recvBuffer->buff[pout+2])&&
            (recvBuffer->buff[pout+3] == 0x68)&&
            (recvBuffer->buff[pout+1] >= 9))
    {
        frameLen = recvBuffer->buff[pout+1] + 6; //???????????  
        dp->recving_flag = 1;  
    }
    else
    {
        return 1;
    }
    if((frameLen > recvedLength))
    {
        TRACE_DEBUG("No complete frame received.");
        return -1;  
    }
    dp->elapse_ms = 0;
    dp->recving_flag = 0;
    return 0;
}

void update_GI_Data(APP_60870 *dp, QUEUE_ASDU_60870 *queue_asdu)
{
    int pt,len, pt_tmp, dnum,i, j;
    UINT32 cot, gin;
    UINT8 dval;
    OBJ_ASDU_60870 *asdu;
	pt  = queue_asdu->pt_out;

    // TRACE_DEBUG("CALL update_GI_Data, asduNum: %d", queue_asdu->pt_in - queue_asdu->pt_out);

    while(pt != queue_asdu->pt_in)
    {
        asdu = &(queue_asdu->asdu[pt]);
        pt_tmp = dp->str_asdu.pt_cot;
        len = dp->str_asdu.len_cot;
        cot = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);

        TRACE_DEBUG("cot: %d", cot & 0xff);
        if((cot & 0xff) == ASDU_COT_60870_M_INTROGEN)
        {
            //?????sq=0?????
            if((asdu->vsq & 0x80) != 0)break;

            dnum = asdu->vsq & 0x7f;
            TRACE_DEBUG("dnum: %d", dnum);
            if(dnum > 0)
            {
                TRACE_DEBUG("asdu->type: %d", asdu->type);  
                if(asdu->type == ASDU_TYPE_60870_SIQ_NO_STAMP)
                {
                    len= dp->str_asdu.len_msg_addr;
                    for( i = 0; i < dnum; i++)
                    {
                        pt_tmp = dp->str_asdu.pt_msg + (len+1) * i;//1????????
                        gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);
                        TRACE_DEBUG("num_soe_s: %d", dp->num_soe_s);
                        for(j = 0; j < dp->num_soe_s; j++)
                        {
                            TRACE_DEBUG("gin: %d  soe_s[j].gin: %d", gin, dp->soe_s[j].gin);
                            if(gin == dp->soe_s[j].gin)
                            {
                                //update val
                                TRACE_DEBUG("gi_soe_quality: %d", dp->soe_s[j].gi_soe_quality);
                                asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dp->soe_s[j].gi_soe_quality;
                                break;
                            }
                        }
                    }
                }
                else if(asdu->type == ASDU_TYPE_60870_DIQ_NO_STAMP)
                {
                   len= dp->str_asdu.len_msg_addr;
                   for( i = 0; i < dnum; i++)
                   {
                       pt_tmp = dp->str_asdu.pt_msg + (len+1) * i;//1????????
                       gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);
                       TRACE_DEBUG("num_soe_d: %d", dp->num_soe_d);
                       for(j = 0; j < dp->num_soe_d; j++)
                       {
                           if(gin == dp->soe_d[j].gin)
                           {
                               //update val
                               dval = dp->soe_d[j].gi_soe_quality;
                               TRACE_DEBUG("dval: %d", dval);
                               if(((dval & 0x7f) == APDU_DCO_OPEN) || ((dval & 0x7f) == APDU_DCO_CLOSE))
                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dval;
                               break;
                           }
                       }
                   }
                }
                else if(asdu->type == ASDU_TYPE_60870_MEASUER_FLOAT_VAL)
                {
                    len= dp->str_asdu.len_msg_addr;
                    for( i = 0; i < dnum; i++)
                    {
                        pt_tmp = dp->str_asdu.pt_msg + (len+5) * i;//1????????
                        gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);
                        for(j = 0; j < dp->num_chg_mx; j++)
                        {
                            if(gin == dp->mx_chg[j].gin)
                            {
                                //update val
                                asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dp->mx_chg[j].gi_mx_val.uc[0];
                                asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+1] = dp->mx_chg[j].gi_mx_val.uc[1];
                                asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+2] = dp->mx_chg[j].gi_mx_val.uc[2];
                                asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+3] = dp->mx_chg[j].gi_mx_val.uc[3];
                                asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+4] = dp->mx_chg[j].gi_soe_quality;
                                break;
                            }
                        }
                    }
                }
            }
        }
         pt = (pt + 1) % NUM_ASDU_IN_QUEUE_60870;
    }
}

/**
 * @brief   ??¡¦??????
 */
int dealProcess_LinkLayer_101S(LINK_101S *dp)
{
    char crc_cal,crc_recv,*buff = dp->buff_recv.buff;
    int pin,pout,len,i,len_addr,len_msg;
    OBJ_APDU_101 *p_apdu,apdu;
    OBJ_ASDU_60870 asdu;
    OBJ_FIX_APDU_101 apci,*p_fix;
    time_t T0;
    UINT8 flag_prm_valid = 1;       //???PRM???

    APP_60870 *pAppLayer = &g_MOD_PROTOCAL_101S[dp->fd_uart].layer_app; /*?????¨¾????*/

    //??????¡¦??????????????????????
    if(dp->len_addr == 1)
    {
        len_addr = 1;
        len_msg = 5;
    }
    else
    {
        len_addr = 2;
        len_msg = 6;
    }
    pout = 0;
    pin  = dp->buff_recv.pt_in;

    while((pin - pout) >= len_msg)
    {
        
        //??????????
        if(buff[pout] == 0x10)      //???? ???????5?????
        {
            //??????
            if(len_addr == 1)       //??¡¦???1?????
            {
                if(buff[pout+4] != 0x16)//???????
                {
                    pout ++;//????
                    TRACE_DEBUG("101S_%c short Frame tail error.\n",'A'+dp->fd_uart);
                    continue;
                }
                else if(buff[pout+3] != (buff[pout+1] + buff[pout+2]))//???sum
                {
                    pout ++;//????
                    TRACE_DEBUG("101S_%c short Frame crc error.recv=%02x cal=%02x\n",'A'+dp->fd_uart,buff[pout+3],(buff[pout+1] + buff[pout+2]));
                    continue;
                }
                else if(buff[pout+2] != dp->addr_device)//???????????????????
                {
                    pout += len_msg;//???????
                    TRACE_DEBUG("101S_%c short Frame aim error.addr=%02x\n",'A'+dp->fd_uart,buff[pout+2]);
                    continue;
                }
            }
            else
            {
                if(buff[pout+5] != 0x16)//???????
                {
                    pout ++;//????
                    TRACE_DEBUG("101S_%c short Frame tail error.\n",'A'+dp->fd_uart);
                    continue;
                }
                else if(buff[pout+4] != (buff[pout+1] + buff[pout+2] + buff[pout+3]))//???CRC
                {
                    pout ++;//????
                    TRACE_DEBUG("101S_%c short Frame crc error.recv=%02x cal=%02x\n",'A'+dp->fd_uart,buff[pout+4],(buff[pout+1] + buff[pout+2] + buff[pout+3]));
                    continue;
                }
                else if((buff[pout+2] + (buff[pout+3] << 8)) != dp->addr_device)//???????????????????
                {
                    pout += len_msg;//???????
                    TRACE_DEBUG("101S short Frame aim error.addr=%02x\n",buff[pout+2]);
                    continue;
                }
            }
            //?????????
            p_fix = (OBJ_FIX_APDU_101 *)&(buff[pout]);
            show_rx_fixed_frame(p_fix);

            if(dp->port_protocol == PROT_B101S) ///???101?????
            {
                //???????
#ifdef CTRL_DIR_REV_101
                if((p_fix->ctrl & LINK_CTRL_DIR) == 0x00)
#else
                if((p_fix->ctrl & LINK_CTRL_DIR) != 0x00)
#endif
                {
                    //?????????
                    pout += len_msg;//???????
                    TRACE_DEBUG("101S_%c short Frame did not came from master.\n",'A'+dp->fd_uart);
                    continue;
                }
            }


            if((p_fix->ctrl & LINK_CTRL_C_FCV) != 0)        //???fcv??????
            {
                // TRACE_DEBUG("fcb_recv: %d",dp->fcb_recv);
                if((p_fix->ctrl & LINK_CTRL_C_FCB) != dp->fcb_recv)
                {
                    dp->fcb_recv = p_fix->ctrl & LINK_CTRL_C_FCB;       /*???FCB*/
                    // makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_CONFIRM);
                    // sendOneApci_101S(dp,&apci);
                }
                else // ???????FCB??????
                {
                    TRACE_DEBUG("FCB not flipped, flag_no_data: %d",dp->flag_no_data);
                    // makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_BUSY,0);
                    // sendOneApci_101S(dp,&apci);
                    if(flag_prm_valid == 1) //???PRM?????????????
                    {
                        if(dp->flag_no_data != 1)
                        {
                            sendOneApdu_101S(dp, &dp->apdu_send);       /*???????????*/
                        }
                        else
                        {
                            sendOneApci_101S(dp,&dp->fix_apdu_send);    
                        }
                    }
                    dp->cnt_resend = 0;

                    //???FCB??????
                    #if (1)
                        dp->cnt_resend ++;
                        if(dp->cnt_resend > dp->max_resend)
                        {
                            TRACE_DEBUG("Thread 101S_%c resend overload = %d.\n",'A'+dp->fd_uart,dp->cnt_resend);
                            // clearLayerLinkState_101S(dp);
                            dp->cnt_resend = 0;
                        }
                       pout += len_msg;//???????
                       continue;
                    #endif
                    
                }
            }

            // TRACE_DEBUG("Thread 101S_%c: recv 0x10 frame. ctrl = 0x%02x\n",'A'+dp->fd_uart,p_fix->ctrl);

            dp->cnt_connect = getMonoSec();

            //?????????????????
            if((p_fix->ctrl & LINK_CTRL_PRM) != 0x00) // ?????
            {
                // TRACE_DEBUG("Request >> Link Layer Fun = %d", LINK_GET_FUN_CODE(p_fix->ctrl));
                flag_prm_valid = 1;

                switch(LINK_GET_FUN_CODE(p_fix->ctrl))
                {
                case FUN_CODE_C_RESTART:        //?????????(0)
                {
                    makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_CONFIRM,0);        //??????????
                    sendOneApci_101S(dp,&apci); //????
                    if(dp->port_protocol == PROT_B101S) //???101
                    {
                        if(dp->flag_connect == FLAG_VISITOR_CONNECTED)
                        {
                            if(dp->flag_init_double)
                            {
                                makeFixApdu_101S(dp,&apci,LINK_CTRL_PRM|FUN_CODE_C_CALL_LINK_STA,0);    //???????????????????
                                sendOneApci_101S(dp,&apci);
                            }
                            else
                            {
                                dp->fcb_recv = 0;
                                dp->fcb_send = 0;
                                dp->flag_connect = FLAG_VISITOR_ACTIVATED;
                                dp->flag_wait_ack = 0x55;
                                dp->cnt_resend = 0;
                                dp->queue_asdu.pt_out = dp->queue_asdu.pt_in;
                            }
                        }
                    }
                    else    //?????101
                    {
                        dp->fcb_recv = 0;
                        dp->fcb_send = 0;
                        dp->flag_connect = FLAG_VISITOR_ACTIVATED;  /*???¨¹?????*/
                        dp->flag_wait_ack = 0x55;
                        dp->cnt_resend = 0;
                       // dp->queue_asdu.pt_out = dp->queue_asdu.pt_in;
                    }
                    break;
                }
                // case FUN_CODE_C_TEST_LINK:      //??¡¦????(2)
                // {
                //     makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_CONFIRM,0);    //???????????
                //     sendOneApci_101S(dp,&apci);
                //     break;
                // }
                case FUN_CODE_C_CALL_REQ:       //??????????????(8)
                case FUN_CODE_C_CALL_LINK_STA:  //?????¡¦??(9)
                {
                    makeFixApdu_101S(dp,&apci,FUN_CODE_M_RESP_LINK_STA,0);  //?????¡¦??
                    sendOneApci_101S(dp,&apci);
                    if(dp->port_protocol == PROT_B101S)
                    {
                        dp->flag_connect = FLAG_VISITOR_CONNECTED;
                    }
                    else
                    {
                        dp->flag_connect = FLAG_VISITOR_ACTIVATED;
                    }
                    dp->flag_wait_ack = 0x55;
                    break;
                }
                case FUN_CODE_C_CALL_DATA1:     //?????????????(10)
                {
                    if(dp->port_protocol == PROT_B101S)
                    {
                        break;
                    }
                    
                    //?????????????????
                    if(pAppLayer->GI_revocation == 1)
                    {
                        /*??????????????????????????????????????????*/
                        UINT8 validASDUCount = 0;
                        // int pt_out = dp->queue_asdu_r1.pt_out;
                        while (dp->queue_asdu_r1.pt_in != dp->queue_asdu_r1.pt_out)
                        {
                            OBJ_ASDU_60870 *pAsdu = &dp->queue_asdu_r1.asdu[dp->queue_asdu_r1.pt_out];
                            UINT8 pt = pAppLayer->str_asdu.pt_cot;
                            UINT8 cot = pAsdu->val[pt];
                            // TRACE_DEBUG("COT: %d", cot);
                            // if((cot == 0x14) || (cot == 0x0a))
                            // {
                            //     pAsdu->reserved = 0x44; //???????
                            // }
                            // else    
                            // {
                            //     validASDUCount++;
                            // }
                            // pt_out = (pt_out + 1) % NUM_ASDU_IN_QUEUE_60870;
                            if((cot != 0x14) && (cot != 0x0a)) break;
                            dp->queue_asdu_r1.pt_out = (dp->queue_asdu_r1.pt_out + 1) % NUM_ASDU_IN_QUEUE_60870;
                        }
                        // if (validASDUCount == 0)
                        // {
                        //     TRACE_DEBUG("validASDUCount = %d", validASDUCount);
                        //     dp->queue_asdu_r1.pt_out = dp->queue_asdu_r1.pt_in;
                        // }
                        pAppLayer->GI_revocation = 0;
                    }

                    /*??????????????????????*/
                    if((pAppLayer->st_changer == 1))
                    {
                        TRACE_DEBUG("update_GI_Data");
                        update_GI_Data(pAppLayer, &dp->queue_asdu_r1);
                        pAppLayer->st_changer = 0;
                    }

                    // TRACE_EXCEPTION_PRINT("queue_asdu_r1.pt_in[%d] queue_asdu_r1.pt_out[%d]", dp->queue_asdu_r1.pt_in, dp->queue_asdu_r1.pt_out);
                    if(dp->queue_asdu_r1.pt_in == dp->queue_asdu_r1.pt_out)     //????=??? ?????????????????????
                    {
                        makeFixApdu_101S(dp,&apci,FUN_CODE_M_RESP_NO_DATA,0);       //?????????????
                        sendOneApci_101S(dp,&apci);
                        dp->flag_no_data = 1;
                    }
                    else
                    {
                        dp->flag_no_data = 0;
                        // UINT8 CNT = 10;
                        // do
                        // {
                            pullAsduFromRecvQueue_60870(&asdu,&(dp->queue_asdu_r1));    //??????????       
                        //     if(asdu.reserved != 0x44)
                        //     {
                                makeFlexApdu_101S(dp,&apdu,&asdu);  //?????????????
                                sendOneApdu_101S(dp,&apdu);
                        //         break;
                        //     } 
                        //     TRACE_DEBUG("reserved = 0x44");   
                        //     CNT--; 
                        // } while (CNT > 0);    
                    }
                    break;
                }
                case FUN_CODE_C_CALL_DATA2: //??????????????(11)
                {
                    if(dp->port_protocol == PROT_B101S)
                    {
                        break;
                    }
                    
                    //?????????????????
                    if(pAppLayer->GI_revocation == 1)
                    {
                        /*??????????????????????????????????????????*/
                        // UINT8 validASDUCount = 0;
                        // int pt_out = dp->queue_asdu_r1.pt_out;
                        while (dp->queue_asdu_r1.pt_in != dp->queue_asdu_r1.pt_out)
                        {
                            OBJ_ASDU_60870 *pAsdu = &dp->queue_asdu_r1.asdu[dp->queue_asdu_r1.pt_out];
                            UINT8 pt = pAppLayer->str_asdu.pt_cot;
                            UINT8 cot = pAsdu->val[pt];
                            TRACE_DEBUG("COT: %d", cot);
                            // if((cot == 0x14) || (cot == 0x0a))
                            // {
                            //     pAsdu->reserved = 0x44; //???????
                            // }
                            // else
                            // {
                            //     validASDUCount++;
                            // }
                            // pt_out = (pt_out + 1) % NUM_ASDU_IN_QUEUE_60870;
                            if((cot != 0x14) && (cot != 0x0a)) break;
                            dp->queue_asdu_r1.pt_out = (dp->queue_asdu_r1.pt_out + 1) % NUM_ASDU_IN_QUEUE_60870;
                        }
                        // if (validASDUCount == 0)
                        // {
                        //     TRACE_DEBUG("validASDUCount = %d", validASDUCount);
                        //     dp->queue_asdu_r1.pt_out = dp->queue_asdu_r1.pt_in;
                        // }
                        pAppLayer->GI_revocation = 0;
                    }

                    /*??????????????????????*/
                    if((pAppLayer->st_changer == 1))
                    {
                        TRACE_DEBUG("update_GI_Data");
                        update_GI_Data(pAppLayer, &dp->queue_asdu_r1);
                        pAppLayer->st_changer = 0;
                    }

                    // TRACE_EXCEPTION_PRINT("queue_asdu_r2.pt_in[%d] queue_asdu_r2.pt_out[%d]", dp->queue_asdu_r2.pt_in, dp->queue_asdu_r2.pt_out);
                    if(dp->queue_asdu_r2.pt_in == dp->queue_asdu_r2.pt_out) /*?????????????*/
                    {
                        //????????????????????????????????????????????
                        if(dp->queue_asdu_r1.pt_in == dp->queue_asdu_r1.pt_out)
                        {
                            makeFixApdu_101S(dp,&apci,FUN_CODE_M_RESP_NO_DATA,0);   //?????????????
                            sendOneApci_101S(dp,&apci);
                            dp->flag_no_data = 1;
                        }
                        else
                        {
                            TRACE_DEBUG("send class1 data");
                            dp->flag_no_data = 0;
                            // Uint8 CNT = 10;
                            // do
                            // {
                                pullAsduFromRecvQueue_60870(&asdu,&(dp->queue_asdu_r1));    //??????????????
                                // if(asdu.reserved != 0x44)
                                // {
                                    makeFlexApdu_101S(dp,&apdu,&asdu);
                                    sendOneApdu_101S(dp,&apdu);
                            //         break;
                            //     }
                            //     TRACE_DEBUG("reserved = 0x44");  
                            //     CNT--;  
                            // } while (CNT > 0);
                        }
                    }
                    else
                    {
                        TRACE_DEBUG("send class2 data");
                        dp->flag_no_data = 0;
                        // UINT8 CNT = 5;
                        // do
                        // {
                            pullAsduFromRecvQueue_60870(&asdu,&(dp->queue_asdu_r2));        //??????????????
                        //     if(asdu.reserved != 0x44)
                        //     {
                                makeFlexApdu_101S(dp,&apdu,&asdu);
                                sendOneApdu_101S(dp,&apdu);
                        //         break;
                        //     }
                        //     TRACE_DEBUG("reserved = 0x44");    
                        // } while (CNT > 0);
                    }
                    break;
                }
                // case 0x04:      //??????0x04,?????
                // {
                //     pout += len_msg;
                //     continue;
                // }
                default:
                {
                    TRACE_DEBUG("UNKNOWN Link Layer Fun = %d", LINK_GET_FUN_CODE(p_fix->ctrl));
                    makeFixApdu_101S(dp, &apci, FUNC_CODE_M_NO_LINK_SRV, 0);    /*??????¡¦??????*/
                    sendOneApci_101S(dp,&apci);
                    break;
                }
                }
                pout += len_msg;
                continue;
            }
            else //?????????????101????????
            {
                flag_prm_valid = 0;
                // TRACE_DEBUG("Respons >>  Link Layer Fun = %d", LINK_GET_FUN_CODE(p_fix->ctrl));

                // switch(LINK_GET_FUN_CODE(p_fix->ctrl))
                // {
                // case FUN_CODE_M_CON_CONFIRM:        //????(0)
                // {
                //     dp->flag_wait_ack = 0x55;

                //     if(dp->port_protocol == PROT_B101S && dp->flag_connect == FLAG_VISITOR_CONNECTED && dp->flag_init_double == 1)
                //     {
                //         dp->fcb_recv = 0;
                //         dp->fcb_send = 0;
                //         dp->flag_connect = FLAG_VISITOR_ACTIVATED;
                //         dp->flag_wait_ack = 0x55;
                //         dp->cnt_resend = 0;
                //         dp->queue_asdu.pt_out = dp->queue_asdu.pt_in;
                //         //g_MOD_PROTOCAL_101S[dp->fd_uart].layer_link.flag_connect = FLAG_VISITOR_ACTIVATED;
                //         TRACE_DEBUG("set 101S %d flag_connect  = %d\n",dp->fd_uart,dp->flag_connect);
                //     }
                //     break;
                // }
                // case FUN_CODE_M_RESP_LINK_STA:  //????????
                // {
                //     if(dp->port_protocol == PROT_B101S && dp->flag_connect == FLAG_VISITOR_CONNECTED && dp->flag_init_double == 1)
                //     {
                //         makeFixApdu_101S(dp,&apci,LINK_CTRL_PRM|FUN_CODE_C_RESTART,0);  //?????????
                //         sendOneApci_101S(dp,&apci);
                //     }
                //     break;
                // }
                // default:
                //     break;
                // }
                pout += len_msg;
                continue;
            }
        }
        else if((buff[pout] == 0x68)&&(buff[pout+1] == buff[pout+2])&&(buff[pout+3] == 0x68)&&(buff[pout+1] >= 9)) //???? ????????9+6=15?????
        {
            // TRACE_DEBUG("parse variable frame (0x68)");
            len = buff[pout+1] + 6;     /*??????????? (???????? + ???6???)*/

            if(len > (pin-pout))
            {
                // if(T0 == 0)
                // {
                //     T0 = local_sys_sec;
                // }
                // TRACE_DEBUG("wait len, local_sys_sec: %d, T0: %d, serial_wait: %d",local_sys_sec,T0,dp->serial_wait);
                // if((local_sys_sec - T0) >= dp->serial_wait)
                // {
                //     pout += len;//???????
                //     TRACE_DEBUG("wait len timeout");
                //     T0 = 0;
                //     continue;
                // }
                break;
            }
            
            //?????
            if(buff[pout + len - 1] != 0x16)
            {
                pout++;//???????
                // pout += (pin-pout);
                TRACE_DEBUG("end frame fail");
                // T0 = 0;
                continue;
            }
            //???????
            crc_recv = buff[pout + len - 2];
            crc_cal  = getCheckSum((UINT8 *)&(buff[pout+4]),buff[pout+1]);
            if(crc_cal != crc_recv)
            {
                pout += len;//???????
                TRACE_DEBUG("sum varity fail");
                continue;
            }
            //?????????
            p_apdu = (OBJ_APDU_101 *)&(buff[pout]);
            show_rx_var_frame(p_apdu);

            if((p_apdu->apci.ctrl & LINK_CTRL_C_FCV) != 0)        //???fcv??????
            {
                TRACE_DEBUG("fcb_recv: %d",dp->fcb_recv);
                if((p_apdu->apci.ctrl & LINK_CTRL_C_FCB) != dp->fcb_recv)
                {
                    dp->fcb_recv = p_apdu->apci.ctrl & LINK_CTRL_C_FCB;       /*???FCB*/
                    // makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_CONFIRM);
                    // sendOneApci_101S(dp,&apci);
                }
                else // ???????FCB??????
                {
                    TRACE_DEBUG("FCB not flipped, flag_no_data: %d",dp->flag_no_data);
                    // makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_BUSY,0);
                    // sendOneApci_101S(dp,&apci);
                    if(flag_prm_valid == 1)
                    {
                        if(dp->flag_no_data != 1)
                        {
                            sendOneApdu_101S(dp, &dp->apdu_send);       /*???????????*/
                        }
                        else
                        {
                            sendOneApci_101S(dp,&dp->fix_apdu_send);    
                        }
                    }

                    dp->cnt_resend = 0;

                    //???FCB??????
                    #if (1)
                        dp->cnt_resend ++;
                        if(dp->cnt_resend > dp->max_resend)
                        {
                            TRACE_DEBUG("Thread 101S_%c resend overload = %d.\n",'A'+dp->fd_uart,dp->cnt_resend);
                            // clearLayerLinkState_101S(dp);
                            dp->cnt_resend = 0;
                        }
                       pout += len;//???????
                       continue;
                    #endif
                }
            }

            //???????????????????
            if(len_addr == 1)
            {
                if(p_apdu->apci.addr[0] != dp->addr_device)
                {
                    pout += len;//???????
                    TRACE_DEBUG("101S long Frame aim error.addr=%02x\n",buff[pout+2]);
                    continue;
                }
            }
            else
            {
                if((p_apdu->apci.addr[0] + (p_apdu->apci.addr[1] << 8)) != dp->addr_device)
                {
                    pout += len;//???????
                    TRACE_DEBUG("101S long Frame aim error.addr=%02x\n",buff[pout+2]);
                    continue;
                }
            }
            //????apci??ctrl
            if(dp->port_protocol == PROT_B101S) ///???101?????
            {
#ifdef CTRL_DIR_REV_101
                if((p_apdu->apci.ctrl & LINK_CTRL_DIR) == 0x00)
#else
                if((p_apdu->apci.ctrl & LINK_CTRL_DIR) != 0x00)
#endif
                {
                    pout += len;//???????
                    TRACE_DEBUG("101S long Frame did not come from master");
                    // continue;
                }
            }

            if((p_apdu->apci.ctrl & LINK_CTRL_PRM) == 0x00) // ????????
            {
                pout += len;//???????
                continue;
            }

            //???????
            //???ASDU????
            if(len_addr == 1)
            {
                asdu.len = len - 8;
                memcpy(&(asdu.type),&(buff[pout+6]),asdu.len);
            }
            else
            {
                asdu.len = len - 9;
                memcpy(&(asdu.type),&(buff[pout+7]),asdu.len);
            }

            dp->cnt_connect = getMonoSec();

            if(LINK_GET_FUN_CODE(p_apdu->apci.ctrl) == FUN_CODE_C_SENDDATA)
            {
                if((p_apdu->apci.ctrl & LINK_CTRL_C_FCV) != 0)  //???????????????
                {
                    //  if((p_apdu->apci.ctrl & LINK_CTRL_C_FCB) != dp->fcb_recv)
                    //  {
                    dp->fcb_recv = p_apdu->apci.ctrl & LINK_CTRL_C_FCB; /*???fcb*/
                    apci.ctrl = 0;
                    if(dp->port_protocol == PROT_U101S)
                    {
                        TRACE_DEBUG("u101s recv asdu, ti = %d\n",asdu.type);
                        if( asdu.type == ASDU_TYPE_60870_CMD_SP || 
                            asdu.type == ASDU_TYPE_60870_CALL_ALL ||                 
                            asdu.type == ASDU_TYPE_60870_CMD_DP || 
                            asdu.type == ASDU_TYPE_60870_RESET_PROG || 
                            asdu.type == ASDU_TYPE_60870_READ_SET_GRP || 
                            asdu.type == ASDU_TYPE_60870_CHG_SET_GRP || 
                            asdu.type == ASDU_TYPE_60870_READ_SET || 
                            asdu.type == ASDU_TYPE_60870_WRITE_SET || 
                            asdu.type == ASDU_TYPE_60870_COUNTER_CALL || 
                            asdu.type == ASDU_TYPE_60870_TEST || 
                            asdu.type == ASDU_TYPE_60870_TIME_SYNC || 
                            asdu.type == ASDU_TYPE_60870_CMD_NORM || 
                            asdu.type == ASDU_TYPE_60870_CMD_FLOAT ||
                            asdu.type == S_KR_NA_1 ||
                            asdu.type == S_KS_NA_1 ||
                            asdu.type == S_KC_NA_1 ||
                            asdu.type == S_CH_NA_1 ||
                            asdu.type == S_RP_NA_1 ||
                            asdu.type == S_AR_NA_1
                            )
                        {
                            //apci.ctrl = LPCI_ACD_S(apci.ctrl);  //???????????????
                            TRACE_DEBUG("set ctrl to %02x\n",apci.ctrl);
                        }
                    }
                    makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_CONFIRM | apci.ctrl, 1);
                    sendOneApci_101S(dp,&apci);
                    //}
                    /*
                    else // ???????FCB??????
                    {
                        makeFixApdu_101S(dp,&apci,FUN_CODE_M_CON_BUSY,0);
                        sendOneApci_101S(dp,&apci);
                        dp->cnt_resend = 0;
                        pout += len;//???????
                        continue;
                    }
                    */
                }
            }
            else
            {
                pout += len;//???????
                continue;
            }

//            if(dp->flag_wait_ack == 0xaa)
//            {
//                pout += len;//???????
//                TRACE_DEBUG("101S has not recv confirm long Frame, so do not parse new long frame.\n");
//                continue;
//            }

            TRACE_DEBUG("Thread 101S_%c: recv 0x68 frame. ctrl = 0x%02x,\tTI = %d,\tCOT = 0x%02x,\tlen = %d\n",'A'+dp->fd_uart,p_apdu->apci.ctrl,asdu.type,asdu.val[0],asdu.len);
            // TRACE_DEBUG("ASDU:");
            // if(asdu.len > 0)
            // {
            //     if(len_addr == 1)
            //     {
            //         for(i=0; i<asdu.len; i++)
            //         {
            //             TRACE_DEBUG("%02x ",buff[pout + 6 + i]);
            //         }
            //     }
            //     else
            //     {
            //         for(i=0; i<asdu.len; i++)
            //         {
            //             TRACE_DEBUG("%02x ",buff[pout + 7 + i]);
            //         }
            //     }

            // }
            // TRACE_DEBUG("\n");
            //??¡¦??ASDU??????¨¾????????
            pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
            pout += len;
        }
        else
        {
            pout++;
            continue;
        }
    }

    if(pout == 0)
    {
        return 0;
    }
    //????????????
    if(pout < pin)
    {
        memmove(&(buff[0]),&(buff[pout]),(pin-pout));
        dp->buff_recv.pt_in = pin - pout;
    }
    else
    {
        dp->buff_recv.pt_in = 0;
    }
    return 0;
}

/*?????¡¦??*/
void clearLayerLinkState_101S(LINK_101S *dp)
{
    dp->cnt_resend = 0;
    dp->flag_wait_ack = 0x55;
    dp->fcb_recv = 0;
    dp->fcb_send = 0;
    dp->cnt_connect = getMonoSec();
    dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
    dp->queue_asdu.pt_in = dp->queue_asdu.pt_out = 0;
}

//??¡¦?? ???????????
void sendProcess_LinkLayler_101S(LINK_101S *dp)
{
    //??????
    if(dp->port_protocol == PROT_B101S) ///???101
    {
        if(dp->flag_wait_ack == 0xaa)
        {
            if(getPassTimebyMono(dp->cnt_wait_ack) >= dp->dly_wait_ack) // ??????1s
            {
                // ???????
                dp->cnt_resend ++;
                if(dp->cnt_resend > dp->max_resend)
                {
                    TRACE_DEBUG("Thread 101S_%c resend overload = %d.\n",'A'+dp->fd_uart,dp->cnt_resend);
                    clearLayerLinkState_101S(dp);
                }
                else
                {
                    TRACE_DEBUG("Thread 101S_%c wait ack TIMEOUT t = %d,resend time = %d.\n",'A'+dp->fd_uart,dp->cnt_wait_ack,dp->cnt_resend);
                    sendOneApdu_101S(dp,&(dp->apdu_send));
                }
            }
        }
    }

    return;
}

/**
 * @brief   
 */
void * runLayerLink_101S(void *args)
{
    LINK_101S *dp = (LINK_101S *)args;

    TRACE_DEBUG("runLayerLink_101S Thread is running");

    //char buff[SIZE_RECV_BUFF_60870];
    //int ret;
    //UINT32 t_cnt = getMonoSec();

    //printThreadAlive(THREAD_PERIOD_PRINT,NULL,"Thread ModProtocal 101S Link");

    //??????
    // pthread_detach(pthread_self());

    ///?????
    clearLayerLinkState_101S(dp);

    while(1)
    {
        ///????????????????????
//        if(dp->enable_esam != 0)
//        {
//            ret = sendActiveBuff((UINT8 *)buff);
//            if(ret > 0)
//            {
//                ret = send_Uart(dp->fd_uart, buff, ret);
//                if(ret < 0)
//                {
//                    TRACE_DEBUG("Uart send apdu not all.error no = %d.\n",errno);
//                }
//            }
//        }
        recvProcess_LinkLayer_101S(dp);/*????????????????*/
        dealProcess_LinkLayer_101S(dp);/*??????¡¦??????*/
        // usleep(200000);
        ///????????
        sendProcess_LinkLayler_101S(dp);
        ///??????????
        if(dp->flag_connect != FLAG_VISITOR_DISCONNECTED)
        {
            flag_comm[dp->fd_uart] = 1;
            if(getPassTimebyMono(dp->cnt_connect) > SET_TIMEOUT_T1)
            {
                TRACE_DEBUG("B101S_%c link time out T1. Connect break out.\n",'A'+dp->fd_uart);
                // clearLayerLinkState_101S(dp);
            }
        }
        else
        {
            flag_comm[dp->fd_uart] = 0;
        }

        writeOutVarVal(&(flag_comm[dp->fd_uart]));

        usleep(100000);
        pthread_testcancel();

        //printThreadAlive(THREAD_PERIOD_PRINT,&t_cnt,"Thread ModProtocal 101S Link");
    }

    return NULL;
}
///??¡¦????????

///??¨¾??????
/**
 * @brief   ??¨¾????¡¦???????ASDU
 */
int getOneAsduFromLayerLink_101S(OBJ_ASDU_60870 *asdu,int idx)
{
    return pullAsduFromRecvQueue_60870(asdu,&(g_MOD_PROTOCAL_101S[idx].layer_link.queue_asdu));
}

//??¨¾? ???????ASDU
int setOneAsduToLayerLink_101S(OBJ_ASDU_60870 *asdu,int idx)
{
    LINK_101S *dp = &(g_MOD_PROTOCAL_101S[idx].layer_link);
    ssize_t ret;
    UINT32 cnt;
    //char buff_raw[SIZE_RECV_BUFF_60870];
    OBJ_APDU_101 apdu;

    if(dp->port_protocol == PROT_B101S) ///???101
    {
        makeFlexApdu_101S(dp,&apdu,asdu);
        ret = sendOneApdu_101S(dp,&(apdu));
        if(ret < 0)
        {
            TRACE_DEBUG("101S_%c send err. ret = %d.\n",'A'+dp->fd_uart,ret);
            dp->flag_wait_ack = 0x55;
            return -2;//???????
        }
        dp->cnt_resend = 0;
        //dp->flag_wait_ack = 0xaa;
        cnt = getMonoSec();
        do
        {
//        if(dp->flag_connect != FLAG_VISITOR_ACTIVATED)
//        {
//            return -1;
//        }
            if(dp->flag_wait_ack == 0x55)
            {
                if(dp->flag_connect != FLAG_VISITOR_ACTIVATED)
                {
                    TRACE_DEBUG("101S_%c send err. recv ack but connect = %d.\n",'A'+dp->fd_uart,dp->flag_connect);
                    return -1;
                }
                return 1;
            }
            usleep(100000);
        }
        while(getPassTimebyMono(cnt) < 60);

        TRACE_DEBUG("101S_%c send err. time out.\n",'A'+dp->fd_uart);
    }
    else ///?????101
    {
        dp->flag_wait_ack = 0x55;//dp->flag_wait_ack = 0xaa;
        dp->cnt_resend = 0;
        cnt = getMonoSec();
        ///????ASDU????????????????1???????2?????????
        //1??????
        TRACE_EXCEPTION_PRINT("asdu->priority[%d]", asdu->priority);
        if(asdu->priority == APDU_PRIORITY_CALL_ALL_INIT           
        || asdu->priority == APDU_PRIORITY_CALL_ALL
        || asdu->priority == APDU_PRIORITY_LINK
        || asdu->priority == APDU_PRIORITY_INIT_FINISHED
        || asdu->priority == APDU_PRIORITY_ST_CHG
        || asdu->priority == APDU_PRIORITY_EVENT_FAULT
        || asdu->priority == APDU_PRIORITY_REMOTE_CTRL
        || asdu->priority == APDU_PRIORITY_TIME_SYNC
        || asdu->priority == APDU_PRIORITY_SA_PROC)
        {
            pushAsduToSendQueue_60870(asdu,&(dp->queue_asdu_r1));
        }
        else //2??????
        {
            pushAsduToSendQueue_60870(asdu,&(dp->queue_asdu_r2));
        }
        ///??????
        do
        {
            if(dp->flag_wait_ack == 0x55)
            {
                if(dp->flag_connect != FLAG_VISITOR_ACTIVATED)
                {
                    TRACE_DEBUG("101S_%c send err. recv ack but connect = %d.\n",'A'+dp->fd_uart,dp->flag_connect);
                    return -1;
                }
                return 1;
            }
            usleep(100000);
        }
        while(getPassTimebyMono(cnt) < 60);


        // clearLayerLinkState_101S(dp);
        TRACE_DEBUG("101S_%c send err. time out.\n",'A'+dp->fd_uart);
    }

    return 0;
}
//??¨¾? ????????
UINT8 getFlagConnect_101S(int idx)
{
    return g_MOD_PROTOCAL_101S[idx].layer_link.flag_connect;
}

VOID setFlagConnect_101S(UINT8 flag_connect,int idx)
{
    g_MOD_PROTOCAL_101S[idx].layer_link.flag_connect = flag_connect;
}

//????
void * runLayerApp_101S(void *args)
{
    APP_60870 *dp = (APP_60870 *)args;

    TRACE_DEBUG("runLayerApp_101S Thread is running");

    //int ret;
    //printThreadAlive(THREAD_PERIOD_PRINT,NULL,"Thread ModProtocal 101S App");
    while(1)
    {
        runLayerApp_60870(dp);
        usleep(100000);
        pthread_testcancel();
    }
    return NULL;
}


#if 0
void CS101_protocolLinkLayer(void *args)
{
    LINK_101S *dp = (LINK_101S *)args;

    TRACE_DEBUG("CS101_protocolLinkLayer is running");
    clearLayerLinkState_101S(dp);   //???cs101??¡¦??

    while (1)
    {
        //????????
        recvProcess_LinkLayer_101S(dp); //???????????????????????
        
        dealProcess_LinkLayer_101S(dp); //??????¡¦??????
        // usleep(100000);
        ///????????
        sendProcess_LinkLayler_101S(dp);
        
        /*?????????*/
        if(dp->flag_connect != FLAG_VISITOR_DISCONNECTED)
        {
            flag_comm[dp->fd_uart] = 1;
            if(getPassTimebyMono(dp->cnt_connect) > SET_TIMEOUT_T1)
            {
                TRACE_DEBUG("U101S_%c link time out T1. Connect break out.\n",'A'+dp->fd_uart);
                clearLayerLinkState_101S(dp);
            }
        }
        else
        {
            flag_comm[dp->fd_uart] = 0;
        }

        writeOutVarVal(&(flag_comm[dp->fd_uart]));
        usleep(100000);
        pthread_testcancel();
    }
    return NULL;
}


void* CS101_protocolAppLayer(void *args)
{
    APP_60870 *lp = (APP_60870 *)args;
    TRACE_DEBUG("CS101_protocolAppLayer startup");

    while (1)
    {
        runLayerApp_60870(lp);
        usleep(100000);
        pthread_testcancel();
    }
    return NULL;
}

#endif



/**
 * @brief   ?????101???????
 */
void * runProtocal_101S(void *args)
{
    LINK_101S *dp = &(((MOD_PROTOCAL_101S *)args)->layer_link); /*??¡¦?????*/
    APP_60870 *lp = &(((MOD_PROTOCAL_101S *)args)->layer_app);  /*??¨¾????*/

    clearLayerLinkState_101S(dp);   //???cs101??¡¦??
    Uint16 cnt = 0;

    //sleep(5);
    TRACE_DEBUG("usClockSyncInterval: %d",lp->p_data->usClockSyncInterval);

    while(1)
    {
        //????????????
        // cnt++;
        // if(cnt >= 60)
        // {
        //     TRACE_DEBUG("runProtocal_101S local_sys_sec = %d, ulClockSyncTimestamp = %d, usClockSyncInterval = %d, ucClockSyncExpired = %d", local_sys_sec, lp->p_data->ulClockSyncTimestamp, lp->p_data->usClockSyncInterval, lp->p_data->ucClockSyncExpired);
        //     cnt = 0;
        // }
        if((local_sys_sec > (lp->p_data->ulClockSyncTimestamp + lp->p_data->usClockSyncInterval)) && (lp->p_data->ucClockSyncExpired != 1))
        {
            TRACE_DEBUG("+++ ClockSyncExpired");
            lp->p_data->ucClockSyncExpired = 1;
        }
        //????????
        // pthread_mutex_lock(&uart_lock);
        recvProcess_LinkLayer_101S(dp); //???????????????????????
        // pthread_mutex_unlock(&uart_lock);

        if(dealProcess_LinkLayer_101S(dp) != 0) continue;   //??????¡¦??????

        // usleep(100000);
        ///????????
        sendProcess_LinkLayler_101S(dp);
        
        /*?????????*/
        if(dp->flag_connect != FLAG_VISITOR_DISCONNECTED)
        {
            flag_comm[dp->fd_uart] = 1;
            if(getPassTimebyMono(dp->cnt_connect) > SET_TIMEOUT_T1)
            {
                // TRACE_DEBUG("U101S_%c link time out T1. Connect break out.\n",'A'+dp->fd_uart);
                SecurityEX_connEvent(lp->security_ex);
                // dp->cnt_connect = getMonoSec();    //TEST
                // clearLayerLinkState_101S(dp);
            }
        }
        else
        {
            flag_comm[dp->fd_uart] = 0;
        }

        writeOutVarVal(&(flag_comm[dp->fd_uart]));
        ///??????¨¾?
        runLayerApp_60870(lp);
        usleep(50000);
        pthread_testcancel();
    }

    return NULL;
}


///??¨¾???????


///?????????
MOD_PROTOCAL_101S * newModProtocal_101S(MOD_PROTOCAL_101S *dp,Component *Parent,const char *Name,int idx)
{
    dp->type_name = "IecB101S";
    dp->parent = Parent;
    dp->name = Name;
    dp->InitComponent = initModProtocal_101S;

    defineComponent((Component*)dp);

    defineParameter((Component*)dp, (void*)&(dp->layer_link.addr_device),"addr_device type=lu min=0 max=4294967295 default=1");

    defineParameter((Component*)dp, (void*)&(dp->layer_link.CAA),"caa_device type=lu min=0 max=4294967295 default=1");

    defineParameter((Component*)dp, (void*)&(dp->layer_link.max_resend),"max_resend type=lu min=0 max=4294967295 default=3");
    defineParameter((Component*)dp, (void*)&(dp->layer_link.dly_wait_ack),"dly_wait_ack type=lu min=0 max=4294967295 default=5");
    defineParameter((Component*)dp, (void*)&(dp->layer_link.len_addr),"len_addr type=cu min=1 max=2 default=1");

    defineParameter((Component*)dp, (void*)&(dp->layer_link.flag_init_double),"flag_init_double type=cu min=0 max=1 default=0");
    defineParameter((Component*)dp, (void*)&(dp->layer_link.port_protocol),"port_protocol type=sl default=IEC103 option=1  list=IEC103 MODBUS DNP DLT645 balance_101 unbalanced_101 res3 res4 res5 res6");

    //defineSignalOut((Component*)dp, (void*)&(dp->layer_link.flag_connect),"flag_connect type=cu");

    defineParameter((Component*)dp, (void*)&(dp->layer_app.str_asdu.len_cot),"len_cot type=l min=0 max=4294967295 default=2");
    defineParameter((Component*)dp, (void*)&(dp->layer_app.str_asdu.len_com_addr),"len_com_addr type=l min=0 max=4294967295 default=2");
    defineParameter((Component*)dp, (void*)&(dp->layer_app.str_asdu.len_msg_addr),"len_msg_addr type=l min=0 max=4294967295 default=2");
    defineParameter((Component*)dp, (void*)&(dp->layer_link.serial_wait),"serial_wait type=cu min=0 max=255 option=1 default=3 unit=s");

    

    defineSignalOut((Component*)dp, (void*)&(flag_comm[idx]),"flag_comm type=b");

    // /*IEC62351-5???????????*/

    TRACE_EXCEPTION_PRINT("enable_security_ex = %d", dp->p_data->enable_security_ex);
    if (1)       //dp->p_data->enable_security_ex == 1
    {
        TRACE_EXCEPTION_PRINT("Enable Security Extension");
        dp->layer_app.security_ex = security_new(&dp->layer_app);
        if(NULL == dp->layer_app.security_ex)
        {
            TRACE_EXCEPTION_PRINT("new security_ex fail");
        }
        else
        {
            TRACE_EXCEPTION_PRINT("new security_ex success");
        }
        // Security_SetUpdataKey(dp->security_ex, dp->p_data->newUpdateKey, dp->p_data->KWA_algo);
        // log_trace("KWA_algo = %d", dp->p_data->KWA_algo);
        // SecurityEX_readUpdatekey(dp->layer_app.security_ex, "./updatekey", dp->p_data->KWA_algo);
        // SecurityEX_set_asdu_header_parameter(dp->layer_app.str_asdu.len_cot, dp->layer_app.str_asdu.len_com_addr);  
    }

    return dp;
}
//?????
int initModProtocal_101S(MOD_PROTOCAL_101S *dp,int idx)
{
    dp->p_data = &g_MOD_DATAMANAGE_60870;

    pthread_mutex_init(&uart_lock, NULL);

    dp->layer_link.fd_uart = E_UART_01+idx; /*????????*/
    TRACE_DEBUG("B101S_%c prot = %d, uart = %d dev_addr=%d max_resend=%d dly_wait_ack=%d\n",'A'+idx,dp->layer_link.port_protocol,dp->layer_link.fd_uart,dp->layer_link.addr_device,dp->layer_link.max_resend,dp->layer_link.dly_wait_ack);//esam_en=%d dp->layer_link.enable_esam,

    dp->layer_app.str_asdu.pt_cot = 0;  /*?????????ASDU???????*/
    dp->layer_app.str_asdu.pt_com_addr = dp->layer_app.str_asdu.pt_cot + dp->layer_app.str_asdu.len_cot;    /*?????????ASDU???????*/
    dp->layer_app.str_asdu.pt_msg = dp->layer_app.str_asdu.pt_com_addr + dp->layer_app.str_asdu.len_com_addr;   /*??????????ASDU??????? */
    initLayerApp_60870(&(dp->layer_app),dp->layer_link.CAA,&(dp->layer_app.str_asdu),getOneAsduFromLayerLink_101S,setOneAsduToLayerLink_101S,getFlagConnect_101S,idx);
    TRACE_DEBUG("B101S_%c uart = %d len_link_addr = %d len_cot = %d len_com_addr = %d len_msg_addr = %d\n",'A'+idx,dp->layer_link.fd_uart,dp->layer_link.len_addr,dp->layer_app.str_asdu.len_cot,dp->layer_app.str_asdu.len_com_addr,dp->layer_app.str_asdu.len_msg_addr);

    /*?????¡¦??*/
    clearLayerLinkState_101S(&(dp->layer_link));

    TRACE_DEBUG("dp->layer_link.port_protocol = %d", dp->layer_link.port_protocol);

    if(dp->layer_link.port_protocol == PROT_B101S)  //???101
    {
        if(newThread(0,41,runLayerLink_101S,&(dp->layer_link)))
        {
            TRACE_DEBUG("runLayerLink_101S_%c newThread failed\n",'A'+idx);
            return -1;
        }
        if(newThread(0,51,runLayerApp_101S,&(dp->layer_app)))
        {
            TRACE_DEBUG("runLayerApp_101S_%c newThread failed\n",'A'+idx);
            return -1;
        }
    }
    else if(dp->layer_link.port_protocol == PROT_U101S)  //?????101
    {   
        if(newThread(0,30,runProtocal_101S,dp)) /*?????????101??????*/
        {
            TRACE_DEBUG("runProtocal_101S_%c newThread failed\n",'A'+idx);
            return -1;
        }
        else
        {
            TRACE_DEBUG("runProtocal_101S_%c newThread Success\n",'A'+idx);
        }
    }
    else
    {
        TRACE_DEBUG("uart_%c is not for 101S\n",'A'+ E_UART_01+idx);
        return 0;
    }

    return 0;
}

///??????????
