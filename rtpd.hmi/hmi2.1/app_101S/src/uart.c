/**********************************************************************
* FileName:                    uart.c
*
* Hardware:                    NR1101-3
*
* Description:                 ������·��
*
* Author:                      Fengyadong, Nari-Relays
*
* History:                     07.9.20
*
* Version:                     2.0
*
* Rev History:
*       <Author>        <Data>        <Version>        <Description>
*     ZhangHongbo      2006/11/11       2.00             Created
*     ZhouJin          2013/04/10                        modbus��103�ֿ�
**********************************************************************/

#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <termios.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <errno.h>
#include <pthread.h>

#include "uapcslave.h"
#include "TypeDefine.h"
#include "FuncNorm.h"
#include "FuncClock.h"
#include "uart.h"
#include "print_hex.h"
//#include "appModbusMaster.h"

#define  IOCTL_UART_SET            0x6503

//UINT32 local_sys_sec,local_sys_sec_gs,pri_cnt;
UART_DEV g_UART_DEV;
UART uart[NUM_UART];
int fd_uart_max = 0;
char g_recv_buff_tmp[MAX_BUFF_NUM];

typedef struct
{
    Uint32 baud_rate;
    Uint32 parity;   	  // 0:no parity, 1:odd parity, 2:even parity
} RS485_SET_ARG;

const char g_uart_dev_name[NUM_UART][32] =
{
    "/dev/rs485_1",
    "/dev/rs485_2"
};

int openUart(char *dev_name)
{
    int fd;

    fd = open(dev_name,  O_RDWR);// | O_NOCTTY | O_NDELAY);
    if(fd < 0)
    {
        perror("Uart open failed!\n");
        return -1;
    }
//
//    //�ָ�����Ϊ����״̬
//    if(fcntl(fd,F_SETFL,0) < 0)
//    {
//        perror("fcntl F_SETFL\n");
//    }
//
//    //�����Ƿ�Ϊ�ն��豸
//    if(isatty(STDIN_FILENO) == 0)
//    {
//        perror("standart input is not a terminal device\n");
//    }

    printf("dev %s :  fd %d\n",dev_name,fd);
    return fd;
}


