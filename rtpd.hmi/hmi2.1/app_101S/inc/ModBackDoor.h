#ifndef _BACK_DOOR_H_
#define _BACK_DOOR_H_

#define BACK_DOOR_PORT                      (8321)
#define BACK_DOOR_IP                        ("INADDR_ANY")
#define BACK_DOOR_BUFF_LEN                  (256)
#define BACK_DOOR_CMD_OPEN                  "openBD"
#define BACK_DOOR_CMD_CLOSE                 "closeBD"
#define BACK_DOOR_CMD_CLR_AUTOADJ_PARA      "clrAutoAdjPara"
#define BACK_DOOR_CMD_ADJ_PWR_GAIN          "adjPwrGain"
#define BACK_DOOR_CMD_ADJ_PHASE             "adjPhase"
#define BACK_DOOR_CMD_ADJ_PWR_OFFSET        "adjPwrOffset"
#define BACK_DOOR_CMD_ADJ_RMS_OFFSET        "adjRmsOffset"
#define BACK_DOOR_CMD_ADJ_RMS_GAIN          "adjRmsGain"
#define BACK_DOOR_CMD_ADJ_SAVE              "adjSave"
#define BACK_DOOR_CMD_CTRL                  "ctrl"

#define MEAS_ADJ_NULL         0   //无校正任务
#define MEAS_ADJ_PWR_GAIN     1   //校正功率增益
#define MEAS_ADJ_PHASE        2   //校正相位
#define MEAS_ADJ_PWR_OFFSET   3   //校正功率零漂
#define MEAS_ADJ_RMS_OFFSET   4   //校正电压电流有效值零漂
#define MEAS_ADJ_RMS_GAIN     5   //校正电压电流有效值增益
#define MEAS_ADJ_CLEAR        6   //清空

typedef struct
{
    //父节点信息
    #include "BaseComponent.h"
    unsigned int                 ui_start_flag;                      //0xaaaa:启动；0x5555：结束
    int                          i_fd_udp_socket;                    //udp的socket句柄
    struct sockaddr_in           str_client_socket_addr;             //客户端socket地址结构
    char                         c_recv_buff[BACK_DOOR_BUFF_LEN];    //接收buff
    char                         c_send_buff[BACK_DOOR_BUFF_LEN];    //发送buff
    unsigned int                 ui_send_flag;                       //0xaaaa:有数据需要发送

    unsigned int                 ui_close_flag;

    unsigned char                out_cmd;
} BACK_DOOR_MODULE;

extern BACK_DOOR_MODULE g_BACK_DOOR_MODULE;
extern BACK_DOOR_MODULE * newBackDoor(BACK_DOOR_MODULE *dp,Component *Parent,const char *Name);
extern void * runBackDoor(void * args);
extern int initBackDoor(BACK_DOOR_MODULE *dp);
#endif // _BACK_DOOR_H_