int configUart(int fd,int baud_rate,int data_bits,char parity,int stop_bits)
{
    RS485_SET_ARG arg;
    Uint16 baud;
    printf("baud_rate[%d] data_bits[%d] parity[%d] stop_bits[%d] \n", baud_rate, data_bits, parity, stop_bits);
    switch (baud_rate)
    {
    case 0: baud = 4800; break;
    case 1: baud = 9600; break;
    case 2: baud = 19200; break;
    case 3: baud = 38400; break;
    case 4: baud = 57600; break;
    case 5: baud = 115200; break;
    default:
        break;
    }

    arg.baud_rate = baud;
    arg.parity = parity;
    if(ioctl(fd, IOCTL_UART_SET, &arg) < 0)
    {
        perror("Uart ioctl error:");
        return -1;
    }
#if 0
    struct termios new_cfg,old_cfg;
    int speed;
    int p_fd = fd,p_BaudRate = baud_rate,p_DataBits = data_bits,p_StopBits = stop_bits;
    char p_Parity = parity;

    //���沢�������д��ڲ������ã�������ںŵȲ�����������ӡ������Ϣ
    if(tcgetattr(fd,&old_cfg) != 0)
    {
        perror("tcgetattr\n");
        return -1;
    }
    //
    new_cfg = old_cfg;
    //���� �������� �� ����ʹ��
    new_cfg.c_cflag |= CLOCAL | CREAD;
    //����Ϊԭʼģʽ            ����������ģʽ���淶ģʽ/�ǹ淶ģʽ/ԭʼģʽ
    cfmakeraw(&new_cfg);
    //���ò�����
    switch(baud_rate)
    {
    case 300:
        speed = B300;
        break;
    case 1200:
        speed = B1200;
        break;
    case 2400:
        speed = B2400;
        break;
    case 4800:
        speed = B4800;
        break;
    case 9600:
        speed = B9600;
        break;
    case 19200:
        speed = B19200;
        break;
    case 38400:
        speed = B38400;
        break;
    case 57600:
        speed = B57600;
        break;
    default:
    case 115200:
        speed = B115200;
        p_BaudRate = 115200;
        break;
    }
    cfsetispeed(&new_cfg,speed);
    cfsetospeed(&new_cfg,speed);
    //����ֹͣλ
    new_cfg.c_cflag &= ~CSIZE;//����������־
    switch (data_bits) /*��������λ��*/
    {
    case 7:
        new_cfg.c_cflag |= CS7;
        break;
    default:
    case 8:
        new_cfg.c_cflag |= CS8;
        p_DataBits = 8;
        break;
    }
    //������żУ��λ��֧��N����У�飩��O����У�飩��E��żУ�飩��S����У�飩��
    //printf("parity2 = %c\n",p_Parity);
    switch (p_Parity)
    {
    default:
    //case 'n':
    //case 'N':
    case 0:
        new_cfg.c_cflag &= ~PARENB;   /* Clear parity enable */
        new_cfg.c_iflag &= ~INPCK;     /* Enable parity checking */
        break;
    //case 'o':
    //case 'O':
    case 1:
        new_cfg.c_cflag |= (PARODD | PARENB); /* ����Ϊ��Ч��*/
        new_cfg.c_iflag |= INPCK;             /* Disnable parity checking */
        break;
    //case 'e':
    //case 'E':
    case 2:
        new_cfg.c_cflag |= PARENB;     /* Enable parity */
        new_cfg.c_cflag &= ~PARODD;   /* ת��ΪżЧ��*/
        new_cfg.c_iflag |= INPCK;       /* Disnable parity checking */
        break;
    //case 'S':
    //case 's':  /*as no parity*/
    case 3:
        new_cfg.c_cflag &= ~PARENB;
        new_cfg.c_cflag &= ~CSTOPB;
        break;
    }
    //����ֹͣλ
    switch(stop_bits)
    {
    default:
    case 1:
        new_cfg.c_cflag &= ~CSTOPB;
        p_StopBits = 1;
        break;
    case 2:
        new_cfg.c_cflag |= CSTOPB;
        break;
    }
    //���õȴ�ʱ�����С�����ַ�
    new_cfg.c_cc[VTIME] = 0;
    new_cfg.c_cc[VMIN] = 0;
    //����δ�����ַ�
    tcflush(fd,TCIFLUSH);
    //����δ�����ַ�
    if((tcsetattr(fd,TCSANOW,&new_cfg)) != 0)
    {
        perror("tcsetattr\n");
        return -1;
    }
#endif
    printf("fd:%d set:%d,%d\n",fd,arg.baud_rate,arg.parity);
    return 0;
}

static int uartSet(UART *dp)
{
    int ret;
    if(dp->fd > 0)
    {
        close(dp->fd);
        dp->fd = -1;
    }
    usleep(500000);
    if(dp->no >= NUM_UART)
    {
        return -1;
    }
    dp->fd = openUart((char *)g_uart_dev_name[dp->no]);
    if(dp->fd < 0)
    {
        printf("Can not find uart %d %s\n",dp->no,g_uart_dev_name[dp->no]);
        return -1;
    }
    else
    {
        printf("< %s %s %d > find uart %d %s\n",__FILE__, __FUNCTION__,__LINE__, dp->no,g_uart_dev_name[dp->no]);
    }
    ret = configUart(dp->fd,dp->baud,8,dp->chk,1);
    if(ret < 0)
    {
        return -1;
    }
    if(dp->fd > fd_uart_max)
    {
        fd_uart_max = dp->fd;
    }
    // tcflush() ����Ҫд�� ���õĶ���,������δ���������,�����յ�������δ��ȡ������,ȡ���� queue_selector ��ֵ:
    // TCIFLUSH: ˢ���յ������ݵ��ǲ���
    // TCOFLUSH: ˢ��д������ݵ��ǲ�����
    // TCIOFLUSH: ͬʱˢ���յ������ݵ��ǲ���������ˢ��д������ݵ��ǲ�����
    //tcflush(dp->com_fd,TCIOFLUSH);
    //addFd103Node(dp->com_fd, (void*)readUartData, dp, ACTIVE_NOW);

    return 0;
}


/**
 * @brief   获取多串口数据
 */
void  recv_Uart_Mult(void *args)
{
#if 1
    int len,fs_sel,i,j,pt;
    fd_set fs_read;
    struct timeval tm;
    Uint8 ch[2];
//    UINT8 state[NUM_UART];
    //printf("start to recv.\n");

    //sleep(5);
    for(i=0; i<NUM_UART; i++)
    {
       uartSet(&(uart[i]));        //打开并设置连个uart设备
    }
#if 0
    getInVarVal((void *)g_in_pps_err);

    if(g_in_pps_err_gs != *g_in_pps_err)
    {
        //printf("pps err is %d %d\n",g_in_pps_err_gs,*g_in_pps_err);
        g_in_pps_err_gs = *g_in_pps_err;
        if(g_in_pps_err_gs == 1)
        {
            g_led_out[LED_TIME_ABN] = 1;
            writeOutVarVal(&(g_led_out[LED_TIME_ABN]));
        }
        else
        {
            g_led_out[LED_TIME_ABN] = 0;
            writeOutVarVal(&(g_led_out[LED_TIME_ABN]));
        }
    }

    getInVarVal((void *)g_in_103_cnt);

    if(g_in_103_cnt_gs != *g_in_103_cnt)
    {
        g_in_103_cnt_gs = *g_in_103_cnt;
        g_led_out[LED_NET] = 1;
        writeOutVarVal(&(g_led_out[LED_NET]));

    }
    else
    {
        g_led_out[LED_NET] = 0;
        writeOutVarVal(&(g_led_out[LED_NET]));
    }
    if(local_sys_sec - local_sys_sec_gs >= 2)
    {
        local_sys_sec_gs = local_sys_sec;
        g_led_out[pri_cnt] = 0;
        writeOutVarVal(&(g_led_out[pri_cnt]));
        printf("Led %d set to 0\n",pri_cnt);
        pri_cnt ++;
        if(pri_cnt >= LED_NUM)
        {
            pri_cnt = 0;
        }
        g_led_out[pri_cnt] = 1;
        writeOutVarVal(&(g_led_out[pri_cnt]));
        printf("Led %d set to 1\n\n",pri_cnt);
    }

    getInVarVal((void *)g_in_104S_connect);
    if(g_in_104S_connect_gs != *g_in_104S_connect)
    {
        g_in_104S_connect_gs = *g_in_104S_connect;
        if(g_in_104S_connect_gs)
        {
            g_led_out[LED_UP] = 1;
            writeOutVarVal(&(g_led_out[LED_UP]));
        }
        else
        {
            g_led_out[LED_UP] = 0;
            writeOutVarVal(&(g_led_out[LED_UP]));
        }

    }

    getInVarVal((void *)g_in_BAY01_connect);
    if(g_in_BAY01_connect_gs != *g_in_BAY01_connect)
    {
        g_in_BAY01_connect_gs = *g_in_BAY01_connect;
        if(g_in_BAY01_connect_gs)
        {
            g_led_out[LED_BAY01] = 1;
            writeOutVarVal(&(g_led_out[LED_BAY01]));
        }
        else
        {
            g_led_out[LED_BAY01] = 0;
            writeOutVarVal(&(g_led_out[LED_BAY01]));
        }
    }

    getInVarVal((void *)g_in_BAY02_connect);
    if(g_in_BAY02_connect_gs != *g_in_BAY02_connect)
    {
        g_in_BAY02_connect_gs = *g_in_BAY02_connect;
        if(g_in_BAY02_connect_gs)
        {
            g_led_out[LED_BAY02] = 1;
            writeOutVarVal(&(g_led_out[LED_BAY02]));
        }
        else
        {
            g_led_out[LED_BAY02] = 0;
            writeOutVarVal(&(g_led_out[LED_BAY02]));
        }
    }


    getInVarVal((void *)g_in_BAY03_connect);
    if(g_in_BAY03_connect_gs != *g_in_BAY03_connect)
    {
        g_in_BAY03_connect_gs = *g_in_BAY03_connect;
        if(g_in_BAY03_connect_gs)
        {
            g_led_out[LED_BAY03] = 1;
            writeOutVarVal(&(g_led_out[LED_BAY03]));
        }
        else
        {
            g_led_out[LED_BAY03] = 0;
            writeOutVarVal(&(g_led_out[LED_BAY03]));
        }
    }

    getInVarVal((void *)g_in_BAY04_connect);
    if(g_in_BAY04_connect_gs != *g_in_BAY04_connect)
    {
        g_in_BAY04_connect_gs = *g_in_BAY04_connect;
        if(g_in_BAY04_connect_gs)
        {
            g_led_out[LED_BAY04] = 1;
            writeOutVarVal(&(g_led_out[LED_BAY04]));
        }
        else
        {
            g_led_out[LED_BAY04] = 0;
            writeOutVarVal(&(g_led_out[LED_BAY04]));
        }
    }
#endif

    while(1)
    {
        local_sys_sec = time(NULL);
        getSysTime(&g_OBJ_TIME);
        
        FD_ZERO(&fs_read);
        for(i=0; i<NUM_UART; i++)
        {
            FD_SET(uart[i].fd,&fs_read);
    //        state[i] = 0;
        }

        tm.tv_sec = 1;
        tm.tv_usec = 10000;

        fs_sel = select(fd_uart_max+1,&fs_read,NULL,NULL,&tm); 
        if(fs_sel <= 0)
        {
            //return -1;
            // printf("uart recv err \n");
        }
        else
        {
            for(i=0; i<NUM_UART; i++)
            {
                if(FD_ISSET(uart[i].fd, &fs_read))   
                {   
                    len = read(uart[i].fd,g_recv_buff_tmp,MAX_BUFF_NUM);
                    pt = uart[i].queue_recv.pt_in;
                    // pthread_mutex_lock(&uart_lock);
                    /*拷贝数据到相应的串口缓冲区中*/
                    for(j=0; j<len; j++)
                    {
                        uart[i].queue_recv.buff[pt] = g_recv_buff_tmp[j];
                        pt = (pt + 1) & MASK_BUFF;
                    }
                    uart[i].queue_recv.pt_in = pt;

                    // pthread_mutex_unlock(&uart_lock);

                    fs_sel --;
                    if(fs_sel == 0)
                    {
                        break;
                    }
                }
            }
            //return 0;
        }

    //    if(state[L_UART_01] != 0)
    //    {
    //        g_led_out[LED_SW1] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_SW1] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_SW1]));
    //
    //    if(state[L_UART_02] != 0)
    //    {
    //        g_led_out[LED_SW2] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_SW2] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_SW2]));
    //
    //    if(state[L_UART_03] != 0)
    //    {
    //        g_led_out[LED_SW3] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_SW3] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_SW3]));
    //
    //    if(state[L_UART_04] != 0)
    //    {
    //        g_led_out[LED_SW4] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_SW4] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_SW4]));
    //
    //    if(state[L_UART_05] != 0)
    //    {
    //        g_led_out[LED_SW5] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_SW5] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_SW5]));
    //
    //    if(state[L_UART_06] != 0)
    //    {
    //        g_led_out[LED_SW6] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_SW6] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_SW6]));

    #if 0
        if(state[E_UART_01] > 0)
        {
            g_led_out[LED_UART1] = 1;
        }
        else
        {
            g_led_out[LED_UART1] = 0;
        }
        writeOutVarVal(&(g_led_out[LED_UART1]));

        if(state[E_UART_02] > 0)
        {
            g_led_out[LED_UART2] = 1;
        }
        else
        {
            g_led_out[LED_UART2] = 0;
        }
        writeOutVarVal(&(g_led_out[LED_UART2]));
    #endif
    //    if(state[L_UART_09] > 0)
    //    {
    //        g_led_out[LED_QFA] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_QFA] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_QFA]));
    //
    //    if(state[L_UART_10] > 0)
    //    {
    //        g_led_out[LED_QFB] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_QFB] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_QFB]));
    //
    //    if(state[L_UART_11] > 0)
    //    {
    //        g_led_out[LED_QFC] = 1;
    //    }
    //    else
    //    {
    //        g_led_out[LED_QFC] = 0;
    //    }
    //    writeOutVarVal(&(g_led_out[LED_QFC]));
    }
    return 0;
#endif
}


int send_Uart(int fd, char *send_buf,int data_len)
{
    int len = 0;
    int i;
#if 1
    if(fd < 0)
    {
        return -1;
    }
    len = write(fd,send_buf,data_len);
    if (len == data_len )
    {
    //    printf("Uart %d send %d bytes:",i,len);
    //    for(i=0; i<len; i++)
    //    {
    //        printf(" %02x",send_buf[i]);
    //    }
    //    printf("\n");
        return len;
    }
    else
    {
        //tcflush(fd,TCOFLUSH);
        //printf("uart %d send err. len = %d\n",i,len);
        return -1;
    }
#endif

    return 0;
}

UART_DEV * newUart(UART_DEV * dp,Component *Parent,const char *Name)
{
//    UART_DEV *dp;
    int i;
    char buff[256];

//    dp=(UART_DEV*)calloc(1,sizeof(UART_DEV));
//    if (!dp)
//    {
//        printf("ERROR : UART_DEV Component calloc failed!");
//        return NULL;
//    }

    dp->type_name = "UART_DEV";
    dp->parent = Parent;
    dp->name = Name;
    dp->InitComponent = initUart;

    defineComponent((Component*)dp);

    //初始化uart
    for(i=0; i<NUM_UART; i++)
    {
        uart[i].no     = i;
        uart[i].fd     = -1;
        sprintf(buff,"port_%02d_baud type=lu unit=bps step=1200 default=9600",i+1);
        defineParameter((Component*)dp,&(uart[i].baud),buff);
        //defineParameterWithCallback((Component*)dp,&(uart[i].baud),buff,(void*)(uartSet),&uart[i]);
        sprintf(buff,"port_%02d_chk type=cu min=0 max=3 default=0",i+1);
        defineParameter((Component*)dp,&(uart[i].chk),buff);
        //defineParameterWithCallback((Component*)dp,&(uart[i].chk),buff,(void*)(uartSet),&uart[i]);
    }

    return dp;
}
//
//void * runUartRecvData(void *args)
//{
//    while(1)
//    {
//        recv_Uart_Mult();
//        usleep(200000);
//    }
//    return NULL;
//}

int initUart(UART_DEV* dp)
{
    // int i;
    // for(i=0; i<NUM_UART; i++)
    // {
    //    uartSet(&(uart[i]));        //打开并设置连个uart设备
    // }
    // addTimerTask(100,(void*)recv_Uart_Mult,NULL);

    newThread(0, 30, recv_Uart_Mult, NULL);

//    if(newThread(0,30,runUartRecvData,NULL))
//    {
//        //PRINT_ERR_IEC103("runUartRecvData newThread failed");
//        return;
//    }
    return 0;
}
