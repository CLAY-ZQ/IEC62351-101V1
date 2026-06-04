#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <termios.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <net/if.h>
#include <math.h>
#include <dirent.h>

#include "uapcslave.h"
#include "HMISub.h"
#include "SRAMManager.h"
#include "listbuf.h"
#include "Iec103.h"
#include "app103.h"
#include "uart.h"
#include "sock.h"

APP103 app103[COMM_CONNECT_MAX];

#include "app103Pmu.c"
#include "app103Recorder.c"
#include "app103ZJ.c"
#include "app103GDWK.c"

FD103  fdt_app;

void app103Process(FD103 *dp)
{
    int i,num,data_length,fifo_data_length;
    APP103_RX_FIFO *p_app103_rx_fifo;
    Uint8 start_flag,end_flag;

    num = read(dp->fd, dp->buf+dp->rd_cursor, sizeof(dp->buf)-dp->rd_cursor);
    if(num<=0) 
    {
        perror("IEC103 SYS: fifo read");
        return;
    }
    
    dp->rd_cursor += num;

    while (dp->rd_cursor >= 6)
    {
        p_app103_rx_fifo = (APP103_RX_FIFO*)dp->buf;
        start_flag = p_app103_rx_fifo->data.start_flag;
        data_length = p_app103_rx_fifo->data.data_length_low + (p_app103_rx_fifo->data.data_length_high<<8);        
        if ((start_flag == APP103_FIFO_START_FLAG) && (data_length <= APP103_FIFO_DATA_LENGTH))
        {
            fifo_data_length = data_length + 5;            
            if(dp->rd_cursor >= fifo_data_length)
            {
                if (data_length == APP103_FIFO_DATA_LENGTH)
                    end_flag = p_app103_rx_fifo->data.reserved_end_flag;
                else
                    end_flag = p_app103_rx_fifo->data.app_buf[data_length];
                if (end_flag == APP103_FIFO_END_FLAG)
                {
                    // app103_rx_fifo数据块校验通过后执行103应用层处理函数
                    procAsdu(&app103[(int)p_app103_rx_fifo->data.port], (struct ASDU*)p_app103_rx_fifo->data.app_buf, data_length);
                    dp->rd_cursor -= fifo_data_length;
                    memmove(dp->buf, dp->buf + fifo_data_length, dp->rd_cursor);
                    continue;
                }
                else    // 尾部标识字符错误
                {
                    PRINT_ERR_IEC103("rx fifo tail char error!, rd_cursor=%d, data_length=%d, end_flag=0x%02x", dp->rd_cursor, data_length, end_flag);
                    
                    for (i=1; i<dp->rd_cursor; i++)     // 搜索新的头部标识字符（跳过第一个字符）
                    {
                        if (dp->buf[i] == APP103_FIFO_START_FLAG)
                        {
                            memmove(dp->buf, dp->buf + i, dp->rd_cursor - i);
                            break;
                        }
                    }
                    
                    if(i >= dp->rd_cursor)
                    {
                        dp->rd_cursor = 0;
                    }
                    else
                    {
                        dp->rd_cursor -= i;
                    }
                }
            }
            else    // 有效数据个数不满足暂时返回
            {
                break;    
            }
        }
        else    // 头部标识字符或数据长度错误
        {
            PRINT_ERR_IEC103("rx fifo head char error!, rd_cursor=%d, start_flag=0x%02x, data_length=%d", dp->rd_cursor, start_flag, data_length);
            
            for (i=1; i<dp->rd_cursor; i++)     // 搜索新的头部标识字符（跳过第一个字符）
            {
                if (dp->buf[i] == APP103_FIFO_START_FLAG)
                {
                    memmove(dp->buf, dp->buf + i, dp->rd_cursor - i);
                    break;
                }
            }
            
            if(i >= dp->rd_cursor)
            {
                dp->rd_cursor = 0;
            }
            else
            {
                dp->rd_cursor -= i;
            }            
        }
    }
    
    return;
}

// **************************************************************************************
//      103应用层处理函数 (网口与串口通用)
// **************************************************************************************
void procAsdu(APP103 *dp,struct ASDU *asdu,int length)
{
    Uint8   time_minute;
    time_t current_tm_time;
    struct tm local_tm;

    if(length==0) return;
    if(msg_db->setting_reboot) return;

    switch(asdu->type)                                      // 控制方向类型标识 PC->Relays
    {                                          
        case  0x06:                                         // 时间同步 Time synchronization
            timeSynchr(dp,(ASDU6*)asdu);
            break;
        case  0x07:                                         // 总查询 General interrogation
            generalInterr(dp,(ASDU7*)asdu);
            break;
        case  0x0a:                                         // 通用分类数据 Generic Service write
                // 得到系统秒数
            current_tm_time = time((time_t *)NULL);
                // 将秒数转化为tm表示的本地时间
            localtime_r(&current_tm_time, &local_tm);
            if(dp->modify_set_ing)                          // 如果之前已经有写定值且未完成，准备判断是否置写超时标志
            {                           
                time_minute = ((local_tm.tm_hour+24-dp->comp_hour)%24)*60
                             +(local_tm.tm_min+60-dp->comp_min)%60;
                if(time_minute>GS_WR_TIME) 
                    dp->overtime_gs_wrt = 1;
                else 
                    dp->overtime_gs_wrt = 0;
            }
            else 
            {
                dp->comp_hour = local_tm.tm_hour;
                dp->comp_min = local_tm.tm_min;
            }
            genericWrite(dp,(ASDU10*)asdu);                 // 通用分类数据写
            break;
        case  0x0d:                                         // 浙江\华东103规约 13 召唤录波文件
            zjGetComtradeFileContent(dp,(ZJ_ASDU13*)asdu);
            break;
        case  0x0f:                                         // 浙江\华东103规约 15 召唤文件列表
            zjGetComtradeFileList(dp,(ZJ_ASDU15*)asdu);
            break;
        case  0x11:                                         // 浙江\华东103规约 17 主站召唤装置故障历史信息
            zjGetOldEvent(dp,(ZJ_ASDU17*)asdu);
            break;
        case  0x14:                                         // 一般命令 Command transmission
            commandTr(dp,(ASDU20*)asdu);
            break;
        case  0x15:                                         // 通用分类命令 Generic Service: read&GS general interrogation
            genericReadOrGenI(dp,(ASDU21*)asdu);
            break;
        case  0x18:                                         // 扰动数据传输的命令 Disturbance transmission
        case  0x19:                                         // 扰动数据传输的认可 Disturbance transmission
            disturbTrans(dp,(ASDU24_25*)asdu);
            break;
        case 0x40:
            asdu64RemoteControl(dp,(ASDU64*)asdu);          // ASDU64方式遥控,针对低压开关和软压板
            break;
        case 0x43:
            asdu67RemoteControl(dp,(ASDU67*)asdu);          // ASDU67方式遥控,针对低压保护的接地试跳
            break;
        case 0x58:
            asdu88Teleplus(dp,(ASDU88*)asdu);               // ASDU88方式上送遥脉
            break;
        case 0x4f:                                          // 广东稳控103召唤实时测量值 79
            gdwkGetOnlineMeasure(dp, (GDWK_ASDU79*)asdu);
            break;
        case 0xdb:                                          // 广东稳控103召唤文件目录 219
            gdwkGetFileList(dp, (GDWK_ASDU219*)asdu);
            break;
        case 0xdc:                                          // 广东稳控103召唤历史报文 220
            gdwkGetOldEvent(dp, (GDWK_ASDU220*)asdu);
            break;
        case 0xdd:                                          // 文件数据传输的命令 221
        case 0xe3:                                          // 文件数据传输的认可 227
            fileTrans(dp,(ASDU221_227*)asdu);
            break;
        case 0xeb:                                          // 召唤波形列表 235
            transWaveList(dp,(ASDU235*)asdu);
            break;
        case 0xa0:
            appDebugProcess(dp,(ASDU160*)asdu);             // 调试处理程序
            break;
        default:
            break;
    }
    
    return;
}

// ----------------------------------------------------------------------------
//      突发报文处理
// ----------------------------------------------------------------------------
// test ok 2007-10-04
int tripPhaseNotSendProcess(Uint32 item_num,EVENT_CONTENT *p_event_rpt)
{
    int m,j,k;
    int negtive_flag;
    Uint32 local_loop_num;
    
    // 处理动作过程的相别转化 （相别转化全部或入到第一个对应的动作元件上,但103只送bit0，其余相别位是不用的）
    local_loop_num = item_num;
    
    for(m=0;m<local_loop_num;m++)
    {
        negtive_flag = 0;
        for(j=m+1;j<local_loop_num;j++)
        {
            if( (p_event_rpt[m].item_index==p_event_rpt[j].item_index)
              &&(p_event_rpt[m].value&0x01)
              &&(p_event_rpt[j].value&0x01)
              &&(p_event_rpt[m].rpt_time_s!=0xffffffff)
              &&(p_event_rpt[j].rpt_time_s!=0xffffffff) )
            {
                for(k=m+1;k<j;k++)
                {
                    if( (p_event_rpt[k].item_index==p_event_rpt[m].item_index)
                      &&((p_event_rpt[k].value&0x01)==0) ) 
                    {
                        negtive_flag = 1;      // 在之间有1->0返回，则不处理
                        break;
                    }
                }
                if(negtive_flag==0)
                {
                    p_event_rpt[j].rpt_time_s = 0xffffffff;
                    p_event_rpt[m].value |= p_event_rpt[j].value;      // 内容为2条内容的或
                }
            }
        }
    }
    
    return 0;
}

// 如果为历史波形，则仅调试口调用该函数，上送“历史报告”，便于工具录取波形
int genrtHstyRptSpon(APP103 *dp,Uint16 wave_addr)
{
    Uint32 rt0_time_val_s = 0;
    Uint16 rt0_time_val_ms = 0;
    struct tm local_tm0;
    time_t local_time_t0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    DATATYPE204 local_datatype204;
    int buf_size=0;
    char temp_buf[256];
    
    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = COT_DBG;
    local_asdu10_a.fun = DBG_RPTCALL;
    local_asdu10_a.inf = 1;
    local_asdu10_a.ngd = 0x81;     // 固定置后续有效帧，最后一帧依据空报文完成
    local_asdu10_a.rii = 0;
    local_asdu10_a.com_addr = dp->addr;
    
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);
    
    local_asdu10_b.gin_l = LSB(pIec103->history_report_gin);
    local_asdu10_b.gin_h = MSB(pIec103->history_report_gin);
    local_asdu10_b.kod = 1;
    
    local_asdu10_b.gdd_type = 204; // 带相对时间的七字节时标报文
    local_asdu10_b.gdd_size = 13;
    local_asdu10_b.gdd_num = 1;
    
    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    buf_size += sizeof(ASDU10_B);
    
    rt0_time_val_s  = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_s;
    rt0_time_val_ms = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_ms;
    local_time_t0 = rt0_time_val_s;
    localtime_r(&local_time_t0, &local_tm0);
    
    local_datatype204.dpi = 2;
    local_datatype204.ret_l = 0;
    local_datatype204.ret_h = 0;
    local_datatype204.s_time.ms_l = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
    local_datatype204.s_time.ms_h = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
    local_datatype204.s_time.minu = local_tm0.tm_min;
    local_datatype204.s_time.hour = local_tm0.tm_hour;
    local_datatype204.s_time.date = local_tm0.tm_mday;
    local_datatype204.s_time.month = local_tm0.tm_mon+1;
    if(local_tm0.tm_year >= 100)
    {
        local_datatype204.s_time.year = local_tm0.tm_year-100;
    }
    else
    {
        local_datatype204.s_time.year = local_tm0.tm_year;
    }
    
    // DPI高4位为报文序号8~11位
    local_datatype204.dpi |= ((pIec103->sram_wave_file->content[wave_addr].fault_rpt_no>>4)&0x00F0);
    // SIN为报文序号0~7位
    local_datatype204.sin = pIec103->sram_wave_file->content[wave_addr].fault_rpt_no&0x00FF;
    
    
    local_datatype204.fan_l = LSB(pIec103->sram_wave_file->content[wave_addr].wave_fan[0].fan);
    local_datatype204.fan_h = MSB(pIec103->sram_wave_file->content[wave_addr].wave_fan[0].fan);
    
    //PRINT_ERR_IEC103("==========rpt_nof_no = %d, fan = %d\n",pIec103->sram_wave_file->content[wave_addr].fault_rpt_no,pIec103->sram_wave_file->content[wave_addr].wave_fan[0].fan);
    
    memcpy(temp_buf+buf_size,&local_datatype204,sizeof(DATATYPE204));
    buf_size += sizeof(DATATYPE204);
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    // 发送一帧空报文，以通知UAPC_DBG后续报文数为0
    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 1; //COT_DBG;
    local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 254;
    local_asdu10_a.inf = 244;
    local_asdu10_a.rii = 0;
    local_asdu10_a.ngd = 0;
    
    buf_size = 0;    
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);
    
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return 0;
}

//--------------------------------------------------------------------------------
//Function: genrtTripRptSpon
//      Input: 
//     Output: 
//     Return: void
//Description: 组织突发动作报文 [0->1 1->0] 或响应历史报文查询
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-19 22:45   突发报文上送起始时间由第一条动作报文修改为录波触发时刻
//   YanDengxue     2010-12-21 18:00   故障信息条目从HDR文件中取,对应的条目号为fault_info引用表有效条目索引
//                                     去除fault_info_valid,由HDR返回结果决定fault_info是否有效
//   LiDewen        2012-02-15 14:00   非调试工具的突发动作报文内容改为从sram中取
//                                     调试工具突发、主动召唤动作报文内容仍从.trip文件中取
//   Liuwei         2012-03-03 12:00   将故障信息和非动作报文突发上送从原genrtRptSpon函数分离，函数名修改为genrtTripRptSpon
//--------------------------------------------------------------------------------
int genrtTripRptSpon(APP103 *dp, Uint8 type, Uint16 rpt_no, Uint8 sram_rpt_flag)
{
    Uint16 local_uint16_rt;
    Uint32 rt0_time_val_s = 0;
    Uint16 rt0_time_val_ms = 0;
    Uint32 new_time_val_s,local_uint32_rt;
    Uint16 new_time_val_ms;
    struct tm local_tm, local_tm0;
    time_t local_time_t,local_time_t0;
    DATATYPE19 local_datatype19;
    EVENT_FILE *sram_event_file=0;
    Uint16 sram_rpt_num=0,rpt_addr=0,start_addr,wave_addr=0;
    DATATYPE204 local_datatype204;
    DATATYPE214 local_datatype214;
    Uint8 *p_fun_value=0,*p_inf_value=0;
    Uint16 *p_gin_value=0;
    Uint32 local_loop_num=0;
    FILE *fp;
    char path_name[128],err_flag=0;
    EVENT_CONTENT *p_event_rpt=NULL;
    Uint16 fault_rpt_num;
    int i,ret_val;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    ASDU2 local_asdu2;
    int buf_size=0;
    char temp_buf[256];
    Uint32 pickup_htm_tics = 0;
    WAVE_FILE *p_wave_file;
    SUB_FILE_HEADER subfile_header;
    Uint8 *p_ctrl_value;
        
    if(dp->active == 0) return -1;       // 对于突发报文来说,本判断放在本函数,而不是放在如tripRptUpdateProcess里,是为了使如*(dp->p_sram_103_trip_addr)等指针可以增加
    
    if( pIec103->mon_block_state && (dp->is_uapc_debug == 0) && (rpt_no == 0xFFFF) ) return -1;
    
    if(sram_rpt_flag == 0)      // 从Flash的TRP文件读取报文内容
    {        
        if( pIec103->rpt_form_in_item || *(pIec103->p_comm_test_enable) ) 
        {
            PRINT_ERR_IEC103("forbid reading from TRP file when uploading rpt in item!");  // 按条传送或通讯传动时不允许从文件读取内容
            return -1;                          
        }

        if( (rpt_no == 0xFFFF) || (rpt_no < 5000) )     // 搜索原始存储区域
        {
            p_wave_file = pIec103->sram_wave_file;
        }
        else                                            // 搜索历史锁存区域
        {
            p_wave_file = pIec103->sram_wave_lock_file; 
        }

        if(rpt_no != 0xFFFF)
        {
            if(p_wave_file->header.wave_gate==p_wave_file->header.wave_num)
                start_addr = p_wave_file->header.wave_addr;
            else
                start_addr = (p_wave_file->header.wave_addr-p_wave_file->header.wave_gate)
                            &(p_wave_file->header.wave_num-1);
            for(i=0;i<p_wave_file->header.wave_gate;i++)
            {
                wave_addr = (start_addr+i)&(p_wave_file->header.wave_num-1);
                if(p_wave_file->content[wave_addr].fault_rpt_no==rpt_no) break;
            }
            if(i==p_wave_file->header.wave_gate) return -1;
        }
        else
            wave_addr = *(dp->p_sram_103_nof_addr);

        // 调试工具历史报告显示“历史报告”
        if(p_wave_file->content[wave_addr].history_rpt_flag)                    // houxd add, 2015-12-23
        {
            return -1;
        }
        
        fault_rpt_num = (p_wave_file->content[wave_addr].trip_end - p_wave_file->content[wave_addr].trip_start)
                       &(pIec103->sram_trip_file->header.rpt_num-1);
        local_loop_num = fault_rpt_num;
        
        //// 调试工具历史报告显示“历史报告”
        //if(p_wave_file->content[wave_addr].history_rpt_flag)                    // houxd add, 2015-06-18 故障信息CRC不通过即不解析
        //{
        //    if(dp->is_uapc_debug)
        //    {
        //        genrtHstyRptSpon(dp,wave_addr);
        //        return 0;
        //    }
        //    else
        //    {
        //        return -1;
        //    }
        //}
 
        // 录波起始时的htm_ticks
        pickup_htm_tics = p_wave_file->content[wave_addr].nof_triger_htm_ticks;
        rt0_time_val_s  = p_wave_file->content[wave_addr].nof_trig_time_s;
        rt0_time_val_ms = p_wave_file->content[wave_addr].nof_trig_time_ms;
 
        if(fault_rpt_num)
        {
            p_event_rpt = (EVENT_CONTENT *)calloc(fault_rpt_num,sizeof(EVENT_CONTENT));
            if(p_event_rpt==NULL) return -1;
            
            // 此后必须保证p_fault_rpt被正确free
            sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_file->content[wave_addr].wave_file_name,"CMP");
            fp = fopen(path_name,"rb");
            if(fp == NULL)
            {
                PRINT_ERR_IEC103("nflash file(\"%s\") open failed", path_name);
                err_flag = 1;
            }
            else
            {
                ret_val = getSubFileHeader(fp, SUB_FILE_INDEX_TRP, &subfile_header);
                if(ret_val == NORMAL_ERROR)
                {
                    if(dp->is_uapc_debug)           // houxd add, 2015-12-23 ，对调试客户端屏蔽报告号，假如强制召唤的话，允许上送空帧
                    {
                        genrtHstyRptSpon(dp,wave_addr);
                    }
                    PRINT_ERR_IEC103("get subfile(\"TRP\") header of file(\"%s\") failed", path_name);
                    err_flag = 1;
                }
                else
                {
                    if( subfile_header.file_length != (fault_rpt_num * sizeof(EVENT_CONTENT)) )
                    {
                        PRINT_ERR_IEC103("subfile_length(=%ld) != fault_rpt_num(=%d) * sizeof(EVENT_CONTENT), file_name=\"%s\""
                                    ,subfile_header.file_length
                                    ,fault_rpt_num
                                    ,path_name);
                        err_flag = 1;
                    }
                    else
                    {        
                        ret_val = getSubFileContent(fp, subfile_header, (char*)p_event_rpt);
                        if(ret_val == NORMAL_ERROR)
                        {
                            PRINT_ERR_IEC103("get subfile(\"TRP\") content of file(\"%s\") failed", path_name);
                            err_flag = 1;
                        }
                    }
                }
                
                fclose(fp);
            }
            if(err_flag)
            {
                free(p_event_rpt);
                p_event_rpt = NULL;
                return -1;
            }
        }
        else
        { 
            return 0;
        }
    }
    else   // 从SRAM中读取动作报文, 报文按条处理
    {
        sram_event_file = pIec103->sram_trip_file;
        sram_rpt_num = pIec103->sram_trip_file->header.rpt_num;
        local_loop_num = 1;
        
        if(rpt_no != 0xFFFF)
        {
            if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
                start_addr = sram_event_file->header.rpt_addr;
            else
                start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
                            &(sram_event_file->header.rpt_num-1);
            for(i=0;i<sram_event_file->header.rpt_gate;i++)
            {
                rpt_addr = (start_addr+i)&(sram_rpt_num-1);
                if(sram_event_file->content[rpt_addr].rpt_item_no==rpt_no) break;
            }
            if(i>=sram_event_file->header.rpt_gate) return -1;
        }
        else
        {
            rpt_addr = *(dp->p_sram_103_trip_addr);
        }
        
        p_event_rpt = (EVENT_CONTENT *)calloc(1,sizeof(EVENT_CONTENT));
        if(p_event_rpt==NULL) return -1;

        memcpy(p_event_rpt,(const char*)&sram_event_file->content[rpt_addr],sizeof(EVENT_CONTENT));

        if( pIec103->rpt_form_in_item || *(pIec103->p_comm_test_enable) )
        {
            pickup_htm_tics = p_event_rpt[0].current_htm_tics;
            rt0_time_val_s  = p_event_rpt[0].rpt_time_s;
            rt0_time_val_ms = p_event_rpt[0].rpt_time_ms;
        }
        else
        {
            pickup_htm_tics = p_event_rpt[0].multi_value.l_value;// 启动tick
            rt0_time_val_s  = p_event_rpt[0].rpt_time_s;// 报文当前时间
            rt0_time_val_ms = p_event_rpt[0].rpt_time_ms;
        }
    }

    if (local_loop_num > 1)
    {
        // 高压元件保护的整组动作报文需合并动作相别再上送调试软件
        if ((type == RPT_ADVTRIP) && ((pIec103->device_type_id == DTI_HV_BUS) || (pIec103->device_type_id == DTI_HV_TRANS))) 
        {
            tripPhaseNotSendProcess(local_loop_num, p_event_rpt);        // 处理动作过程的相别转化
        }
    }
    
    local_time_t0 = rt0_time_val_s;
    localtime_r(&local_time_t0, &local_tm0);

    p_fun_value = pIec103->p_trip_fun_value;
    p_inf_value = pIec103->p_trip_inf_value;
    p_gin_value = pIec103->p_trip_gin_value;
    p_ctrl_value = pIec103->p_trip_ctrl_value;
    
    // 若是按次动作报文，则循环多次；按条动作报文及其他报文只循环一次
    for(i=0;i<local_loop_num;i++)    
    {
        if (p_event_rpt[i].item_index >= pIec103->trip_refer_table->num) continue;           // 防错处理
        if (p_event_rpt[i].rpt_time_s == 0xffffffff) continue;                          // 已被合并处理的动作报文不上送
        if ((type != RPT_ADVTRIP) && (p_event_rpt[i].phase_only == 1)) continue;        // 仅相别变化的动作报文不上送调试软件以外的通讯客户端
        if (p_ctrl_value[p_event_rpt[i].item_index] == 0) continue;   //103显示属性为0的不上送

        // 形成七个八位位组时间
        new_time_val_s  = p_event_rpt[i].rpt_time_s;
        new_time_val_ms = p_event_rpt[i].rpt_time_ms;

        // 计算相对时间
        local_uint32_rt = htmTicksToMs(pickup_htm_tics, p_event_rpt[i].current_htm_tics);
        local_uint16_rt = local_uint32_rt;
        local_time_t = new_time_val_s;
        localtime_r(&local_time_t, &local_tm);

        buf_size = 0;

        // 增强型动作报文信息上送
        if (type == RPT_ADVTRIP)
        {
            local_asdu10_a.type = 0x0a;
            local_asdu10_a.vsq = IEC103_VSQ;            
            local_asdu10_a.cot = COT_DBG;
            local_asdu10_a.fun = DBG_RPTCALL;
            local_asdu10_a.inf = 1;
            local_asdu10_a.ngd = 0x81;          // 固定置后续有效帧，最后一帧依据空报文完成
            local_asdu10_a.rii = 0;
            local_asdu10_a.com_addr = dp->addr;

            memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
            buf_size += sizeof(ASDU10_A);
            
            local_asdu10_b.gin_l = LSB(p_gin_value[p_event_rpt[i].item_index]);
            local_asdu10_b.gin_h = MSB(p_gin_value[p_event_rpt[i].item_index]);
            local_asdu10_b.kod = 1;
            local_asdu10_b.gdd_type = 214;              // 增强型动作报文信息
            local_asdu10_b.gdd_size = sizeof(DATATYPE214);
            local_asdu10_b.gdd_num = 1;
                
            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);

            local_datatype214.dpi = ((p_event_rpt[i].value&0x01)+1);
            local_datatype214.phase = (p_event_rpt[i].value >> 1) & 0x0F;
            local_datatype214.ret_ll = LLSB(local_uint32_rt);
            local_datatype214.ret_lh = LNLSB(local_uint32_rt);
            local_datatype214.ret_hl = LNMSB(local_uint32_rt);
            local_datatype214.ret_hh = LMSB(local_uint32_rt);
            local_datatype214.fan_l = LSB(p_event_rpt[i].fan);
            local_datatype214.fan_h = MSB(p_event_rpt[i].fan);
            
            if(rpt_no == 0xffff)
            {
                local_datatype214.rpt_no_l = LSB(p_event_rpt[i].rpt_nof_no);
                local_datatype214.rpt_no_h = MSB(p_event_rpt[i].rpt_nof_no);
            }
            else
            {
                local_datatype214.rpt_no_l = LSB(rpt_no);
                local_datatype214.rpt_no_h = MSB(rpt_no);
            }
            
            local_datatype214.s_time.ms_l = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            local_datatype214.s_time.ms_h = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            local_datatype214.s_time.minu = local_tm0.tm_min;
            local_datatype214.s_time.hour = local_tm0.tm_hour;
            local_datatype214.s_time.date = local_tm0.tm_mday;
            local_datatype214.s_time.month = local_tm0.tm_mon+1;
            if(local_tm0.tm_year >= 100)
            {
                local_datatype214.s_time.year = local_tm0.tm_year-100;
            }
            else
            {
                local_datatype214.s_time.year = local_tm0.tm_year;                            
            }
            local_datatype214.sin = 0;
            local_datatype214.nop[0] = 0;
            
            memcpy(temp_buf+buf_size, &local_datatype214, sizeof(DATATYPE214));
            buf_size += sizeof(DATATYPE214);
        }
        // 标准103 且 是突发报文
        else if (dp->mode_103 && (rpt_no==0xFFFF)) 
        {            
            local_asdu2.type = 0x02;
            local_asdu2.vsq = IEC103_VSQ;
            local_asdu2.cot = 1;
            local_asdu2.com_addr = dp->addr;
            local_asdu2.fun = p_fun_value[p_event_rpt[i].item_index];
            local_asdu2.inf = p_inf_value[p_event_rpt[i].item_index];
            local_asdu2.dpi = (p_event_rpt[i].value&0x01)+1;
            local_asdu2.ret_l = LSB(local_uint16_rt);
            local_asdu2.ret_h = MSB(local_uint16_rt);
            local_asdu2.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
            local_asdu2.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
            local_asdu2.f_time.minu = local_tm.tm_min;
            local_asdu2.f_time.hour = local_tm.tm_hour;
            local_asdu2.fan_l = LSB(p_event_rpt[i].fan);
            local_asdu2.fan_h = MSB(p_event_rpt[i].fan);
            local_asdu2.sin = 0;
            
            memcpy(temp_buf+buf_size,&local_asdu2,sizeof(ASDU2));
            buf_size += sizeof(ASDU2);            
        }
        // 通用分类服务
        else
        {
            local_asdu10_a.type = 0x0a;
            local_asdu10_a.vsq = IEC103_VSQ;
            if(dp->special_103_type & (PT103_ZJ | PT103_HD))
            {
                if(rpt_no == 0xFFFF)
                    local_asdu10_a.cot = 0x1;
                else
                    local_asdu10_a.cot = 0x12;
                local_asdu10_a.fun = 0xfe;
                if(dp->special_103_type & PT103_HD)
                    local_asdu10_a.inf = 0xf1;
                else
                    local_asdu10_a.inf = 0xf4;
                local_asdu10_a.ngd = 0x81;                   
                local_asdu10_a.rii = 0xfc;
                local_asdu10_a.com_addr = 1;
            }
            else
            {
                if(rpt_no == 0xFFFF)
                {
                    local_asdu10_a.cot = 1;
                    local_asdu10_a.fun = 254;
                    local_asdu10_a.inf = 244;
                    
                    if(dp->special_103_type & PT103_GDWK)   // 广东稳控103突发动作报文
                    {
                        local_asdu10_a.ngd = 0x81 | dp->ngd_count;      // 固定置后续有效帧，最后一帧依据故障信息空帧完成
                        dp->ngd_count ^= 0x40;                          // 一位计数器翻转
                    }
                    else
                    {
                        local_asdu10_a.ngd = 0x01;
                    }
                }
                else
                {
                    if(dp->special_103_type & PT103_GDWK)   // 广东稳控103召唤历史报文
                    {
                        local_asdu10_a.cot = 0x80;
                        local_asdu10_a.fun = 254;
                        local_asdu10_a.inf = 244;
                        local_asdu10_a.ngd = 0x81;          // 固定置后续有效帧，最后一帧依据ASDU220完成
                    }
                    else
                    {
                        local_asdu10_a.cot = COT_DBG;
                        local_asdu10_a.fun = DBG_RPTCALL;
                        local_asdu10_a.inf = 1;
                        local_asdu10_a.ngd = 0x81;          // 固定置后续有效帧，最后一帧依据空报文完成
                    }
                }
                local_asdu10_a.rii = 0;
                local_asdu10_a.com_addr = dp->addr;
            }                
            
            memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
            buf_size += sizeof(ASDU10_A);
            
            local_asdu10_b.gin_l = LSB(p_gin_value[p_event_rpt[i].item_index]);
            local_asdu10_b.gin_h = MSB(p_gin_value[p_event_rpt[i].item_index]);
            local_asdu10_b.kod = 1;

            // 调试工具或华东103规约或广东稳控103固定用203/204，浙江103固定用18/19
            // 其他非浙江103规约，如NARI103规约，不是突发报文或时标格式为1，则使用203/204，否则用18/19
            if( (dp->special_103_type & (PT103_HD | PT103_GDWK)) || (dp->is_uapc_debug) 
             || (((dp->special_103_type & PT103_ZJ)==0) && ((dp->time_103==1) || (rpt_no!=0xFFFF))) )
            {
                // 运行报文使用203上送                
                local_asdu10_b.gdd_type = 204;              // 带相对时间的七字节时标报文
                local_asdu10_b.gdd_size = 13;
                local_asdu10_b.gdd_num = 1;
                
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) )
                {
                    local_datatype204.dpi = ((p_event_rpt[i].value&0x01)+1);
                    local_datatype204.ret_l = LSB(local_uint16_rt);
                    local_datatype204.ret_h = MSB(local_uint16_rt);
                    if(dp->is_uapc_debug)
                    {
                        local_datatype204.s_time.ms_l = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                        local_datatype204.s_time.ms_h = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                        local_datatype204.s_time.minu = local_tm0.tm_min;
                        local_datatype204.s_time.hour = local_tm0.tm_hour;
                        local_datatype204.s_time.date = local_tm0.tm_mday;
                        local_datatype204.s_time.month = local_tm0.tm_mon+1;
                        if(local_tm0.tm_year >= 100)
                        {
                            local_datatype204.s_time.year = local_tm0.tm_year-100;
                        }
                        else
                        {
                            local_datatype204.s_time.year = local_tm0.tm_year;                            
                        }
                    }
                    else
                    {
                        local_datatype204.s_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                        local_datatype204.s_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                        local_datatype204.s_time.minu = local_tm.tm_min;
                        local_datatype204.s_time.hour = local_tm.tm_hour;
                        local_datatype204.s_time.date = local_tm.tm_mday;
                        local_datatype204.s_time.month = local_tm.tm_mon+1;
                        if(local_tm.tm_year >= 100)
                        {
                            local_datatype204.s_time.year = local_tm.tm_year-100;
                        }
                        else
                        {
                            local_datatype204.s_time.year = local_tm.tm_year;
                        }
                    }
                    
                    if((dp->is_uapc_debug) || (dp->is_recorder_console))
                    {
                        if(rpt_no == 0xffff)
                        {
                            // DPI高4位为报文序号8~11位
                            local_datatype204.dpi |= ((p_event_rpt[i].rpt_nof_no>>4) & 0x00F0);
                            // SIN为报文序号0~7位
                            local_datatype204.sin = p_event_rpt[i].rpt_nof_no & 0x00FF;
                        }
                        else    // 由于历史锁存报文仅更新内存中HEADER的整组序号，因此可能与TRP文件中的整组序号不一致
                        {
                            // DPI高4位为报文序号8~11位
                            local_datatype204.dpi |= ((rpt_no>>4) & 0x00F0);
                            // DPI的Bit2为报文序号第12位
                            local_datatype204.dpi |= ((rpt_no>>10) & 0x0004);   // 2012.3.19 Liuwei: 扩充rpt_no取值范围，同时兼容旧版程序
                            // SIN为报文序号0~7位
                            local_datatype204.sin = rpt_no & 0x00FF;
                        }
                    }
                    else
                        local_datatype204.sin = 0;
                }
                else
                {
                    local_datatype204.dpi = ((p_event_rpt[i].value&0x01)+1);
                    local_datatype204.ret_l = 0;
                    local_datatype204.ret_h = 0;
                    local_datatype204.s_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                    local_datatype204.s_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                    local_datatype204.s_time.minu = local_tm.tm_min;
                    local_datatype204.s_time.hour = local_tm.tm_hour;
                    local_datatype204.s_time.date = local_tm.tm_mday;
                    local_datatype204.s_time.month = local_tm.tm_mon+1;
                    if(local_tm.tm_year >= 100)
                    {
                        local_datatype204.s_time.year = local_tm.tm_year-100;
                    }
                    else
                    {
                        local_datatype204.s_time.year = local_tm.tm_year;                        
                    }
                    
                    if((dp->is_uapc_debug) || (dp->is_recorder_console))
                    {
                        // DPI高4位为报文序号8~11位
                        local_datatype204.dpi |= ((p_event_rpt[i].rpt_item_no>>4)&0x00F0);
                        // SIN为报文序号0~7位
                        local_datatype204.sin = p_event_rpt[i].rpt_item_no&0x00FF;
                    }
                    else
                        local_datatype204.sin = 0;
                }
                
                if(dp->special_103_type & (PT103_HD | PT103_GDWK))      // 华东103和广东稳控103上送nof号
                {
                    local_datatype204.fan_l = LSB(p_event_rpt[i].nof);
                    local_datatype204.fan_h = MSB(p_event_rpt[i].nof);
                }
                else
                {
                    local_datatype204.fan_l = LSB(p_event_rpt[i].fan);
                    local_datatype204.fan_h = MSB(p_event_rpt[i].fan);
                }
                
                memcpy(temp_buf+buf_size,&local_datatype204,sizeof(DATATYPE204));
                buf_size += sizeof(DATATYPE204);
            }
            // 如果是485A或485B,则使用19
            else
            {   
                local_asdu10_b.gdd_type = 19;                   // 带相对时间的时标报文
                local_asdu10_b.gdd_size = 10;
                local_asdu10_b.gdd_num = 1;
                
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                local_datatype19.dpi = ((p_event_rpt[i].value&0x01)+1);
                if(pIec103->rpt_form_in_item==0)
                {
                    local_datatype19.ret_l = LSB(local_uint16_rt);
                    local_datatype19.ret_h = MSB(local_uint16_rt);
                    if(dp->is_uapc_debug)
                    {
                        local_datatype19.f_time.ms_l = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                        local_datatype19.f_time.ms_h = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                        local_datatype19.f_time.minu = local_tm0.tm_min;
                        local_datatype19.f_time.hour = local_tm0.tm_hour;
                    }
                    else
                    {
                        local_datatype19.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                        local_datatype19.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                        local_datatype19.f_time.minu = local_tm.tm_min;
                        local_datatype19.f_time.hour = local_tm.tm_hour;
                    }
                }
                else
                {
                    local_datatype19.ret_l = 0;
                    local_datatype19.ret_h = 0;
                    local_datatype19.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                    local_datatype19.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                    local_datatype19.f_time.minu = local_tm.tm_min;
                    local_datatype19.f_time.hour = local_tm.tm_hour;
                }
                local_datatype19.fan_l = LSB(p_event_rpt[i].fan);
                local_datatype19.fan_h = MSB(p_event_rpt[i].fan);
                local_datatype19.sin = 0;
                
                memcpy(temp_buf+buf_size,&local_datatype19,sizeof(DATATYPE19));
                buf_size += sizeof(DATATYPE19);
            }
        }
        
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }

    if(p_event_rpt != NULL) free(p_event_rpt);
    p_event_rpt = NULL;

    if(sram_rpt_flag == 0)
    {
        genrtFaultInfoSpon(dp, rpt_no);         // 按次处理动作报文后还需上送故障信息
    }
    
    if( ((dp->special_103_type & (PT103_ZJ | PT103_HD | PT103_GDWK)) == 0) && (rpt_no!=0xFFFF) && (dp->is_recorder_console==0))
    {
        // 发送一帧空报文，以通知UAPC_DBG后续报文数为0
        local_asdu10_a.type = 0x0a;
        local_asdu10_a.vsq = IEC103_VSQ;
        local_asdu10_a.cot = 1; //COT_DBG;
        local_asdu10_a.com_addr = dp->addr;
        local_asdu10_a.fun = 254;
        local_asdu10_a.inf = 244;
        local_asdu10_a.rii = 0;
        local_asdu10_a.ngd = 0;
        
        buf_size = 0;    
        memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size += sizeof(ASDU10_A);
        
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: sponSendEventFaultInfo
//      Input:
//     Output:
//     Return: int: 函数执行情况
//Description: 南瑞继保网络103、广东稳控103、串口103故障信息（故障量）上送报告
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//    LiDewen        2011-04-18 15:30           creat
//--------------------------------------------------------------------------------
int sponSendEventFaultInfo(APP103 *dp,WAVE_CONTENT *p_wave_content, HDR_FAULTINFO *p_hdr_fault_info, Uint16 rpt_no)
{
    Uint32 rt0_time_val_s = 0;
    Uint16 rt0_time_val_ms = 0;
    struct tm local_tm0;
    time_t local_time_t0;
    char temp[128];
    int i,j;
    int32  lv_item_index;
    double local_double_value;
    float local_float_value;
    Uint32 const *lv_p_data;
    Uint16 local_fan;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    int buf_size=0,value_len;
    char temp_buf[256];
    char *p_format;    
    
    rt0_time_val_s  = p_wave_content->nof_trig_time_s;
    rt0_time_val_ms = p_wave_content->nof_trig_time_ms;

    local_time_t0 = rt0_time_val_s;
    localtime_r(&local_time_t0, &local_tm0);
    
    if (faultInfoFromHDR(p_wave_content->wave_file_name, 
                         NULL, 
                         p_hdr_fault_info, 
                         NULL, 
                         pIec103->fault_info_description, 
                         pIec103->language_type, 
                         pIec103->device_type_id, 
                         FIPF_IEC103) == 0)
    {
        return 0;   // houxd add, 2015-06-18 故障信息CRC不通过即不解析
    }        
        
    for (i = 0; i < p_hdr_fault_info->item_num; i++)
    {
        if (i >= pIec103->fault_info_refer_table->num) break;
        lv_item_index = p_hdr_fault_info->items[i].ref_index;
        if (lv_item_index >= pIec103->fault_info_refer_table->num) continue;     // 防错处理
        if (pIec103->p_fault_info_ctrl_value[lv_item_index]==0) continue;

        buf_size = 0;
        
        local_asdu10_a.type = 0x0a;
        local_asdu10_a.vsq = IEC103_VSQ;
        if(rpt_no==0xFFFF)
            local_asdu10_a.cot = 0x01;
        else
        {    
            if(dp->special_103_type & PT103_GDWK)   // 广东稳控103召唤历史报文
            {
                local_asdu10_a.cot = 0x80;
            }
            else
            {
                local_asdu10_a.cot = COT_DBG;
            }
        }
        local_asdu10_a.com_addr = dp->addr;
        local_asdu10_a.fun = 254;
        local_asdu10_a.inf = 244;
        local_asdu10_a.rii = 0;
        if(rpt_no==0xFFFF)
        {
            if(dp->special_103_type & PT103_GDWK)   // 广东稳控103突发上送故障信息
            {
                local_asdu10_a.ngd = 0x81 | dp->ngd_count;
                dp->ngd_count ^= 0x40;                          // 一位计数器翻转
            }
            else
            {
                local_asdu10_a.ngd = 0x01;
            }
        }
        else
            local_asdu10_a.ngd = 0x81;
        
        memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size += sizeof(ASDU10_A);

        local_asdu10_b.gin_l = LSB(pIec103->p_fault_info_gin_value[lv_item_index]);
        local_asdu10_b.gin_h = MSB(pIec103->p_fault_info_gin_value[lv_item_index]);
        local_asdu10_b.kod = 1;
        
        p_format = pIec103->fault_info_description[lv_item_index]->format;

        // houxd add, 2015-06-18 由于history_fault_info_flag没有涉及单位和格式，所以要特殊处理
        if ((strcmp(p_hdr_fault_info->items[i].format,p_format)!=0) 
         || (strcmp(p_hdr_fault_info->items[i].uint,pIec103->fault_info_description[lv_item_index]->unit)!=0))
        {
            continue;
        }
        
        // 故障测距
        if(  strstr(pIec103->fault_info_description[lv_item_index]->unit,"kM")
          || strstr(pIec103->fault_info_description[lv_item_index]->unit,"km"))
        {
            local_asdu10_b.gdd_type = 23;             // 类型为数据结构
            local_asdu10_b.gdd_size = 22;
            local_asdu10_b.gdd_num = 1;

            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);
            
            temp[0] = 7;              // GDD.TYPE R32.23
            temp[1] = 4;              // GDD.SIZE
            temp[2] = 1;              // GDD.NUM

            // float直接输出
            if(strchr(p_format, 'f') != NULL)
            {
                local_double_value = atof(p_hdr_fault_info->items[i].value);
            }
            // 非float数需转换成整形
            else
            {
                local_double_value = atol(p_hdr_fault_info->items[i].value);
            }

            local_float_value = local_double_value;
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++)
                temp[3+j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float_value)+4-1-j);
            
            // 绝对时间
            temp[7] = 14;             // GDD.TYPE 七个8位位组的二进制时间
            temp[8] = 7;              // GDD.SIZE
            temp[9] = 1;              // GDD.NUM
            temp[10] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[11] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[12] = local_tm0.tm_min;
            temp[13] = local_tm0.tm_hour;
            temp[14] = local_tm0.tm_mday;
            temp[15] = local_tm0.tm_mon+1;
            if(local_tm0.tm_year >= 100)
            {
                temp[16] = local_tm0.tm_year-100;
            }
            else
            {
                temp[16] = local_tm0.tm_year;
            }
            
            // 故障序号
            temp[17] = 3;             // GDD.TYPE 无符号整数
            temp[18] = 2;             // GDD.SIZE
            temp[19] = 1;             // GDD.NUM

            local_fan = p_wave_content->wave_fan[0].fan;

            temp[20] = LSB(local_fan);
            temp[21] = MSB(local_fan);
            
            memcpy(temp_buf+buf_size,temp,22);
            buf_size += 22;
        }
        else if(strchr(p_format, 's') != NULL)
        {
            if(pIec103->fault_info_description[lv_item_index]->list_num == 0)            
            {                
                // 故障相别
                local_asdu10_b.gdd_type = 23;             // 类型为数据结构
                local_asdu10_b.gdd_size = 19;
                local_asdu10_b.gdd_num = 1;

                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                temp[0] = 1;              // GDD.TYPE ASCII8位码
                temp[1] = 1;              // GDD.SIZE
                temp[2] = 1;              // GDD.NUM

                temp[3] = 0;
                if (NULL != strchr(p_hdr_fault_info->items[i].value, 'L')) // 相别采用L1L2L3N的表达方式
                {
                    if (NULL != strchr(p_hdr_fault_info->items[i].value, '1'))
                    {
                        temp[3] |= 0x01;
                    }
                    if (NULL != strchr(p_hdr_fault_info->items[i].value, '2'))
                    {
                        temp[3] |= 0x02;
                    }
                    if (NULL != strchr(p_hdr_fault_info->items[i].value, '3'))
                    {
                        temp[3] |= 0x04;
                    }
                }
                else
                {
                    if (NULL != strchr(p_hdr_fault_info->items[i].value, 'A'))
                    {
                        temp[3] |= 0x01;
                    }
                    if (NULL != strchr(p_hdr_fault_info->items[i].value, 'B'))
                    {
                        temp[3] |= 0x02;
                    }
                    if (NULL != strchr(p_hdr_fault_info->items[i].value, 'C'))
                    {
                        temp[3] |= 0x04;
                    }
                }
                if (NULL != strchr(p_hdr_fault_info->items[i].value, 'N'))
                {
                    temp[3] |= 0x08;
                }

                // 绝对时间
                temp[4] = 14;             // GDD.TYPE 七个8位位组的二进制时间
                temp[5] = 7;              // GDD.SIZE
                temp[6] = 1;              // GDD.NUM
                temp[7] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                temp[8] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                temp[9] = local_tm0.tm_min;
                temp[10] = local_tm0.tm_hour;
                temp[11] = local_tm0.tm_mday;
                temp[12] = local_tm0.tm_mon+1;
                if(local_tm0.tm_year >= 100)
                {
                    temp[13] = local_tm0.tm_year-100;
                }
                else
                {
                    temp[13] = local_tm0.tm_year;
                }
                
                // 故障序号
                temp[14] = 3;             // GDD.TYPE 无符号整数
                temp[15] = 2;             // GDD.SIZE
                temp[16] = 1;             // GDD.NUM

                local_fan = p_wave_content->wave_fan[0].fan;

                temp[17] = LSB(local_fan);
                temp[18] = MSB(local_fan);
                
                memcpy(temp_buf+buf_size,temp,19);
                buf_size += 19;
            }
            else
            {
                // 枚举字符串
                value_len = strlen(p_hdr_fault_info->items[i].value);
                if(value_len > 63) value_len = 63;
                value_len++;              // 预留位置给'\0'
                
                local_asdu10_b.gdd_type = 207;            // 类型改为207
                local_asdu10_b.gdd_size = 51;
                local_asdu10_b.gdd_num = 1;

                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                strncpy(temp, p_hdr_fault_info->items[i].value, 40);

                // 相对时间
                temp[40] = 0;
                temp[41] = 0;

                // 绝对时间
                temp[42] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                temp[43] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                temp[44] = local_tm0.tm_min;
                temp[45] = local_tm0.tm_hour;
                temp[46] = local_tm0.tm_mday;
                temp[47] = local_tm0.tm_mon+1;
                if(local_tm0.tm_year >= 100)
                {
                    temp[48] = local_tm0.tm_year-100;
                }
                else
                {
                    temp[48] = local_tm0.tm_year;
                }
                
                // 故障序号
                local_fan = p_wave_content->wave_fan[0].fan;
                temp[49] = LSB(local_fan);
                temp[50] = MSB(local_fan);
                
                memcpy(temp_buf+buf_size,temp,51);
                buf_size += 51;
            }
        }
        // 数值型故障信息
        else if( (strchr(p_format, 'f') != NULL)
              || (strchr(p_format, 'u') != NULL)
              || (strchr(p_format, 'd') != NULL) )
        {
            local_asdu10_b.gdd_type = 205;            // 带相对时间七字节时标的被测值
            local_asdu10_b.gdd_size = 15;
            local_asdu10_b.gdd_num = 1;

            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);
            
            // float直接输出
            if(strchr(p_format, 'f') != NULL)
            {
                local_double_value = atof(p_hdr_fault_info->items[i].value);
            }
            // 非float数需转换成整形
            else
            {
                local_double_value = atol(p_hdr_fault_info->items[i].value);
            }

            local_float_value = local_double_value;
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++)
                temp[j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float_value)+4-1-j);

            // 相对时间
            temp[4] = 0;
            temp[5] = 0;
            // 故障序号
            if(dp->special_103_type & PT103_GDWK)   // 广东稳控103的动作SOE使用NOF标识
            {    
                local_fan = p_wave_content->nof;
            }
            else
            {
                local_fan = p_wave_content->wave_fan[0].fan;
            }
            temp[6] = LSB(local_fan);
            temp[7] = MSB(local_fan);
            // 绝对时间
            temp[8] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[9] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[10] = local_tm0.tm_min;
            temp[11] = local_tm0.tm_hour;
            temp[12] = local_tm0.tm_mday;
            temp[13] = local_tm0.tm_mon+1;
            if(local_tm0.tm_year >= 100)
            {
                temp[14] = local_tm0.tm_year-100;
            }
            else
            {
                temp[14] = local_tm0.tm_year;
            }
            
            memcpy(temp_buf+buf_size,temp,15);
            buf_size += 15;
        }
        // 其它故障信息按字符串处理
        else
        {
            value_len = strlen(p_hdr_fault_info->items[i].value);
            if(value_len > 63) value_len = 63;
            value_len++;              // 预留位置给'\0'

            local_asdu10_b.gdd_type = 207;            // 类型改为207
            local_asdu10_b.gdd_size = 51;
            local_asdu10_b.gdd_num = 1;

            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);

            strncpy(temp, p_hdr_fault_info->items[i].value, 40);

            // 相对时间
            temp[40] = 0;
            temp[41] = 0;

            // 绝对时间
            temp[42] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[43] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[44] = local_tm0.tm_min;
            temp[45] = local_tm0.tm_hour;
            temp[46] = local_tm0.tm_mday;
            temp[47] = local_tm0.tm_mon+1;
            if(local_tm0.tm_year >= 100)
            {
                temp[48] = local_tm0.tm_year-100;
            }
            else
            {
                temp[48] = local_tm0.tm_year;
            }

            // 故障序号
            local_fan = p_wave_content->wave_fan[0].fan;
            temp[49] = LSB(local_fan);
            temp[50] = MSB(local_fan);

            memcpy(temp_buf+buf_size,temp,51);
            buf_size += 51;
        }
            
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: genrtFaultInfoSpon
//      Input:
//     Output: 
//     Return: void
//Description: 组织突发故障信息或响应历史报文查询
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     Liuwei        2010-09-19 22:45   故障信息突发上送从原genrtRptSpon函数中分离出来
//     houxd         2015-07-16 20:45   故障信息按照会议纪要，字符串型的内容采用207数据结构上送，故障相别保留原有形式。
//                                      显示格式是“%s”同时又不是列表型的即认为是相别类，其余认为是字符串类。
//--------------------------------------------------------------------------------
int genrtFaultInfoSpon(APP103 *dp, Uint16 rpt_no)
{
    int i;
    Uint16 start_addr,wave_addr=0;
    WAVE_FILE *p_wave_file;
    HDR_FAULTINFO *lv_p_hdr_fault_info=NULL;

    if(dp->active==0) return -1;       // 对于突发报文来说,本判断放在本函数,而不是放在如tripRptUpdateProcess里,是为了使如*(dp->p_sram_103_trip_addr)等指针可以增加
    
    if(pIec103->fault_info_ctrl_num == 0) return 0;            // 未配置故障信息时直接返回

    if( pIec103->mon_block_state && (dp->is_uapc_debug==0) && (rpt_no==0xFFFF) ) return -1;
         
    if( pIec103->rpt_form_in_item || *(pIec103->p_comm_test_enable) ) return -1;  // 按条传送或通讯传动时不上送故障信息

    if( (rpt_no == 0xFFFF) || (rpt_no < 5000) )     // 搜索原始存储区域
    {
        p_wave_file = pIec103->sram_wave_file;
    }
    else                                            // 搜索历史锁存区域
    {
        p_wave_file = pIec103->sram_wave_lock_file; 
    }
        
    if(rpt_no != 0xFFFF)
    {
        if(p_wave_file->header.wave_gate==p_wave_file->header.wave_num)
            start_addr = p_wave_file->header.wave_addr;
        else
            start_addr = (p_wave_file->header.wave_addr-p_wave_file->header.wave_gate)
                        &(p_wave_file->header.wave_num-1);
        for(i=0;i<p_wave_file->header.wave_gate;i++)
        {
            wave_addr = (start_addr+i)&(p_wave_file->header.wave_num-1);
            if(p_wave_file->content[wave_addr].fault_rpt_no==rpt_no) break;
        }
        if(i==p_wave_file->header.wave_gate) return -1;
    }
    else
    {
        wave_addr = *(dp->p_sram_103_nof_addr);
    }


    if(p_wave_file->content[wave_addr].history_fault_info_flag) return 0;      
    // houxd add, 2015-06-18 故障信息CRC不通过即不解析

    // 整组动作报文同时上送故障信息，浙江\华东103在app103ZJ.c里处理
    if(dp->special_103_type & PT103_HD)
    {
        hdSponSendEventFaultInfo(dp,&p_wave_file->content[wave_addr],rpt_no);
    }
    else if((dp->special_103_type & PT103_ZJ) == 0)
    {
        lv_p_hdr_fault_info = malloc(sizeof(HDR_FAULTINFO) + sizeof(FAULT_ITEM) * (pIec103->fault_info_refer_table->num - 1));
        if (NULL == lv_p_hdr_fault_info)
        {
            PRINT_ERR_IEC103("lv_p_hdr_fault_info calloc failed");
            return -1;
        }
        lv_p_hdr_fault_info->max_num = pIec103->fault_info_refer_table->num;
        sponSendEventFaultInfo(dp, &p_wave_file->content[wave_addr], lv_p_hdr_fault_info, rpt_no);
        free(lv_p_hdr_fault_info);
        lv_p_hdr_fault_info = NULL;
    }
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: genrtNonTripRptSpon
//      Input:
//     Output: 
//     Return: void
//Description: 组织突发非动作报文 [0->1 1->0] 或响应历史报文查询
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     Liuwei          2012-03-03         突发非动作报文从原genrtRptSpon函数分离
//--------------------------------------------------------------------------------
int genrtNonTripRptSpon(APP103 *dp,Uint8 type,Uint16 rpt_no)
{
    Uint32 new_time_val_s;
    Uint16 new_time_val_ms;
    struct tm local_tm;
    time_t local_time_t;
    DATATYPE18 local_datatype18;
    EVENT_FILE *sram_event_file=0;
    Uint16 sram_rpt_num=0,max_item_num=0,rpt_addr=0,start_addr;
    Uint16 rpt_gate,rpt_gate_min,rpt_gate_max;
    DATATYPE203 local_datatype203;
    Uint8 *p_fun_value=0,*p_inf_value=0;
    Uint16 *p_gin_value=0;
    Uint32 local_loop_num=0;
    EVENT_CONTENT *p_event_rpt=NULL;
    int i;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    ASDU1 local_asdu1;    
    ASDU40 local_asdu40;
    ASDU41 local_asdu41;
    int buf_size=0;
    char temp_buf[256];
    Uint8 *p_ctrl_value;
    DESCRIPTION **pp_signal_desc;
    
    if((type!=RPT_SELFSUPERV) && (type!=RPT_BINCHG) && (type!=RPT_RUN)) return -1;
    
    if((type==RPT_RUN) && ((dp->is_uapc_debug==0) || (dp->mode_103))) return -1;
    
    if(dp->active == 0) return -1;       // 对于突发报文来说,本判断放在本函数,而不是放在如tripRptUpdateProcess里,是为了使如*(dp->p_sram_103_trip_addr)等指针可以增加
    
    if( pIec103->mon_block_state && (dp->is_uapc_debug == 0) && (rpt_no == 0xFFFF) ) return -1;

    // 自检报文直接从SRAM中读取
    if(type==RPT_SELFSUPERV)
    {
        if(rpt_no==0xFFFF)
            rpt_addr = *(dp->p_sram_103_selfsuperv_addr);

        sram_event_file = pIec103->sram_selfsuperv_file;
        sram_rpt_num = pIec103->sram_selfsuperv_file->header.rpt_num;
        max_item_num = pIec103->selfsuperv_refer_table->num;
        p_fun_value = pIec103->p_selfsuperv_fun_value;
        p_inf_value = pIec103->p_selfsuperv_inf_value;
        p_gin_value = pIec103->p_selfsuperv_gin_value;
        p_ctrl_value = pIec103->p_selfsuperv_ctrl_value;
        pp_signal_desc = pIec103->selfsuperv_description;
        local_loop_num = 1;
    }
    // 变位报文直接从SRAM中读取
    else if(type==RPT_BINCHG)
    {
        if(rpt_no==0xFFFF)
            rpt_addr = *(dp->p_sram_103_binchg_addr);

        sram_event_file = pIec103->sram_binchg_file;
        sram_rpt_num = pIec103->sram_binchg_file->header.rpt_num;
        max_item_num = pIec103->binchg_refer_table->num;
        p_fun_value = pIec103->p_binchg_fun_value;
        p_inf_value = pIec103->p_binchg_inf_value;
        p_gin_value = pIec103->p_binchg_gin_value;
        p_ctrl_value = pIec103->p_binchg_ctrl_value;
        pp_signal_desc = pIec103->binchg_description;
        local_loop_num = 1;
    }
    // 运行报文直接从SRAM中读取，并仅在调试工具召唤时上送
    else   // (type==RPT_RUN)
    {
        if(rpt_no==0xFFFF)
            return -1;

        sram_event_file = pIec103->sram_run_file;
        sram_rpt_num = pIec103->sram_run_file->header.rpt_num;
        max_item_num = pIec103->run_refer_table->num;
        p_gin_value = pIec103->p_run_gin_value;
        p_ctrl_value = pIec103->p_run_ctrl_value;
        pp_signal_desc = pIec103->run_description;
        local_loop_num = 1;
    }
    
    // 调试工具主动召唤自检变位时按照nof上送（在调试工具上显示内容和LCD一致），其它情况（包括通讯传动）按照条目上送
    if( (dp->is_uapc_debug) && (rpt_no != 0xFFFF) )
    {
        //重写local_loop_num个数
        if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
            start_addr = sram_event_file->header.rpt_addr;
        else
            start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
                        &(sram_event_file->header.rpt_num-1);
        
        rpt_gate_min = start_addr;
        for(i=0;i<sram_event_file->header.rpt_gate;i++)
        {
            if(sram_event_file->content[rpt_gate_min].rpt_nof_no==rpt_no) break;
            	rpt_gate_min = (rpt_gate_min+1)&(sram_rpt_num-1);
        }
        if(i>=sram_event_file->header.rpt_gate) return -1;
        
        rpt_gate_max=rpt_gate_min;
        rpt_gate=(rpt_gate_min+1)&(sram_rpt_num-1);
        for(i=i+1;i<sram_event_file->header.rpt_gate;i++)
        {
            if(sram_event_file->content[rpt_gate].rpt_nof_no!=rpt_no) break;
            rpt_gate_max=rpt_gate;
            rpt_gate=(rpt_gate+1)&(sram_rpt_num-1);
        }
        local_loop_num = (sram_rpt_num+rpt_gate_max-rpt_gate_min+1)%sram_rpt_num;
        
        //分配内存
        p_event_rpt = (EVENT_CONTENT *)calloc(local_loop_num,sizeof(EVENT_CONTENT));
        if(p_event_rpt==NULL) return -1;

        for(i=0;i<local_loop_num;i++)
        {
            memcpy(p_event_rpt+i,(const char*)&sram_event_file->content[(rpt_gate_min+i)&(sram_rpt_num-1)],sizeof(EVENT_CONTENT));
        }
    }
    else
    {
        if(rpt_no != 0xFFFF)
        {
            if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
                start_addr = sram_event_file->header.rpt_addr;
            else
                start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
                            &(sram_event_file->header.rpt_num-1);
            for(i=0;i<sram_event_file->header.rpt_gate;i++)
            {
                rpt_addr = (start_addr+i)&(sram_rpt_num-1);
                if(sram_event_file->content[rpt_addr].rpt_item_no==rpt_no) break;
            }
            if(i>=sram_event_file->header.rpt_gate) return -1;
        }
        
        p_event_rpt = (EVENT_CONTENT *)calloc(1,sizeof(EVENT_CONTENT));
        if(p_event_rpt==NULL) return -1;

        memcpy(p_event_rpt,(const char*)&sram_event_file->content[rpt_addr],sizeof(EVENT_CONTENT));
    }
    
    // 若是按次报文，则循环多次；按条报文及其他报文只循环一次
    for(i=0;i<local_loop_num;i++)
    {
        if (p_event_rpt[i].item_index >= max_item_num) continue;     // 防错处理
        if (p_ctrl_value[p_event_rpt[i].item_index]==0) continue;
        
        // 形成七个八位位组时间
        new_time_val_s  = p_event_rpt[i].rpt_time_s;
        new_time_val_ms = p_event_rpt[i].rpt_time_ms;
        local_time_t = new_time_val_s;
        localtime_r(&local_time_t, &local_tm);

        if (p_event_rpt[i].utc_leap_s && (local_tm.tm_sec==0))      // 只有在0S的时候才处理
        {
            new_time_val_s  = p_event_rpt[i].rpt_time_s - 1;
            new_time_val_ms = p_event_rpt[i].rpt_time_ms;
            local_time_t = new_time_val_s;
            localtime_r(&local_time_t, &local_tm);
            local_tm.tm_sec = 60;                                   // 秒减一后，分钟等自动回朔，秒强制置60，其他保持原有数据
        }

        buf_size = 0;

        // 标准103 且 是突发报文
        if( dp->mode_103 && (rpt_no==0xFFFF) ) 
        {
            if ((pIec103->p_binchg_com_ctrl_value[p_event_rpt[i].item_index]) && (type==RPT_BINCHG))
            {
                local_asdu40.type = 0x28;
                local_asdu40.vsq = IEC103_VSQ;
                local_asdu40.cot = 1;
                local_asdu40.com_addr = dp->addr;
                local_asdu40.fun = p_fun_value[p_event_rpt[i].item_index];
                local_asdu40.inf = p_inf_value[p_event_rpt[i].item_index];
                local_asdu40.siq = p_event_rpt[i].value&0x01;
                local_asdu40.sin = 0;

                memcpy(temp_buf+buf_size,&local_asdu40,sizeof(ASDU40));
                buf_size += sizeof(ASDU40);

                addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);

                buf_size = 0;

                local_asdu41.type = 0x29;
                local_asdu41.vsq = IEC103_VSQ;
                local_asdu41.cot = 1;
                local_asdu41.com_addr = dp->addr;
                local_asdu41.fun = p_fun_value[p_event_rpt[i].item_index];
                local_asdu41.inf = p_inf_value[p_event_rpt[i].item_index];
                local_asdu41.siq = p_event_rpt[i].value&0x01;
                local_asdu41.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_asdu41.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_asdu41.f_time.minu = local_tm.tm_min;
                local_asdu41.f_time.hour = local_tm.tm_hour;
                local_asdu41.sin = 0;

                memcpy(temp_buf+buf_size,&local_asdu41,sizeof(ASDU41));
                buf_size += sizeof(ASDU41);
            }
            else
            {
                local_asdu1.type = 0x01;
                local_asdu1.vsq = IEC103_VSQ;
                local_asdu1.cot = 1;
                local_asdu1.com_addr = dp->addr;
                local_asdu1.fun = p_fun_value[p_event_rpt[i].item_index];
                local_asdu1.inf = p_inf_value[p_event_rpt[i].item_index];
                if(    (pp_signal_desc[p_event_rpt[i].item_index])
                    && (pp_signal_desc[p_event_rpt[i].item_index]->is_dps)
                    && (type==RPT_BINCHG))
                {
                    local_asdu1.dpi = (p_event_rpt[i].value>>6)&0x03;
                }
                else
                {
                    local_asdu1.dpi = (p_event_rpt[i].value&0x01)+1;
                }
                local_asdu1.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_asdu1.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_asdu1.f_time.minu = local_tm.tm_min;
                local_asdu1.f_time.hour = local_tm.tm_hour;
                local_asdu1.sin = 0;
            
                memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
                buf_size += sizeof(ASDU1);            
            }            
        }
        // 通用分类服务
        else
        {
            local_asdu10_a.type = 0x0a;
            local_asdu10_a.vsq = IEC103_VSQ;
            
            if(dp->special_103_type & (PT103_ZJ | PT103_HD))
            {
                if(rpt_no==0xFFFF)
                    local_asdu10_a.cot = 0x1;
                else
                    local_asdu10_a.cot = 0x12;
                
                local_asdu10_a.fun = 0xfe;
                
                if(dp->special_103_type & PT103_HD)
                    local_asdu10_a.inf = 0xf1;
                else
                    local_asdu10_a.inf = 0xf4;
                
                local_asdu10_a.ngd = 0x81;
                local_asdu10_a.rii = 0xfc;
                local_asdu10_a.com_addr = 1;
            }
            else
            {
                if(rpt_no==0xFFFF)
                {
                    local_asdu10_a.cot = 1;
                    local_asdu10_a.fun = 254;
                    local_asdu10_a.inf = 244;
                    local_asdu10_a.ngd = dp->ngd_count|1;
                }
                else
                {
                    if(dp->special_103_type & PT103_GDWK)   // 广东稳控103召唤历史报文
                    {
                        local_asdu10_a.cot = 0x80;
                        local_asdu10_a.fun = 254;
                        local_asdu10_a.inf = 244;
                        local_asdu10_a.ngd = 0x81;          // 固定置后续有效帧，最后一帧依据ASDU220完成
                    }
                    else
                    {
                        local_asdu10_a.cot = COT_DBG;
                        local_asdu10_a.fun = DBG_RPTCALL;
                        local_asdu10_a.inf = 1;
                        local_asdu10_a.ngd = 0x81;          // 固定置后续有效帧，最后一帧依据空报文完成
                    }
                }
                local_asdu10_a.rii = 0;
                local_asdu10_a.com_addr = dp->addr;
            }                
            
            memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
            buf_size += sizeof(ASDU10_A);
            
            local_asdu10_b.gin_l = LSB(p_gin_value[p_event_rpt[i].item_index]);
            local_asdu10_b.gin_h = MSB(p_gin_value[p_event_rpt[i].item_index]);
            local_asdu10_b.kod = 1;

            // 调试工具或华东103规约或广东稳控103固定用203，浙江103固定用18
            // 其他非浙江103规约，如NARI103规约，不是突发报文或时标格式为1，则使用203，否则用18
            if( (dp->special_103_type & (PT103_HD | PT103_GDWK)) || (dp->is_uapc_debug) 
             || (((dp->special_103_type & PT103_ZJ)==0) && ((dp->time_103==1) || (rpt_no!=0xFFFF))) )
            {
                local_asdu10_b.gdd_type = 203;              // 带时标7字节的报文
                local_asdu10_b.gdd_size = 9;
                local_asdu10_b.gdd_num = 1;
                
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                if((type==RPT_RUN))
                    local_datatype203.dpi = 2;             // 运行报文固定置“告警”
                else
                {
                    if(    (pp_signal_desc[p_event_rpt[i].item_index])
                        && (pp_signal_desc[p_event_rpt[i].item_index]->is_dps)
                        && (type==RPT_BINCHG))
                    {
                        local_datatype203.dpi = (p_event_rpt[i].value>>6)&0x03;
                    }
                    else
                    {
                        local_datatype203.dpi = (p_event_rpt[i].value&0x01)+1;
                    }
                }
                local_datatype203.s_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_datatype203.s_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_datatype203.s_time.minu = local_tm.tm_min;
                local_datatype203.s_time.hour = local_tm.tm_hour;
                local_datatype203.s_time.date = local_tm.tm_mday;
                local_datatype203.s_time.month = local_tm.tm_mon+1;
                if(local_tm.tm_year >= 100)
                {
                    local_datatype203.s_time.year = local_tm.tm_year-100;
                }
                else
                {
                    local_datatype203.s_time.year = local_tm.tm_year;
                }
                
                if((dp->is_uapc_debug) || (dp->is_recorder_console))
                {
                    // DPI高4位为报文序号8~11位
                    local_datatype203.dpi |= ((p_event_rpt[i].rpt_nof_no>>4)&0x00F0);
                    // SIN为报文序号0~7位
                    local_datatype203.sin = p_event_rpt[i].rpt_nof_no&0x00FF;
                }
                else
                    local_datatype203.sin = 0;
                
                memcpy(temp_buf+buf_size,&local_datatype203,sizeof(DATATYPE203));
                buf_size += sizeof(DATATYPE203);
            }
            // 如果是485A或485B,则使用18
            else
            {
                local_asdu10_b.gdd_type = 18;                   // 带时标4字节的报文
                local_asdu10_b.gdd_size = 6;
                local_asdu10_b.gdd_num = 1;
                
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                if((type==RPT_RUN))
                    local_datatype18.dpi = 2;             // 运行报文固定置“告警”
                else
                {
                    if(    (pp_signal_desc[p_event_rpt[i].item_index])
                        && (pp_signal_desc[p_event_rpt[i].item_index]->is_dps)
                        && (type==RPT_BINCHG))
                    {
                        local_datatype18.dpi = (p_event_rpt[i].value>>6)&0x03;
                    }
                    else
                    {
                        local_datatype18.dpi = (p_event_rpt[i].value&0x01)+1;
                    }
                }
                local_datatype18.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_datatype18.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                local_datatype18.f_time.minu = local_tm.tm_min;
                local_datatype18.f_time.hour = local_tm.tm_hour;
                local_datatype18.sin = 0;
                
                memcpy(temp_buf+buf_size,&local_datatype18,sizeof(DATATYPE18));
                buf_size += sizeof(DATATYPE18);
            }
        }
        
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }

    free(p_event_rpt);
    p_event_rpt = NULL;

    if( ((dp->special_103_type & (PT103_ZJ | PT103_HD | PT103_GDWK)) == 0) && (rpt_no != 0xFFFF) && (dp->is_recorder_console==0))
    {
        // 发送一帧空报文，以通知UAPC_DBG后续报文数为0
        local_asdu10_a.type = 0x0a;
        local_asdu10_a.vsq = IEC103_VSQ;
        local_asdu10_a.cot = 1; //COT_DBG;
        local_asdu10_a.com_addr = dp->addr;
        local_asdu10_a.fun = 254;
        local_asdu10_a.inf = 244;
        local_asdu10_a.rii = 0;
        local_asdu10_a.ngd = 0;
        
        buf_size = 0;    
        memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size += sizeof(ASDU10_A);
        
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }
    
    return 0;
}

int genrtEwdRptSpon(APP103 *dp,Uint8 type,Uint16 rpt_no) 
{
    Uint32 new_time_val_s;
    Uint16 new_time_val_ms;
    struct tm local_tm;
    time_t local_time_t;
    DATATYPE18 local_datatype18;
    EVENT_WITH_DATA_FILE *sram_event_file=0;
    Uint16 sram_rpt_num=0,max_item_num=0,rpt_addr=0,start_addr;
    Uint16 rpt_gate,rpt_gate_min,rpt_gate_max;
    DATATYPE203 local_datatype203;
    //Uint8 *p_fun_value=0,*p_inf_value=0; // 消除cgel not used告警
    Uint16 *p_gin_value=0;
    Uint32 local_loop_num=0,len;
    EVENT_WITH_DATA_CONTENT *p_event_rpt=NULL;
    int i,j,k;
    ASDU100_A local_asdu100_a;
    ASDU100_B local_asdu100_b;
    int buf_size=0;
    char temp_buf[256];
    Uint8 *p_ctrl_value;
    Uint8 item_cnt,dpi_flag;
    IN_VALUE lv_in_value;
    int local_int_value=0;
    float local_float_value=0;
    double local_double_value=0;
    char lv_data_value[64];
    Uint32 const *lv_p_data;
    DESCRIPTION *p_signal_desc;
    DESCRIPTION **pp_signal_desc;
    //DATATYPE19 local_datatype19;
    //DATATYPE204 local_datatype204;

    if(type!=RPT_EWD)  return -1;

    if(dp->active == 0) return -1;       // 对于突发报文来说,本判断放在本函数,而不是放在如tripRptUpdateProcess里,是为了使如*(dp->p_sram_103_trip_addr)等指针可以增加

    if( pIec103->mon_block_state && (dp->is_uapc_debug == 0) && (rpt_no == 0xFFFF) ) return -1;

    if ((pIec103->ewd_refer_table==NULL) || (pIec103->ewd_refer_table->num==0)) return -1;

    dp->ngd_count = 0;

    // 带值报文直接从SRAM中读取
    if(rpt_no==0xFFFF)
        rpt_addr = *(dp->p_sram_103_ewd_addr);

    sram_event_file = pIec103->sram_ewd_file;
    sram_rpt_num = pIec103->sram_ewd_file->header.rpt_num;
    max_item_num = pIec103->ewd_refer_table->num;
    //p_fun_value = pIec103->p_ewd_fun_value; // 消除cgel not used告警
    //p_inf_value = pIec103->p_ewd_inf_value;
    p_gin_value = pIec103->p_ewd_gin_value;
    p_ctrl_value = pIec103->p_ewd_ctrl_value;
    pp_signal_desc = pIec103->ewd_description;
    local_loop_num = 1;

    // 调试工具主动召唤自检变位时按照nof上送（在调试工具上显示内容和LCD一致），其它情况（包括通讯传动）按照条目上送
    if( (dp->is_uapc_debug) && (rpt_no != 0xFFFF) )
    {
        //重写local_loop_num个数
        if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
            start_addr = sram_event_file->header.rpt_addr;
        else
            start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
            &(sram_event_file->header.rpt_num-1);

        rpt_gate_min = start_addr;
        for(i=0;i<sram_event_file->header.rpt_gate;i++)
        {
            if(sram_event_file->content[rpt_gate_min].rpt_nof_no==rpt_no) break;
            rpt_gate_min = (rpt_gate_min+1)&(sram_rpt_num-1);
        }
        if(i>=sram_event_file->header.rpt_gate) return -1;

        rpt_gate_max=rpt_gate_min;
        rpt_gate=(rpt_gate_min+1)&(sram_rpt_num-1);
        for(i=i+1;i<sram_event_file->header.rpt_gate;i++)
        {
            if(sram_event_file->content[rpt_gate].rpt_nof_no!=rpt_no) break;
            rpt_gate_max=rpt_gate;
            rpt_gate=(rpt_gate+1)&(sram_rpt_num-1);
        }
        local_loop_num = (sram_rpt_num+rpt_gate_max-rpt_gate_min+1)%sram_rpt_num;

        //分配内存
        p_event_rpt = (EVENT_WITH_DATA_CONTENT *)calloc(local_loop_num,sizeof(EVENT_WITH_DATA_CONTENT));
        if(p_event_rpt==NULL) return -1;

        for(i=0;i<local_loop_num;i++)
        {
            memcpy(p_event_rpt+i,(const char*)&sram_event_file->content[(rpt_gate_min+i)&(sram_rpt_num-1)],sizeof(EVENT_WITH_DATA_CONTENT));
        }
    }
    else
    {
        if(rpt_no != 0xFFFF)
        {
            if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
                start_addr = sram_event_file->header.rpt_addr;
            else
                start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
                &(sram_event_file->header.rpt_num-1);
            for(i=0;i<sram_event_file->header.rpt_gate;i++)
            {
                rpt_addr = (start_addr+i)&(sram_rpt_num-1);
                if(sram_event_file->content[rpt_addr].rpt_item_no==rpt_no) break;
            }
            if(i>=sram_event_file->header.rpt_gate) return -1;
        }

        p_event_rpt = (EVENT_WITH_DATA_CONTENT *)calloc(1,sizeof(EVENT_WITH_DATA_CONTENT));
        if(p_event_rpt==NULL) return -1;

        memcpy(p_event_rpt,(const char*)&sram_event_file->content[rpt_addr],sizeof(EVENT_WITH_DATA_CONTENT));
    }

    // 若是按次报文，则循环多次；按条报文及其他报文只循环一次
    for(i=0;i<local_loop_num;i++)
    {
        if (p_event_rpt[i].item_index >= max_item_num) continue;     // 防错处理
        if (p_ctrl_value[p_event_rpt[i].item_index]==0) continue;

        // 形成七个八位位组时间
        new_time_val_s  = p_event_rpt[i].rpt_time_s;
        new_time_val_ms = p_event_rpt[i].rpt_time_ms;
        local_time_t = new_time_val_s;
        localtime_r(&local_time_t, &local_tm);

        buf_size = 0;
        item_cnt = 0;

        local_asdu100_a.type = 0x064;
        local_asdu100_a.vsq = IEC103_VSQ;

        if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        {
            if(rpt_no==0xFFFF)
                local_asdu100_a.cot = 0x1;
            else
                local_asdu100_a.cot = 0x12;

            local_asdu100_a.fun = 0xfe;

            if(dp->special_103_type & PT103_HD)
                local_asdu100_a.inf = 0xf1;
            else
                local_asdu100_a.inf = 0xf4;

            local_asdu100_a.rii = 0;
            local_asdu100_a.com_addr = 1;
        }
        else
        {
            if(rpt_no==0xFFFF)
            {
                local_asdu100_a.cot = 1;
                local_asdu100_a.fun = 254;
                local_asdu100_a.inf = 244;
            }
            else
            {
                if(dp->special_103_type & PT103_GDWK)   // 广东稳控103召唤历史报文
                {
                    local_asdu100_a.cot = 0x80;
                    local_asdu100_a.fun = 254;
                    local_asdu100_a.inf = 244;
                }
                else
                {
                    local_asdu100_a.cot = COT_DBG;
                    local_asdu100_a.fun = DBG_RPTCALL;
                    local_asdu100_a.inf = 1;
                }
            }
            
            local_asdu100_a.rii = 0;
            local_asdu100_a.com_addr = dp->addr;
        }                
        
        //memcpy(temp_buf+buf_size,&local_asdu100_a,sizeof(ASDU100_A));
        buf_size += sizeof(ASDU100_A);

        local_asdu100_b.gin_l = LSB(p_gin_value[p_event_rpt[i].item_index]);
        local_asdu100_b.gin_h = MSB(p_gin_value[p_event_rpt[i].item_index]);
        local_asdu100_b.kod = 1;

        item_cnt++;

        // 调试工具或华东103规约或广东稳控103固定用203，浙江103固定用18
        // 其他非浙江103规约，如NARI103规约，不是突发报文或时标格式为1，则使用203，否则用18
        if( (dp->special_103_type & (PT103_HD | PT103_GDWK)) || (dp->is_uapc_debug) 
            || (((dp->special_103_type & PT103_ZJ)==0) && ((dp->time_103==1) || (rpt_no!=0xFFFF))) )
        {
            local_asdu100_b.gdd_type = 203;              // 带时标7字节的报文
            local_asdu100_b.gdd_size = 9;
            local_asdu100_b.gdd_num = 1;

            memcpy(temp_buf+buf_size,&local_asdu100_b,sizeof(ASDU100_B));
            buf_size += sizeof(ASDU100_B);

            if(    (pp_signal_desc[p_event_rpt[i].item_index])
                && (pp_signal_desc[p_event_rpt[i].item_index]->is_dps))
            {
                local_datatype203.dpi = (p_event_rpt[i].value>>6)&0x03;
            }
            else
            {
                local_datatype203.dpi = (p_event_rpt[i].value&0x01)+1;
            }
            if (local_datatype203.dpi == 0x02)
            {
                dpi_flag = 1;
            } 
            else
            {
                dpi_flag = 0;
            }
            local_datatype203.s_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
            local_datatype203.s_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
            local_datatype203.s_time.minu = local_tm.tm_min;
            local_datatype203.s_time.hour = local_tm.tm_hour;
            local_datatype203.s_time.date = local_tm.tm_mday;
            local_datatype203.s_time.month = local_tm.tm_mon+1;
            if(local_tm.tm_year >= 100)
            {
                local_datatype203.s_time.year = local_tm.tm_year-100;
            }
            else
            {
                local_datatype203.s_time.year = local_tm.tm_year;
            }

            if((dp->is_uapc_debug) || (dp->is_recorder_console))
            {
                // DPI高4位为报文序号8~11位
                local_datatype203.dpi |= ((p_event_rpt[i].rpt_nof_no>>4)&0x00F0);
                // SIN为报文序号0~7位
                local_datatype203.sin = p_event_rpt[i].rpt_nof_no&0x00FF;
            }
            else
                local_datatype203.sin = 0;

            memcpy(temp_buf+buf_size,&local_datatype203,sizeof(DATATYPE203));
            buf_size += sizeof(DATATYPE203);
        }
        // 如果是485A或485B,则使用18
        else
        {
            local_asdu100_b.gdd_type = 18;                   // 带时标4字节的报文
            local_asdu100_b.gdd_size = 6;
            local_asdu100_b.gdd_num = 1;

            memcpy(temp_buf+buf_size,&local_asdu100_b,sizeof(ASDU100_B));
            buf_size += sizeof(ASDU100_B);

            if(    (pp_signal_desc[p_event_rpt[i].item_index])
                && (pp_signal_desc[p_event_rpt[i].item_index]->is_dps))
            {
                local_datatype18.dpi = (p_event_rpt[i].value>>6)&0x03;
            }
            else
            {
                local_datatype18.dpi = (p_event_rpt[i].value&0x01)+1;
            }
            if (local_datatype18.dpi == 0x02)
            {
                dpi_flag = 1;
            } 
            else
            {
                dpi_flag = 0;
            }
            local_datatype18.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
            local_datatype18.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
            local_datatype18.f_time.minu = local_tm.tm_min;
            local_datatype18.f_time.hour = local_tm.tm_hour;
            local_datatype18.sin = 0;

            memcpy(temp_buf+buf_size,&local_datatype18,sizeof(DATATYPE18));
            buf_size += sizeof(DATATYPE18);
        }

        // 带值报文相关的关联值信息
        if ((pIec103->ewd_data_refer_table !=NULL) && (pIec103->ewd_data_refer_table->num) && (dpi_flag))
        { 
            if (p_event_rpt[i].associated_num > 8)
            {
                PRINT_ERR_IEC103("associated_num is larger than 8");
                free(p_event_rpt);
                p_event_rpt = NULL;
                return -1;
            }
            for(j=0; j<p_event_rpt[i].associated_num; j++)
            {
                if (p_event_rpt[i].associated_index[j] >= pIec103->ewd_data_refer_table->num)
                {
                    PRINT_ERR_IEC103("associated_index in SRAM is larger than refer table num");
                    free(p_event_rpt);
                    p_event_rpt = NULL;
                    return -1;
                }
                if (pIec103->p_ewd_data_ctrl_value[p_event_rpt[i].associated_index[j]] == 0)
                {
                    continue;
                }
                item_cnt++;

                local_asdu100_b.gin_l = LSB(pIec103->p_ewd_data_gin_value[p_event_rpt[i].associated_index[j]]);
                local_asdu100_b.gin_h = MSB(pIec103->p_ewd_data_gin_value[p_event_rpt[i].associated_index[j]]);
                local_asdu100_b.kod = 1;

                local_asdu100_b.gdd_type = pIec103->gs_data_103[pIec103->p_ewd_data_gs_data_103_index[p_event_rpt[i].associated_index[j]]].type;
                local_asdu100_b.gdd_size = pIec103->gs_data_103[pIec103->p_ewd_data_gs_data_103_index[p_event_rpt[i].associated_index[j]]].size;
                local_asdu100_b.gdd_num = pIec103->gs_data_103[pIec103->p_ewd_data_gs_data_103_index[p_event_rpt[i].associated_index[j]]].num;

                memcpy(temp_buf+buf_size,&local_asdu100_b,sizeof(ASDU100_B));
                buf_size += sizeof(ASDU100_B);

                len = local_asdu100_b.gdd_size*local_asdu100_b.gdd_num;

                p_signal_desc = pIec103->p_ewd_data_desc[p_event_rpt[i].associated_index[j]];
                lv_in_value = p_event_rpt[i].associated_data[j];

                switch(local_asdu100_b.gdd_type)
                {
                case 0x02:                                          // 成组8位串
                case 0x03:                                          // 无符号整数
                case 0x04:                                          // 有符号整数
                case 0x07:                                          // R32.23短实数
                    if(p_signal_desc->type == FLOAT_TYPE)
                    {
                        local_float_value = lv_in_value.f_value;
                        if(p_signal_desc->config.d_float.prm>1e-3)
                            local_float_value = local_float_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                        if( strcmp(p_signal_desc->unit,mS_str)==0 )
                            local_float_value /= 1000.0;

                        lv_p_data = (Uint32 const *)(&local_float_value);
                        for(k=0;k<len;k++)
                            lv_data_value[k] = (*lv_p_data >> (k * 8)) & 0xff;
                    }
                    else
                    {
                        if(p_signal_desc->type == BITS_TYPE)
                            local_int_value = ((Uint8)lv_in_value.c_value) & 0x01;
                        else if(p_signal_desc->type == INT8_TYPE)
                        {
                            if( p_signal_desc->is_unsigned
                                || strchr(p_signal_desc->format,'u')
                                || strchr(p_signal_desc->format,'x')
                                || strchr(p_signal_desc->format,'X')
                                || strchr(p_signal_desc->format,'o') )
                                local_int_value = (Uint8)lv_in_value.c_value;
                            else
                                local_int_value = (char)lv_in_value.c_value;
                        }
                        else if(p_signal_desc->type == INT16_TYPE)
                        {
                            if( p_signal_desc->is_unsigned
                                || strchr(p_signal_desc->format,'u')
                                || strchr(p_signal_desc->format,'x')
                                || strchr(p_signal_desc->format,'X')
                                || strchr(p_signal_desc->format,'o') )
                                local_int_value = (Uint16)lv_in_value.i_value;
                            else
                                local_int_value = (int16)lv_in_value.i_value;
                        }
                        else if(p_signal_desc->type == INT32_TYPE)
                        {
                            if( p_signal_desc->is_unsigned
                                || strchr(p_signal_desc->format,'u')
                                || strchr(p_signal_desc->format,'x')
                                || strchr(p_signal_desc->format,'X')
                                || strchr(p_signal_desc->format,'o') )
                                local_int_value = (Uint32)lv_in_value.l_value;
                            else
                                local_int_value = (int32)lv_in_value.l_value;
                        }
                        else 
                            local_int_value = 0;

                        local_float_value = local_int_value;
                        if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                        {
                            local_double_value = local_int_value;
                            local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                            if( strcmp(p_signal_desc->unit,mS_str)==0 )
                                local_float_value /= 1000.0;
                            local_int_value = local_float_value;
                        }

                        // 短实数类型使用float上送,其他使用int上送
                        if (0x07 == local_asdu100_b.gdd_type)
                        {
                            lv_p_data = (Uint32 const *)(&local_float_value);
                            for (k = 0; k < len; k++)
                            {
                                lv_data_value[k] = (*lv_p_data >> (k * 8)) & 0xff;
                            }
                        }
                        else
                        {
                            for (k = 0; k < len; k++)
                            {
                                lv_data_value[k] = (((int)local_int_value) >> (k * 8)) & 0xff;
                            }
                        }
                    }
                    break;
                default:
                    free(p_event_rpt);
                    p_event_rpt = NULL;
                    return -1;
                }

                memcpy(temp_buf+buf_size,lv_data_value,len);
                buf_size += len;
            }
        }

        if (i == (local_loop_num-1))
        {
            local_asdu100_a.ngd = 0x00 | dp->ngd_count;     // 固定置后续有效帧，最后一帧依据空报文完成
        } 
        else
        {
            local_asdu100_a.ngd = 0x80 | dp->ngd_count;     // 固定置后续有效帧，最后一帧依据空报文完成
        }
        local_asdu100_a.ngd |= item_cnt;
        dp->ngd_count ^= 0x40;                          // 一位计数器翻转

        memcpy(temp_buf+0,&local_asdu100_a,sizeof(ASDU100_A));

        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }

    free(p_event_rpt);
    p_event_rpt = NULL;

    return 0;
}
// 组织动作跳闸突发报文 [0->1 1->0] (在回调函数中处理,自己unit循环)
// 直流条目、通讯传动条目、非调试工具主动上送报告走该分支；
// 非传动状态、非直流条目报告下的调试工具主动上送走waveNofUpdateProcess分支；非传动状态、非直流条目、非调试工具主动上送故障信息走waveNofUpdateProcess分支
// test ok 2007-10-03
int tripRptUpdateProcess(IEC103 *dp)
{
    int i;
    Uint8 lv_comm_test_value;
    Uint16 *p_lv_sram_103_addr;
    Uint16 lv_header_rpt_addr;

    if (dp->sram_trip_file == NULL)
    {
        return 0;
    }
    
    lv_header_rpt_addr = dp->sram_trip_file->header.rpt_addr;

    lv_comm_test_value = *(dp->p_comm_test_enable);
    // 退出通讯传动，更新标志
    if( (lv_comm_test_value==0) && ((lv_comm_test_value)!=dp->comm_test_enable_old) )
    {
        dp->comm_test_enable_old = lv_comm_test_value;
    }
    
//  if( (dp->rpt_form_in_item==0) && (*(dp->p_comm_test_enable)==0) ) return 0;  // 若不是按条目(直流)上送,则不处理
    
    // 如果是进入通讯传动，则同步报文指针；防止进入通讯传动时再送一遍报文
    if( (lv_comm_test_value) && ((lv_comm_test_value)!=dp->comm_test_enable_old) )
    {
        for(i=0;i<COMM_CONNECT_MAX;i++)
        {
            *(app103[i].p_sram_103_trip_addr) = lv_header_rpt_addr;
        }
        dp->comm_test_enable_old = lv_comm_test_value;
        return 0;
    }
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        p_lv_sram_103_addr = app103[i].p_sram_103_trip_addr;

        // 加入本判断，防止意外情况103指针不停增加
        if(*p_lv_sram_103_addr == lv_header_rpt_addr)
        {
            continue;
        }

        // 监视方向闭锁，则直接同步指针
        if(dp->mon_block_state)
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }
        
        // 非传动状态、非直流条目报告下的调试工具主动上送走waveNofUpdateProcess分支
        if( (dp->rpt_form_in_item==0) && (*(dp->p_comm_test_enable)==0) && (app103[i].is_uapc_debug) )
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }

        // 若是PMU连接，则不主动上送
        if(app103[i].is_pmu_console)
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }
        
        do {
            if( (app103[i].special_103_type & PT103_ZJ) && ( (dp->rpt_form_in_item==1) || (*(dp->p_comm_test_enable)==1) ) )    // 传动状态或直流条目才按照条目报文上送浙江103”保护事件“
            {
                zjSendEventTrip(&(app103[i]),0,1,dp->sram_trip_file->content[*p_lv_sram_103_addr].rpt_item_no);
            }
            genrtTripRptSpon(&(app103[i]), RPT_TRIP, 0xFFFF, 1);      // 主动上送条目动作报文
            *p_lv_sram_103_addr = (*p_lv_sram_103_addr+1)&(dp->sram_trip_file->header.rpt_num-1);
        } while(*p_lv_sram_103_addr != lv_header_rpt_addr);
    }
    
    return 0;
}

// 组织自检出错突发报文 [0->1 1->0]
// test ok 2007-10-03
int selfsupervRptUpdateProcess(IEC103 *dp)
{
    int i;
    Uint16 *p_lv_sram_103_addr;
    Uint16 lv_header_rpt_addr;

    if (dp->sram_selfsuperv_file == NULL)
    {
        return 0;
    }

    lv_header_rpt_addr = dp->sram_selfsuperv_file->header.rpt_addr;
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        p_lv_sram_103_addr = app103[i].p_sram_103_selfsuperv_addr;

        // 加入本判断，防止意外情况103指针不停增加
        if(*p_lv_sram_103_addr == lv_header_rpt_addr) 
        {
            continue;
        }

        // 监视方向闭锁，则直接同步指针
        if(dp->mon_block_state)
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }

        // 若是PMU连接，则不主动上送
        if(app103[i].is_pmu_console) 
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }
        
        do {
            genrtNonTripRptSpon(&(app103[i]),RPT_SELFSUPERV,0xFFFF);
            *p_lv_sram_103_addr = (*p_lv_sram_103_addr+1)&(dp->sram_selfsuperv_file->header.rpt_num-1);
        } while(*p_lv_sram_103_addr != lv_header_rpt_addr);
    }

    return 0;
}

// 组织变位突发报文 [0->1 1->0]
// test ok 2007-10-03
int binchgRptUpdateProcess(IEC103 *dp)
{
    int i;
    Uint16 *p_lv_sram_103_addr;
    Uint16 lv_header_rpt_addr;

    if (dp->sram_binchg_file == NULL)
    {
        return 0;
    }

    lv_header_rpt_addr = dp->sram_binchg_file->header.rpt_addr;
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        p_lv_sram_103_addr = app103[i].p_sram_103_binchg_addr;

        // 加入本判断，防止意外情况103指针不停增加
        if(*p_lv_sram_103_addr == lv_header_rpt_addr) 
        {
            continue;
        }
		
        // 监视方向闭锁，则直接同步指针
        if(dp->mon_block_state)
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }

        // 若是PMU连接，则不主动上送
        if(app103[i].is_pmu_console) 
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
             continue;
        }

        do {
            genrtNonTripRptSpon(&(app103[i]),RPT_BINCHG,0xFFFF);
            *p_lv_sram_103_addr = (*p_lv_sram_103_addr+1)&(dp->sram_binchg_file->header.rpt_num-1);
        } while(*p_lv_sram_103_addr != lv_header_rpt_addr);
    }

    return 0;
}

// 组织带值报告突发报文 [0->1 1->0]
// test ok 2014-09-23
int ewdRptUpdateProcess(IEC103 *dp)
{
    int i;
    Uint16 *p_lv_sram_103_addr;
    Uint16 lv_header_rpt_addr;

    if ((dp->ewd_refer_table==NULL) || (dp->ewd_refer_table->num==0)) return 0;
	if (dp->sram_ewd_file==NULL) return 0;

    lv_header_rpt_addr = dp->sram_ewd_file->header.rpt_addr;
	
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
	    p_lv_sram_103_addr = app103[i].p_sram_103_ewd_addr;
		
        // 加入本判断，防止意外情况103指针不停增加
        if(*p_lv_sram_103_addr == lv_header_rpt_addr)
		{
		    continue;
		}
		
        // 监视方向闭锁，则直接同步指针
        if(dp->mon_block_state)
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }

        // 若是PMU连接，则不主动上送
        if(app103[i].is_pmu_console) 
        {
            *p_lv_sram_103_addr = lv_header_rpt_addr;
            continue;
        }

        do {
            genrtEwdRptSpon(&(app103[i]),RPT_EWD,0xFFFF);
            *p_lv_sram_103_addr = (*p_lv_sram_103_addr+1)&(dp->sram_ewd_file->header.rpt_num-1);
        } while(*p_lv_sram_103_addr != lv_header_rpt_addr);
    }

    return 0;
}

// 最新波形故障报告的NOF所包含的FAN
// test ok 2007-10-03
void nofFanFrameFormed(APP103 *dp)
{
    int local_fan_num,i,local_msec;
    Uint16 wave_addr,local_nof,local_fan;
    int buf_size=0;
    struct tm local_tm;
    time_t local_time_t;
    char temp[256];
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];
    
    if(dp->active==0) return; 

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 0x01;
    local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 254;
    local_asdu10_a.inf = 244;
    local_asdu10_a.rii = 0;
    local_asdu10_a.ngd = 0x01;
    
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);
    
    local_asdu10_b.gin_l = LSB(pIec103->fault_info_nof_fan_gin);
    local_asdu10_b.gin_h = MSB(pIec103->fault_info_nof_fan_gin);
    local_asdu10_b.kod = 1;
            
    // 此时要求pIec103->sram_wave_file->header.wave_addr-1指向的就是最新的波形指针
//    start_addr = (pIec103->sram_wave_file->header.wave_addr-1)&(pIec103->sram_wave_file->header.wave_num-1);
    wave_addr = *(dp->p_sram_103_nof_addr);
    local_fan_num = pIec103->sram_wave_file->content[wave_addr].wave_fan_num;
    
    local_asdu10_b.gdd_type = 23;             // 类型为数据结构
    local_asdu10_b.gdd_size = 18+2*local_fan_num+4;
    local_asdu10_b.gdd_num = 1;

    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    buf_size += sizeof(ASDU10_B);
    
    // 绝对时间
    local_time_t = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_s;
    local_msec = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_ms;
    localtime_r(&local_time_t, &local_tm);
    temp[0] = 14;             // GDD.TYPE 七个8位位组的二进制时间
    temp[1] = 7;              // GDD.SIZE
    temp[2] = 1;              // GDD.NUM
    temp[3] = LSB(local_tm.tm_sec*1000+local_msec);
    temp[4] = MSB(local_tm.tm_sec*1000+local_msec);
    temp[5] = local_tm.tm_min;
    temp[6] = local_tm.tm_hour;
    temp[7] = local_tm.tm_mday;
    temp[8] = local_tm.tm_mon+1;
    if(local_tm.tm_year >= 100)
    {
        temp[9] = local_tm.tm_year-100;
    }
    else
    {
        temp[9] = local_tm.tm_year;
    }
    
    // 电网故障序号
    temp[10] = 3;             // GDD.TYPE 无符号整数
    temp[11] = 2;             // GDD.SIZE
    temp[12] = 1;             // GDD.NUM
    local_nof = pIec103->sram_wave_file->content[wave_addr].nof;
    temp[13] = LSB(local_nof);
    temp[14] = MSB(local_nof);

    // 故障序号
    temp[15] = 3;             // GDD.TYPE 无符号整数
    temp[16] = 2;             // GDD.SIZE
    temp[17] = local_fan_num; // GDD.NUM
    for(i=0;i<local_fan_num;i++)
    {
        local_fan = pIec103->sram_wave_file->content[wave_addr].wave_fan[i].fan;
        temp[18+i*2] = LSB(local_fan);
        temp[19+i*2] = MSB(local_fan);
    }
    
    // 类型
    temp[20+(local_fan_num-1)*2] = 2;             // GDD.TYPE 成组8位串
    temp[21+(local_fan_num-1)*2] = 1;             // GDD.SIZE
    temp[22+(local_fan_num-1)*2] = 1;             // GDD.NUM
    temp[23+(local_fan_num-1)*2] = 0;
    
    memcpy(temp_buf+buf_size,temp,18+2*local_fan_num+4);
    buf_size += 18+2*local_fan_num+4;

    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return;
}

// ASDU23突发更新
// test ok 2007-09-27
int waveNofUpdateProcess(IEC103 *dp)
{
    int i,k;

    if (dp->sram_wave_file == NULL)
    {
        return 0;
    }
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        // 监视方向闭锁，则直接同步指针,并置波形文件已经发送标志
        if(dp->mon_block_state)
        {
            while(*(app103[i].p_sram_103_nof_addr)!=dp->sram_wave_file->header.wave_addr)
            {
                for(k=0;k<dp->sram_wave_file->content[*(app103[i].p_sram_103_nof_addr)].wave_fan_num;k++)
                {
                    dp->sram_wave_file->content[*(app103[i].p_sram_103_nof_addr)].wave_fan[k].com_port_sended |= (1<<(app103[i].port));
                }
                *(app103[i].p_sram_103_nof_addr) = (*(app103[i].p_sram_103_nof_addr)+1)&(dp->sram_wave_file->header.wave_num-1);
            }
            continue;
        }

        // 加入本判断，防止意外情况103指针不停增加
        if(*(app103[i].p_sram_103_nof_addr) == dp->sram_wave_file->header.wave_addr)
        {
            continue;
        }

        // 若是PMU连接，则不主动上送
        if(app103[i].is_pmu_console) 
        {
            *(app103[i].p_sram_103_nof_addr) = dp->sram_wave_file->header.wave_addr;
             continue;
        }

        // p_sram_103_nof_addr指针一定要增加，否则本程序会不停的被执行，并上送电网故障序号和asdu23(asdu222)
        do {
            // 报文不按条且不在通讯传动状态,按次（保护）则处理上送
            // 包含两种情况：非传动下的调试工具既上送报文也上送故障信息；后台仅上送故障信息（在genrtRptSpon里不上送报文）
            if( (dp->rpt_form_in_item==0) && (*(dp->p_comm_test_enable)==0) )
            {
                if((dp->sram_wave_file->content[*(app103[i].p_sram_103_nof_addr)].trip_rpt_sended&(1<<i))==0)
                {
                    if(app103[i].special_103_type & PT103_ZJ)
                        zjSendEventTrip(&(app103[i]),1,1,dp->sram_wave_file->content[*(app103[i].p_sram_103_nof_addr)].fault_rpt_no);
                    if(app103[i].is_uapc_debug)
                    {
                        genrtTripRptSpon(&(app103[i]), RPT_TRIP, 0xFFFF, 0);        // 整组时向调试工具客户端突发上送动作报文（按次处理）和故障信息
                    }
                    else
                    {
                        genrtFaultInfoSpon(&(app103[i]),0xFFFF);        // 整组时向一般通讯客户端突发上送故障信息，其它动作条目报文前面已上送过                        
                    }

                    if (app103[i].special_103_type & PT103_GDWK)
                    {    
                        gdwkNofFrameFormed(&(app103[i]));           // 上送最新波形故障报告的NOF作为最后一条动作信息
                    }
                    else if ((app103[i].special_103_type & (PT103_ZJ | PT103_HD)) == 0)
                    {
                        nofFanFrameFormed(&(app103[i]));            // 上送最新波形故障报告的NOF所包含的FAN
                    }

                    pIec103->sram_wave_file->content[*(app103[i].p_sram_103_nof_addr)].trip_rpt_sended |= (1<<i);

                }
             }
            *(app103[i].p_sram_103_nof_addr) = (*(app103[i].p_sram_103_nof_addr)+1)&(dp->sram_wave_file->header.wave_num-1);
        } while(*(app103[i].p_sram_103_nof_addr)!=dp->sram_wave_file->header.wave_addr);

        if( pIec103->mon_block_state && (app103[i].is_uapc_debug==0) ) continue;
        if(app103[i].active==0) continue;

        // 给录波器后台（祁忠）上送暂态录波文件信息
        if(app103[i].is_recorder_console)
        {
           if(pIec103->is_hongkong_recorder)
               genrtFaultyAnalysisRpt(&app103[i],0xFFFF);
           else if(pIec103->is_985_recorder)
               asdu247For985Send(&app103[i]);
           else
               nofFanFileNameFrameFormed(&app103[i]);
        }
        else
        {
            if(app103[i].special_103_type & (PT103_ZJ | PT103_HD))
            {
                zjGenrtAsdu19(&app103[i]);
            }
            else if(app103[i].special_103_type & PT103_GDWK)
            {
                genrtAsdu222(&(app103[i]),0,IEC103_WAVE_LIST_SPON);
            }        
            else
            {
                if(app103[i].wave_send_way==0)
                    genrtAsdu23(&(app103[i]),IEC103_WAVE_LIST_SPON);
                else
                    genrtAsdu222(&(app103[i]),0,IEC103_WAVE_LIST_SPON);          // 根据ASDU221规定,inf=0为波形文件 
            }
        }
    }
    
    return 0;
}

void teleStepUpdateOldValue(IEC103 *dp)
{
    Uint32 i,local_count=0;
    int local_int_value=0;
    double local_double_value;
    DESCRIPTION *p_signal_desc;
    IN_VALUE *p_in_value;

    if (pIec103->telestep_valid_num == 0)
    {
        return;
    }

    for(i=0;i<pIec103->telestep_refer_table->num;i++)
    {
        if (pIec103->p_telestep_ctrl_value[i]==0) continue;

        p_signal_desc = pIec103->telestep_description[i];
        if(p_signal_desc==NULL) continue;

        p_in_value = getInVarVal(pIec103->p_telestep_value[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telestep_value getInVarVal NULL");
            continue;
        }

        local_double_value = 0;

        if( (p_signal_desc->type == INT32_TYPE) 
            || (p_signal_desc->type == INT16_TYPE)
            || (p_signal_desc->type == INT8_TYPE) )
        {
            if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }

            if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) // 原始值转换成有名值
            {
                local_double_value = local_int_value;
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                local_int_value = rint(local_double_value);
            }
        }
        else if(p_signal_desc->type == FLOAT_TYPE)
        {
            local_double_value = p_in_value->f_value;

            if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
            local_int_value = rint(local_double_value);
        }
        else
        {
            local_count++;
            if(local_count<pIec103->telestep_valid_num)
                continue;
        }

        pIec103->p_telestep_value_old[i].i_value = local_int_value;
    }

    return;
}

int teleStepUpdateProcess(IEC103 *dp)
{
    Uint32 i,j,local_count=0;
    int local_int_value=0;
    float local_float_value=0.0;
    double local_double_value;
    ASDU38 local_asdu38;
    ASDU39 local_asdu39;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    DESCRIPTION *p_signal_desc;
    int buf_size=0;
    IN_VALUE *p_in_value;
    char temp_buf[256],temp[8];
    Uint32 new_time_val_s;
    Uint16 new_time_val_ms;
    struct tm local_tm;
    time_t local_time_t;

    if (pIec103->telestep_valid_num == 0)
    {
        return 1;
    }
    
    for(i=0;i<pIec103->telestep_refer_table->num;i++)
    {
        if (pIec103->p_telestep_ctrl_value[i]==0) continue;
        
        p_signal_desc = pIec103->telestep_description[i];
        if(p_signal_desc==NULL) continue;

        p_in_value = getInVarVal(pIec103->p_telestep_value[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telestep_value getInVarVal NULL");
            continue;
        }
        
        local_double_value = 0;
        
        if( (p_signal_desc->type == INT32_TYPE) 
         || (p_signal_desc->type == INT16_TYPE)
         || (p_signal_desc->type == INT8_TYPE) )
        {
            if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }

            if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) // 原始值转换成有名值
            {
                local_double_value = local_int_value;
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                local_int_value = rint(local_double_value);
            }
        }
        else if(p_signal_desc->type == FLOAT_TYPE)
        {
            local_double_value = p_in_value->f_value;

            if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
            local_int_value = rint(local_double_value);
        }
        else
        {
            local_count++;
            if(local_count<pIec103->telestep_valid_num)
                continue;
        }

        if (local_int_value != pIec103->p_telestep_value_old[i].i_value)
        {
            for (j=0;j<COMM_CONNECT_MAX;j++)
            {
                if ((app103[j].active) && ((pIec103->mon_block_state==0) || (app103[j].is_uapc_debug==1)))
                {
                    if (app103[j].mode_103)
                    {
                        buf_size = 0;
                        local_asdu38.type = 0x26;
                        local_asdu38.vsq = 0x01;            // 特别注意此处为01而不是81，根据RCS以往做法确定
                        local_asdu38.cot = 0x01;
                        local_asdu38.com_addr = app103[j].addr;
                        local_asdu38.fun = pIec103->p_telestep_fun_value[i];
                        local_asdu38.inf = pIec103->p_telestep_inf_value[i];
                        local_asdu38.vti = local_int_value&0x7f;
                        local_asdu38.qds = 0;
                        memcpy(temp_buf+buf_size,&local_asdu38,sizeof(ASDU38));
                        buf_size += sizeof(ASDU38);
                        addL1ListBufWithCheck(&app103[j],temp_buf,FUNSOE,buf_size);

                        buf_size = 0;
                        local_asdu39.type = 0x27;
                        local_asdu39.vsq = 0x01;            // 特别注意此处为01而不是81，根据RCS以往做法确定
                        local_asdu39.cot = 0x01;
                        local_asdu39.com_addr = app103[j].addr;
                        local_asdu39.fun = pIec103->p_telestep_fun_value[i];
                        local_asdu39.inf = pIec103->p_telestep_inf_value[i];
                        local_asdu39.vti = local_int_value&0x7f;
                        local_asdu39.qds = 0;
                        new_time_val_s  = local_s;
                        new_time_val_ms = local_ms;
                        local_time_t = new_time_val_s;
                        localtime_r(&local_time_t, &local_tm);
                        local_asdu39.f_time.ms_l = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                        local_asdu39.f_time.ms_h = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                        local_asdu39.f_time.minu = local_tm.tm_min;
                        local_asdu39.f_time.hour = local_tm.tm_hour;
                        memcpy(temp_buf+buf_size,&local_asdu39,sizeof(ASDU39));
                        buf_size += sizeof(ASDU39);
                        addL1ListBufWithCheck(&app103[j],temp_buf,FUNSOE,buf_size);
                    } 
                    else
                    {
                        buf_size = 0;
                        local_asdu10_a.type = 0x0a;
                        local_asdu10_a.vsq = IEC103_VSQ;
                        local_asdu10_a.cot = 0x01;
                        local_asdu10_a.com_addr = app103[j].addr;
                        local_asdu10_a.fun = 0xfe;
                        local_asdu10_a.inf = 0xf4;
                        local_asdu10_a.rii = 0;
                        local_asdu10_a.ngd = 0x01;
                        memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
                        buf_size += sizeof(ASDU10_A);

                        local_asdu10_b.gin_l = LSB(pIec103->p_telestep_gin_value[i]);
                        local_asdu10_b.gin_h = MSB(pIec103->p_telestep_gin_value[i]);
                        local_asdu10_b.kod = 1;
                        local_asdu10_b.gdd_type = 202;              // 带时标7字节的报文
                        local_asdu10_b.gdd_size = 8;
                        local_asdu10_b.gdd_num = 1;
                        memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                        buf_size += sizeof(ASDU10_B);

                        local_float_value = local_int_value;
                        HEX_TO_BCD_FLOAT(local_float_value,(Uint8 *)temp,4,2);
                        temp[3] = 0;
                        new_time_val_s  = local_s;
                        new_time_val_ms = local_ms;
                        local_time_t = new_time_val_s;
                        localtime_r(&local_time_t, &local_tm);
                        temp[4] = LSB(local_tm.tm_sec*1000+new_time_val_ms);
                        temp[5] = MSB(local_tm.tm_sec*1000+new_time_val_ms);
                        temp[6] = local_tm.tm_min;
                        temp[7] = local_tm.tm_hour;
                        memcpy(temp_buf+buf_size,temp,8);
                        buf_size += 8;
                        addL1ListBufWithCheck(&app103[j],temp_buf,FUNSOE,buf_size);
                    }
                }
            }
            pIec103->p_telestep_value_old[i].i_value = local_int_value;
        }
    }
    
    return 1;
}

// ----------------------------------------------------------------------------
//      初始化报文 (直接被链路层调用)
// ----------------------------------------------------------------------------
//void initialFun(APP103 *dp,Uint8 ctrl)
void startupReport(APP103 *dp,Uint8 ctrl)
{
    Uint32 i,m;
    int buf_size=0;
    ASDU5 local_asdu5;
    char temp_buf[256];

    for(m=0;m<2;m++)
    {
        buf_size = 0;
        
        local_asdu5.type = 0x05;
        local_asdu5.vsq = IEC103_VSQ;
        if(m==0)
        {
            if(ctrl==0x40)
                local_asdu5.cot = 4;   // 复位通信单元
            else
                local_asdu5.cot = 3;   // 复位帧计数位
        }
        else
        {
            if(ctrl==0x40)
//            if(pIec103->uart[dp->port].link_103_equip_rst==0)
                local_asdu5.cot = 6;   // 电源合上
            else
                local_asdu5.cot = 5;   // 启动/重新启动
        }
        local_asdu5.com_addr = dp->addr;
        local_asdu5.fun = pIec103->main_function_type;
        local_asdu5.inf = 0;
        local_asdu5.col = 0x03;                                 // 兼容级别 采用通用分类服务 =3
        
        memset(local_asdu5.asc,' ',8);
        memset(local_asdu5.free,' ',4);
        if(strlen(pIec103->sys_to_app.p_devicedesc->device_type)<8)
        {
            for(i=0;i<strlen(pIec103->sys_to_app.p_devicedesc->device_type);i++)
                local_asdu5.asc[i] = pIec103->sys_to_app.p_devicedesc->device_type[i];
        }
        else 
        {
            for(i=0;i<8;i++) 
                local_asdu5.asc[i] = pIec103->sys_to_app.p_devicedesc->device_type[i];
            if(strlen(pIec103->sys_to_app.p_devicedesc->device_type)>12)
            {
                for(i=0;i<4;i++)
                    local_asdu5.free[i] = pIec103->sys_to_app.p_devicedesc->device_type[i+8];
            }
            else
            {
                for(i=0;i<strlen(pIec103->sys_to_app.p_devicedesc->device_type)-8;i++)
                    local_asdu5.free[i] = pIec103->sys_to_app.p_devicedesc->device_type[i+8];
            }
        }
        
        memcpy(temp_buf+buf_size,&local_asdu5,sizeof(ASDU5));
        buf_size += sizeof(ASDU5);
        
        addL1ListBufWithCheck(dp,temp_buf,FUNINIT,buf_size);
    }

    return;
}

//--------------------------------------------------------------------------------
//   Function: timeSynchrUdp
//      Input: APP103 *dp
//             ASDU6 *asdu
//     Output: APP103 *dp
//     Return: void
//Description: Udp对时
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-07-08 16:00   udp对时与TCP对时分开,防止udp对时时传递的NULL指针造成进程退出
//--------------------------------------------------------------------------------
void timeSynchrUdp(ASDU6 const *asdu)
{
    Uint32 local_ms;
    struct timeval time_us_val;
    time_t time_t_val;
    struct tm local_tm;

    if( asdu->vsq!=0x81 ) return;
    if( asdu->cot!=0x08 ) return;
    if( asdu->fun!=0xff ) return;
    if( asdu->inf!=0x00 ) return;

    local_ms = (asdu->s_time.ms_h<<8) | asdu->s_time.ms_l;
    local_tm.tm_sec = (local_ms/1000);
    local_tm.tm_min = asdu->s_time.minu&0x3f;
    local_tm.tm_hour = asdu->s_time.hour&0x1f;
    local_tm.tm_mday = asdu->s_time.date&0x1f;
    local_tm.tm_mon = (asdu->s_time.month&0x0f) - 1;
//  local_tm.tm_year = (asdu->s_time.year&0x7f) + 100;
    if (asdu->s_time.year <= 37)     // 2000~2037
    {
        local_tm.tm_year = asdu->s_time.year + 100;
    }
    else if ((asdu->s_time.year >= 70) && (asdu->s_time.year <= 99))     // 1970~1999
    {
        local_tm.tm_year = asdu->s_time.year;
    }
    else                            // 其它年份均视为2037
    {
        local_tm.tm_year = 137;
    }
//  local_tm.zone = '\0';

    time_t_val = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    gettimeofday(&time_us_val,NULL);            // 取出系统时间
    time_us_val.tv_sec = (long int)time_t_val;  // 修改时间
    time_us_val.tv_usec = (local_ms%1000)*1000; // 修改us

//  settimeofday(&time_us_val,NULL);            // 设置系统时间
    if(*(pIec103->p_extern_set_time_enable)&0x01)
    {
        setSysTimeWithExternTime(&time_us_val);
        pIec103->set_time_count++;
        writeOutVarVal(&(pIec103->set_time_count));
    }
    
    return;
}

//--------------------------------------------------------------------------------
//   Function: timeSynchr
//      Input: APP103 *dp
//             ASDU6 *asdu
//     Output: APP103 *dp
//     Return: void
//Description: 时间同步 Time synchronization
//             存在问题:当串口后台在运行时103重新运行（如重启）,则由于addFdNode回调函数立即生效,但装置的init还没有全部完成,
//                      则此时*(pIec103->p_extern_set_time_enable)变量为0,对时不会成功,但现场应用不是什么问题
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-07-08 16:00   udp对时时不能传递的第一个参数为NULL,修正其使用前未做NULL判断造成进程退出的bug
//--------------------------------------------------------------------------------
void timeSynchr(APP103 *dp,ASDU6 *asdu)
{
    Uint32 local_ms;
    struct timeval time_us_val;
    time_t time_t_val;
    struct tm local_tm;
    char temp_buf[256];
    int buf_size=0;
    
    if( asdu->vsq!=0x81 ) return;
    if( asdu->cot!=0x08 ) return;
    if( asdu->fun!=0xff ) return;
    if( asdu->inf!=0x00 ) return;

    local_ms = (asdu->s_time.ms_h<<8) | asdu->s_time.ms_l;
    local_tm.tm_sec = (local_ms/1000);
    local_tm.tm_min = asdu->s_time.minu&0x3f;
    local_tm.tm_hour = asdu->s_time.hour&0x1f;
    local_tm.tm_mday = asdu->s_time.date&0x1f;
    local_tm.tm_mon = (asdu->s_time.month&0x0f) - 1;
//  local_tm.tm_year = (asdu->s_time.year&0x7f) + 100;
    if (asdu->s_time.year <= 37)     // 2000~2037
    {
        local_tm.tm_year = asdu->s_time.year + 100;
    }
    else if ((asdu->s_time.year >= 70) && (asdu->s_time.year <= 99))     // 1970~1999
    {
        local_tm.tm_year = asdu->s_time.year;
    }
    else                            // 其它年份均视为2037
    {
        local_tm.tm_year = 137;
    }
        
//  local_tm.zone = '\0';

    time_t_val = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    gettimeofday(&time_us_val,NULL);            // 取出系统时间
    time_us_val.tv_sec = (long int)time_t_val;  // 修改时间
    time_us_val.tv_usec = (local_ms%1000)*1000; // 修改us

//  settimeofday(&time_us_val,NULL);            // 设置系统时间
    if(*(pIec103->p_extern_set_time_enable)&0x01)
    {
        setSysTimeWithExternTime(&time_us_val);
        pIec103->set_time_count++;
        writeOutVarVal(&(pIec103->set_time_count));
    }

    if ((NULL != dp) && (asdu->com_addr == dp->addr))  // 收到针对本装置的对时报文则返回ASDU6
    {
        memcpy(temp_buf,asdu,sizeof(ASDU6));
        buf_size += sizeof(ASDU6);
        
        addL1ListBufWithCheck(dp,temp_buf,FUNINIT,buf_size);
    }
    
    return;
}

// ----------------------------------------------------------------------------
//     总查询 --- 召唤跳闸、自检、开入量的状态、扰动数据列表 General interrogation
// ----------------------------------------------------------------------------
// 只有串口使用
// test ok 2007-09-26
void asdu1GI(APP103 *dp,Uint8 scan_num)
{
    int  m,i;
    SEVEN_TIME local_current_time;
    int buf_size=0;
    ASDU1 local_asdu1;
    ASDU38 local_asdu38;
    REFPARAMETER* refer_table;
    Uint8 *p_fun_value,*p_inf_value;
    SIGNAL_VALUE **p_signal_val;
    Uint8 *p_ctrl_value;
    IN_VALUE *p_in_value;
    char temp_buf[256];
    DESCRIPTION **pp_signal_desc;
    int local_int_value=0;
    double local_double_value=0;

    local_asdu1.type = 0x01;
    local_asdu1.vsq = IEC103_VSQ;
    local_asdu1.cot = 9;
    local_asdu1.com_addr = dp->addr;
    local_asdu1.sin = scan_num;
    
    getCurrentSevenTime(&local_current_time);
    local_asdu1.f_time.ms_l = local_current_time.ms_l;
    local_asdu1.f_time.ms_h = local_current_time.ms_h;
    local_asdu1.f_time.minu = local_current_time.minu;
    local_asdu1.f_time.hour = local_current_time.hour;
        
    for(m=0;m<3;m++)
    {
        if(m==0)
        {
            refer_table = pIec103->trip_refer_table;
            p_fun_value = pIec103->p_trip_fun_value;
            p_inf_value = pIec103->p_trip_inf_value;
            p_signal_val = pIec103->p_trip_value;
            p_ctrl_value = pIec103->p_trip_ctrl_value;
            pp_signal_desc = pIec103->trip_description;
        }
        else if(m==1)
        {
            refer_table = pIec103->selfsuperv_refer_table;
            p_fun_value = pIec103->p_selfsuperv_fun_value;
            p_inf_value = pIec103->p_selfsuperv_inf_value;
            p_signal_val = pIec103->p_selfsuperv_value;
            p_ctrl_value = pIec103->p_selfsuperv_ctrl_value;
            pp_signal_desc = pIec103->selfsuperv_description;
        }
        else
        {
            refer_table = pIec103->binchg_refer_table;
            p_fun_value = pIec103->p_binchg_fun_value;
            p_inf_value = pIec103->p_binchg_inf_value;
            p_signal_val = pIec103->p_binchg_value;
            p_ctrl_value = pIec103->p_binchg_ctrl_value;
            pp_signal_desc = pIec103->binchg_description;
        }

        for(i=0;i<refer_table->num;i++)
        {
            if(p_ctrl_value[i]==0) continue;
            local_asdu1.fun = p_fun_value[i];
            local_asdu1.inf = p_inf_value[i];
            
            p_in_value = getInVarVal(p_signal_val[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GI getInVarVal NULL,m=%d,i=%d",m,i);
                continue;
            }
            
            if(    (pp_signal_desc[i])
                && (pp_signal_desc[i]->is_dps)
                && (m==2))
            {
                local_asdu1.dpi = (p_in_value->c_value>>6)&0x03;
            }
            else
            {
                local_asdu1.dpi = (p_in_value->c_value&0x01) + 1;
            }
            
            buf_size = 0;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            
            addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
        }
    }
    if (pIec103->telestep_valid_num)
    {
        refer_table = pIec103->telestep_refer_table;
        p_fun_value = pIec103->p_telestep_fun_value;
        p_inf_value = pIec103->p_telestep_inf_value;
        p_signal_val = pIec103->p_telestep_value;
        p_ctrl_value = pIec103->p_telestep_ctrl_value;
        pp_signal_desc = pIec103->trip_description;

        local_asdu38.type = 0x26;
        local_asdu38.vsq = 0x01;            // 特别注意此处为01而不是81，根据RCS以往做法确定
        local_asdu38.cot = 9;
        local_asdu38.com_addr = dp->addr;
        local_asdu38.qds = 0;

        for (i=0;i<refer_table->num;i++)
        {
            if(p_ctrl_value[i]==0) continue;
            local_asdu38.fun = p_fun_value[i];
            local_asdu38.inf = p_inf_value[i];
            buf_size = 0;

            p_in_value = getInVarVal(p_signal_val[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GI getInVarVal NULL,m=%d,i=%d",m,i);
                continue;
            }
            {
                if( (pp_signal_desc[i]->type == INT32_TYPE) 
                    || (pp_signal_desc[i]->type == INT16_TYPE)
                    || (pp_signal_desc[i]->type == INT8_TYPE) )
                {
                    if(pp_signal_desc[i]->type == INT32_TYPE)
                    {
                        if( pp_signal_desc[i]->is_unsigned
                            || strchr(pp_signal_desc[i]->format,'u')
                            || strchr(pp_signal_desc[i]->format,'x')
                            || strchr(pp_signal_desc[i]->format,'X')
                            || strchr(pp_signal_desc[i]->format,'o') )
                            local_int_value = (Uint32)p_in_value->l_value;
                        else
                            local_int_value = (int32)p_in_value->l_value;
                    }
                    if(pp_signal_desc[i]->type == INT16_TYPE)
                    {
                        if( pp_signal_desc[i]->is_unsigned
                            || strchr(pp_signal_desc[i]->format,'u')
                            || strchr(pp_signal_desc[i]->format,'x')
                            || strchr(pp_signal_desc[i]->format,'X')
                            || strchr(pp_signal_desc[i]->format,'o') )
                            local_int_value = (Uint16)p_in_value->i_value;
                        else
                            local_int_value = (int16)p_in_value->i_value;
                    }
                    if(pp_signal_desc[i]->type == INT8_TYPE)
                    {
                        if( pp_signal_desc[i]->is_unsigned
                            || strchr(pp_signal_desc[i]->format,'u')
                            || strchr(pp_signal_desc[i]->format,'x')
                            || strchr(pp_signal_desc[i]->format,'X')
                            || strchr(pp_signal_desc[i]->format,'o') )
                            local_int_value = (Uint8)p_in_value->c_value;
                        else
                            local_int_value = (char)p_in_value->c_value;
                    }

                    if(pp_signal_desc[i]->config.d_float.norm && pp_signal_desc[i]->config.d_float.prm) // 原始值转换成有名值
                    {
                        local_double_value = local_int_value;
                        local_double_value = local_double_value*pp_signal_desc[i]->config.d_float.norm/pp_signal_desc[i]->config.d_float.prm;
                        local_int_value = rint(local_double_value);
                    }
                }
                else if(pp_signal_desc[i]->type == FLOAT_TYPE)
                {
                    local_double_value = p_in_value->f_value;

                    if(pp_signal_desc[i]->config.d_float.norm && pp_signal_desc[i]->config.d_float.prm) 
                    {
                        local_double_value = local_double_value*pp_signal_desc[i]->config.d_float.norm/pp_signal_desc[i]->config.d_float.prm;
                    }
                    local_int_value = rint(local_double_value);
                }
                else
                {
                    local_int_value = 0;
                }
                local_asdu38.vti = local_int_value&0x7f;

                memcpy(temp_buf+buf_size,&local_asdu38,sizeof(ASDU38));
                buf_size += sizeof(ASDU38);
                addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
            }
        }
    }
    if (pIec103->is_thailand_103)   //泰国串口103，总召时上送定值区号状态固定为 FUN 90，INF 0x17-0x1a
    {
        for(m=0;m<NUM_SETGRP_INF;m++)
        {
            local_asdu1.fun = pIec103->main_function_type;
            local_asdu1.inf = SETGRP1_INF + m;
            if (pIec103->sys_to_app.p_settinggrps->current_section == (m+1))
            {
                local_asdu1.dpi = 2;
            }
            else
                local_asdu1.dpi = 1;
            buf_size = 0;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
        }
    }


    return;
}

// 总查询终止
// 只有串口使用
// test ok 2007-09-26
void asdu8Gen(APP103 *dp,Uint8 scan_num)
{
    int buf_size=0;
    ASDU8 local_asdu8;
    char temp_buf[256];
    
    local_asdu8.type = 0x08;
    local_asdu8.vsq = IEC103_VSQ;
    local_asdu8.cot = 10;
    local_asdu8.com_addr = dp->addr;
    local_asdu8.fun = 0xff;
    local_asdu8.inf = 0x00;
    local_asdu8.scn = scan_num;

    memcpy(temp_buf+buf_size,&local_asdu8,sizeof(ASDU8));
    buf_size += sizeof(ASDU8);
    addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);

    return;
}

// 只有串口使用
// test ok 2007-09-26
void generalInterr(APP103 *dp,ASDU7 *asdu)
{
    if( asdu->vsq!=0x81 ) return;
    if( asdu->cot!=0x09 ) return;
    if( asdu->fun!=0xff ) return;
    if( asdu->inf!=0x00 ) return;
    
    if(pIec103->mon_block_state
    && (dp->is_uapc_debug==0))                                  // 监视方向闭锁
    {                                    
        asdu8Gen(dp,asdu->scn);                  // 总查询终止
        return;
    }
    
    if(dp->is_serial_port==0)
    {
        // 总查询内容汇总－包括跳闸元件、自检、开入
        asdu1GI(dp,asdu->scn);
        // 总查询结束
        asdu8Gen(dp,asdu->scn);
        // 刷新扰动数据表
        if(dp->wave_send_way==0)
            genrtAsdu23(dp,IEC103_WAVE_LIST_GI);
        else
            genrtAsdu222(dp,0,IEC103_WAVE_LIST_GI);    
    }
    else
    {
        // 删除上次的总召报文
        delL1ListBufbykey(dp,FUNGI);
        dp->gi_index = 0;//总召索引从0开始
        dp->gi_step_index = 0;//总召索引从0开始
        dp->gi_flag = GI_ASDU1;//总召标志，asdu1方式
        dp->bi_com_flag = 1;//上送全遥信
        dp->scn = asdu->scn;//记录scan号
    }
    return;
}

//--------------------------------------------------------------------------------
//   Function: commandTrUdp
//      Input: APP103 *dp
//             ASDU20 *asdu
//     Output: APP103 *dp
//     Return: void
//Description: Udp一般命令---无执行内容回无所召唤数据
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-07-08 16:00   udp命令与TCP命令分开,防止udp命令时传递的NULL指针造成进程退出
//--------------------------------------------------------------------------------
void commandTrUdp(ASDU20 const *asdu)
{
    struct timespec lv_elapse_time;
    if(asdu->inf == COMM_RST_INF)          // 信号复归
    {
        pIec103->signal_reset_out = 1;
        writeOutVarVal(&(pIec103->signal_reset_out));

        lv_elapse_time.tv_sec  = 0;
        lv_elapse_time.tv_nsec = 200000000;
        nanosleep(&lv_elapse_time, NULL);

        pIec103->signal_reset_out = 0;
        writeOutVarVal(&(pIec103->signal_reset_out));
    }
    else if(asdu->inf == RECORD_UDP_INF)          // 录波器UDP上送 开/关
    {
        // 开
        if(asdu->dco == 2)
        {
            recorder_udp_send_realdata_enable = 1;
            writeOutVarVal(&recorder_udp_send_realdata_enable);
        }
        // 关
        else if(asdu->dco == 1)
        {
            recorder_udp_send_realdata_enable = 0;
            writeOutVarVal(&recorder_udp_send_realdata_enable);
        }
    }
    
    return;
}

//--------------------------------------------------------------------------------
//   Function: commandTr
//      Input: APP103 *dp
//             ASDU20 *asdu
//     Output: APP103 *dp
//     Return: void
//Description: 一般命令---无执行内容回无所召唤数据
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-07-08 16:00   udp复归命令时传递的第一个参数为NULL
//                                     修正其使用前未做NULL判断造成进程退出的bug
//--------------------------------------------------------------------------------
void commandTr(APP103 *dp,ASDU20 *asdu)
{
    struct timespec lv_elapse_time;
    int buf_size=0;
    ASDU1 local_asdu1;
    char temp_buf[256];
    SEVEN_TIME local_current_time;
    Uint16 lv_write_set_section_value=0,lv_current_set_section_value=0;
    Uint8 error_flag = 0;
    
    if ((NULL == dp) || (NULL == asdu))
    {
        return;
    }

    if(asdu->inf == COMM_RST_INF)          // 信号复归
    {
        // 针对单装置的复归，需要返回报文，监视方向闭锁的情况下不复归
        if (asdu->com_addr == dp->addr)  // 收到针对本装置的复归报文则返回ASDU1
        {
            getCurrentSevenTime(&local_current_time);

            if ((pIec103->is_thailand_103)&&(dp->is_uapc_debug==0))  // 内部参数配置为泰国103，并且不是uapc客户端
            {
                if(asdu->fun != pIec103->main_function_type) return;
                if ((pIec103->mon_block_state) && (dp->is_uapc_debug == 0))
                {
                    local_asdu1.type = 0x01;
                    local_asdu1.vsq = IEC103_VSQ;
                    local_asdu1.cot = 0x15;         // 命令的否定认可
                    local_asdu1.com_addr = dp->addr;
                    local_asdu1.fun = asdu->fun;
                    local_asdu1.inf = COMM_RST_INF;
                    local_asdu1.dpi = 0x00;
                    local_asdu1.f_time.ms_l = local_current_time.ms_l;
                    local_asdu1.f_time.ms_h = local_current_time.ms_h;
                    local_asdu1.f_time.minu = local_current_time.minu;
                    local_asdu1.f_time.hour = local_current_time.hour;
                    local_asdu1.sin = asdu->rii;
                    memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
                    buf_size += sizeof(ASDU1);
                    addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);
                    return;
                } 
                else
                {
                    local_asdu1.type = 0x01;
                    local_asdu1.vsq = IEC103_VSQ;
                    local_asdu1.cot = 0x14;         // 命令的肯定认可
                    local_asdu1.com_addr = dp->addr;
                    local_asdu1.fun = asdu->fun;
                    local_asdu1.inf = COMM_RST_INF;
                    local_asdu1.dpi = 0x00;
                    local_asdu1.f_time.ms_l = local_current_time.ms_l;
                    local_asdu1.f_time.ms_h = local_current_time.ms_h;
                    local_asdu1.f_time.minu = local_current_time.minu;
                    local_asdu1.f_time.hour = local_current_time.hour;
                    local_asdu1.sin = asdu->rii;
                    memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
                    buf_size += sizeof(ASDU1);
                    addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);

                    buf_size=0;
                    //getCurrentSevenTime(&local_current_time);
                    local_asdu1.type = 0x01;
                    local_asdu1.vsq = IEC103_VSQ;
                    local_asdu1.cot = 0x0c;         // 远方操作
                    local_asdu1.com_addr = dp->addr;
                    local_asdu1.fun = asdu->fun;
                    local_asdu1.inf = COMM_RST_INF;
                    local_asdu1.dpi = 0x02;
                    local_asdu1.f_time.ms_l = local_current_time.ms_l;
                    local_asdu1.f_time.ms_h = local_current_time.ms_h;
                    local_asdu1.f_time.minu = local_current_time.minu;
                    local_asdu1.f_time.hour = local_current_time.hour;
                    local_asdu1.sin = asdu->rii;
                    memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
                    buf_size += sizeof(ASDU1);
                    addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);
                }
            }
            else
            {
                if ((pIec103->mon_block_state) && (dp->is_uapc_debug == 0))
                {
                    local_asdu1.type = 0x01;
                    local_asdu1.vsq = IEC103_VSQ;                                                                                                                                   
                    local_asdu1.cot = 0x15;         // 命令的否定认可
                    local_asdu1.com_addr = dp->addr;
                    local_asdu1.fun = pIec103->main_function_type;
                    local_asdu1.inf = COMM_RST_INF;
                    local_asdu1.dpi = 0x00;
                    local_asdu1.f_time.ms_l = local_current_time.ms_l;
                    local_asdu1.f_time.ms_h = local_current_time.ms_h;
                    local_asdu1.f_time.minu = local_current_time.minu;
                    local_asdu1.f_time.hour = local_current_time.hour;
                    local_asdu1.sin = asdu->rii;

                    buf_size = 0;
                    memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
                    buf_size += sizeof(ASDU1);

                    addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);
                    return;
                } 
                else
                {
                    local_asdu1.type = 0x01;
                    local_asdu1.vsq = IEC103_VSQ;                                                                                                                                   
                    local_asdu1.cot = 0x14;         // 命令的肯定认可
                    local_asdu1.com_addr = dp->addr;
                    local_asdu1.fun = pIec103->main_function_type;
                    local_asdu1.inf = COMM_RST_INF;
                    local_asdu1.dpi = 0x02;         // 此处可为00，因原有代码写02未改动
                    local_asdu1.f_time.ms_l = local_current_time.ms_l;
                    local_asdu1.f_time.ms_h = local_current_time.ms_h;
                    local_asdu1.f_time.minu = local_current_time.minu;
                    local_asdu1.f_time.hour = local_current_time.hour;
                    local_asdu1.sin = asdu->rii;

                    buf_size = 0;
                    memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
                    buf_size += sizeof(ASDU1);

                    addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);
                }
            }

        }
        // 广播方式下，监视方向闭锁时直接返回不复归，否则直接复归不回报文
        else if (asdu->com_addr == 0xFF)
        {
            if ((pIec103->mon_block_state) && (dp->is_uapc_debug == 0))
            {
                return;
            } 
            else
            {
                ;
            }
        } 
        // 其他方式下一律不予回复，直接返回
        else
        {
            return;
        }

        pIec103->signal_reset_out = 1;
        writeOutVarVal(&(pIec103->signal_reset_out));

        lv_elapse_time.tv_sec  = 0;
        lv_elapse_time.tv_nsec = 200000000;
        nanosleep(&lv_elapse_time, NULL);

        pIec103->signal_reset_out = 0;
        writeOutVarVal(&(pIec103->signal_reset_out));
    }
    else if(asdu->inf == RECORD_UDP_INF)          // 录波器UDP上送 开/关
    {
        // 开
        if(asdu->dco == 2)
        {
            recorder_udp_send_realdata_enable = 1;
            writeOutVarVal(&recorder_udp_send_realdata_enable);
        }
        // 关
        else if(asdu->dco == 1)
        {
            recorder_udp_send_realdata_enable = 0;
            writeOutVarVal(&recorder_udp_send_realdata_enable);
        }
    }
    else if((pIec103->is_thailand_103) && (asdu->inf>=SETGRP1_INF) && (asdu->inf<=SETGRP4_INF))    //泰国103切换定值区
    {
        if(asdu->fun != pIec103->main_function_type) return;
        if((NULL == dp) || (asdu->com_addr != dp->addr)) return;
        if(asdu->cot != 0x14) return;
        if(asdu->dco != 0x02) return;
        if(pIec103->p_remote_control_input != (Uint8 *)null_value)
        {
            getInVarVal((void *)pIec103->p_remote_control_input);
            if (*pIec103->p_remote_control_input == 0)
            {
                error_flag |= 0x01;
            }
        }
        if (0 == pIec103->remote_control_setno)
        {
            error_flag |= 0x02;
        }
        if ((pIec103->mon_block_state) && (dp->is_uapc_debug == 0))
        {
            error_flag |= 0x04;
        }
        if(error_flag == 0)
        {
            lv_write_set_section_value = asdu->inf - SETGRP1_INF + 1;
            lv_current_set_section_value = pIec103->sys_to_app.p_settinggrps->current_section;
            if(lv_write_set_section_value==lv_current_set_section_value) return;
            if(setDeviceSectionNo(0,lv_write_set_section_value)<0)
            {
                PRINT_ERR_IEC103("comm change set section %d failed",lv_write_set_section_value);
                error_flag |= 0x08;      
            }
        }
        getCurrentSevenTime(&local_current_time);
        if (error_flag)
        {
            PRINT_ERR_IEC103("command set grp_no err:0x%x",error_flag);
            local_asdu1.type = 0x01;
            local_asdu1.vsq = IEC103_VSQ;
            local_asdu1.cot = 0x15;         // 命令的否定认可
            local_asdu1.com_addr = dp->addr;
            local_asdu1.fun = asdu->fun;
            local_asdu1.inf = asdu->inf;
            local_asdu1.dpi = 0x00;
            local_asdu1.f_time.ms_l = local_current_time.ms_l;
            local_asdu1.f_time.ms_h = local_current_time.ms_h;
            local_asdu1.f_time.minu = local_current_time.minu;
            local_asdu1.f_time.hour = local_current_time.hour;
            local_asdu1.sin = asdu->rii;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);
            //return;
        }
        else
        {
            // 同步定值区号，防止timetask中突发报文
            pIec103->set_grp_old = lv_write_set_section_value;
            // 目标区确认
            local_asdu1.type = 0x01;
            local_asdu1.vsq = IEC103_VSQ;
            local_asdu1.cot = 0x14;         // 命令的肯定认可
            local_asdu1.com_addr = dp->addr;
            local_asdu1.fun = asdu->fun;
            local_asdu1.inf = asdu->inf;
            local_asdu1.dpi = 0x00;
            local_asdu1.f_time.ms_l = local_current_time.ms_l;
            local_asdu1.f_time.ms_h = local_current_time.ms_h;
            local_asdu1.f_time.minu = local_current_time.minu;
            local_asdu1.f_time.hour = local_current_time.hour;
            local_asdu1.sin = asdu->rii;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);

            // 当前区DCO->1
            buf_size = 0;
            local_asdu1.type = 0x01;
            local_asdu1.vsq = IEC103_VSQ;
            local_asdu1.cot = 0x0c;         // 远方操作
            local_asdu1.com_addr = dp->addr;
            local_asdu1.fun = asdu->fun;
            local_asdu1.inf = SETGRP1_INF-1+lv_current_set_section_value;
            local_asdu1.dpi = 0x01;
            local_asdu1.f_time.ms_l = local_current_time.ms_l;
            local_asdu1.f_time.ms_h = local_current_time.ms_h;
            local_asdu1.f_time.minu = local_current_time.minu;
            local_asdu1.f_time.hour = local_current_time.hour;
            local_asdu1.sin = asdu->rii;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);

            // 目标区DCO->2
            buf_size = 0;
            local_asdu1.type = 0x01;
            local_asdu1.vsq = IEC103_VSQ;
            local_asdu1.cot = 0x0c;         // 远方操作
            local_asdu1.com_addr = dp->addr;
            local_asdu1.fun = asdu->fun;
            local_asdu1.inf = asdu->inf;
            local_asdu1.dpi = 0x02;
            local_asdu1.f_time.ms_l = local_current_time.ms_l;
            local_asdu1.f_time.ms_h = local_current_time.ms_h;
            local_asdu1.f_time.minu = local_current_time.minu;
            local_asdu1.f_time.hour = local_current_time.hour;
            local_asdu1.sin = asdu->rii;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);
            return;
        }
    }
    
    return;
}

// ----------------------------------------------------------------------------
//     测试模式---无执行内容回无所召唤数据
// ----------------------------------------------------------------------------
void testModeFun(APP103 *dp)
{
    return;
}

// test ok 2007-09-26
// ----------------------------------------------------------------------------
//     监视方向闭锁突发报文 0->1 1->0 (只有串口使用,因其用ASDU1上送)
// ----------------------------------------------------------------------------
int monBlockRpt(APP103 *dp,Uint8 dpi)
{
    SEVEN_TIME local_current_time;
    int buf_size=0;
    ASDU1 local_asdu1;
    char temp_buf[256];

    local_asdu1.type = 0x01;
    local_asdu1.vsq = IEC103_VSQ;
    local_asdu1.cot = 1;
    local_asdu1.com_addr = dp->addr;
    local_asdu1.fun = pIec103->main_function_type;
    local_asdu1.inf = pIec103->mon_block_inf;
    local_asdu1.dpi = dpi;
    local_asdu1.sin = 0;
    
    getCurrentSevenTime(&local_current_time);
    local_asdu1.f_time.ms_l = local_current_time.ms_l;
    local_asdu1.f_time.ms_h = local_current_time.ms_h;
    local_asdu1.f_time.minu = local_current_time.minu;
    local_asdu1.f_time.hour = local_current_time.hour;

    memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
    buf_size += sizeof(ASDU1);
    
    addL1ListBufWithCheck(dp,temp_buf,FUNCMD,buf_size);

    return 0;
}

// test ok 2007-09-26
int commMoniblkProcess0to1(IEC103 *dp)
{
    int i;
    
    // 监视方向闭锁报文只处理串口
    for(i=0;i<3;i++)
    {
        if(app103[i].is_uapc_debug) continue;
        
        app103[i].overtime_gs_wrt = 0;
        app103[i].modify_set_ing = 0;
        
        // 清空一二级数据缓存
        pthread_mutex_lock(&(app103[i].l1_mutex));
        delListBuflAll(&(app103[i]),app103[i].l1_list_buf);
        pthread_mutex_unlock(&(app103[i].l1_mutex));

        pthread_mutex_lock(&(app103[i].l2_mutex));
        delListBuflAll(&(app103[i]),app103[i].l2_list_buf);
        pthread_mutex_unlock(&(app103[i].l2_mutex));

        app103[i].telectrl_check.overtime_cnt = 0;
        app103[i].telectrl_check.in_progress = 0;
        app103[i].telectrl_check.write_num[0] = 0;
        app103[i].telectrl_check.write_num[1] = 0;

        app103[i].teleregulate_check.overtime_cnt = 0;
        app103[i].teleregulate_check.in_progress = 0;
        app103[i].teleregulate_check.write_num[0] = 0;
        app103[i].teleregulate_check.write_num[1] = 0;

        app103[i].telectrl_zpg_check.overtime_cnt = 0;
        app103[i].telectrl_zpg_check.in_progress = 0;
        app103[i].telectrl_zpg_check.write_num[0] = 0;
        app103[i].telectrl_zpg_check.write_num[1] = 0;

        app103[i].asdu64_check.overtime_cnt = 0;
        app103[i].asdu64_check.in_progress = 0;
        app103[i].asdu64_check.write_num[0] = 0;
        app103[i].asdu64_check.write_num[1] = 0;

        app103[i].asdu67_check.overtime_cnt = 0;
        app103[i].asdu67_check.in_progress = 0;
        app103[i].asdu67_check.write_num[0] = 0;
        app103[i].asdu67_check.write_num[1] = 0;

        app103[i].set_write_num = 0;
        app103[i].extended_output_write_num = 0;
        app103[i].modify_set_ing = 0;
        app103[i].overtime_gs_wrt = 0;
        app103[i].write_set_section_flag = 0;
        
        // 0->1产生监视方向闭锁报文
        monBlockRpt(&(app103[i]),0x02);                         
    }

    return 0;
}

// test ok 2007-09-26
int commMoniblkProcess1to0(IEC103 *dp)
{
    int i;
    
    // 监视方向闭锁报文只处理串口
    for(i=0;i<3;i++)
    {
        if(app103[i].is_uapc_debug) continue;
        
        // 1->0产生监视方向闭锁报文
        monBlockRpt(&(app103[i]),0x01);
    }
    
    return 0;
}

// ----------------------------------------------------------------------------
//      扰动数据的传输
// ----------------------------------------------------------------------------
void disturbTrans(APP103 *dp,ASDU24_25 *asdu)
{
    Uint16 fan,local_acc_num,local_index;
    Uint32 m,i;

    if( asdu->vsq!=0x81 ) return;
    if( asdu->cot!=31 ) return;

    fan = (asdu->fan_h<<8) | asdu->fan_l;
    
    if( pIec103->mon_block_state
    && (dp->is_uapc_debug==0) ) 
    {
        // 由继电保护所中止的扰动数据传输结束
        genrtAsdu31(dp,fan,asdu->acc,34);
        return;
    }

    if (dp->is_uapc_debug)
        local_acc_num = pIec103->wave_inst_user_ctrl_num+pIec103->wave_inst_debug_ctrl_num;
    else
        local_acc_num = pIec103->wave_inst_user_ctrl_num;
    if (local_acc_num > 254) local_acc_num = 254;

    switch(asdu->too) 
    {
        case 1:                                             // 故障选择
            genrtAsdu26(dp,fan);
            break;
        case 2:                                             // 请求扰动数据
            genrtAsdu28(dp,fan);
            break;
        case 3:                                             // 终止中动数据
            // 由控制系统所中止的扰动数据传输结束
            genrtAsdu31(dp,fan,asdu->acc,33);
            break;
        case 8:                                             // 通道的请求
            genrtAsdu30(dp,fan,asdu->acc);
            break;
        case 9:                                             // 通道的中止
            // 由控制系统所中止的通道传输的结束
            genrtAsdu31(dp,fan,asdu->acc,36);
            break;
        case 16:                                            // 请求带标志的状态变位
            if(arrngStChg(dp,fan,0)<0) return;
            if(callocStChgData(dp)<0) return;

            if(arrngStChg(dp,fan,1)==0)
                genrtAsdu29(dp,fan);
            break;
        case 17:                                            // 终止带标志的状态变位
            // 由控制系统所中止的带标志的状态变位的传输的结束
            genrtAsdu31(dp,fan,0,39);
            break;
        case 24:                                            // 请求被记录扰动表
            genrtAsdu23(dp,IEC103_WAVE_LIST_REQ);
            break;
        case 65:                                            // 不成功的扰动数据传输（否定）
        case 64:                                            // 成功的扰动数据传输（肯定）
            if(asdu->too == 65)
            {
                dp->distb_fail = 1;
            }
            if(dp->distb_fail == 0) 
            {
                for(m=0;m<pIec103->sram_wave_file->header.wave_gate;m++) 
                {
                    local_index = (pIec103->sram_wave_file->header.wave_addr-1-m)&(pIec103->sram_wave_file->header.wave_num-1);
                    for(i=0;i<pIec103->sram_wave_file->content[local_index].wave_fan_num;i++)
                    {
                        if( (pIec103->sram_wave_file->content[local_index].wave_fan[i].fan==fan) 
                         && (dp->is_uapc_debug==0) )  // 调试口波形上送标志永不置，便于DBG再次读取
                        {
                            pIec103->sram_wave_file->content[local_index].wave_fan[i].com_port_sended |= (1<<(dp->port));
                            m = pIec103->sram_wave_file->header.wave_gate; // 帮助第一层循环直接跳出
                            break;
                        }
                    }
                }
            }
            dp->distb_fail = 0;
            freeStChgData(dp);
            // 扰动传输结束后刷新扰动数据表
            genrtAsdu23(dp,IEC103_WAVE_LIST_END);
            break;
        case 67:                                            // 不成功的通道传输（否定）
        case 66:                                            // 成功的通道传输（肯定）
            if(asdu->too == 67)
            {
                dp->distb_fail = 1;
            }
            if(asdu->acc==pIec103->acc_number[local_acc_num-1]) // 判断是否为最后一个通道
            {                
                genrtAsdu31(dp,fan,0,32);                       // 不带中止的扰动数据传输的结束
            }
            else                                                // 不是最后一个通道 
            {
                for(i=0;i<local_acc_num;i++) 
                    if(asdu->acc==pIec103->acc_number[i]) break;
                if(i<local_acc_num)
                {
                    genrtAsdu27(dp,fan,pIec103->acc_number[i+1]);
                }
                else
                {
                    genrtAsdu31(dp,fan,0,37);          		// 通道号不对应则终止通道传输
                }
            }
            break;
        case 69:                                            // 不成功的带标志的状态变位传输（否定）
        case 68:                                            // 成功的带标志的状态变位传输（肯定）
            if(asdu->too == 69)
            {
                dp->distb_fail = 1;
            }
            if(local_acc_num==0) // 防止在config.txt文件没有配置模拟量录波时访问dp->acc_number[0]导致Htm Release
            {                    
                genrtAsdu31(dp,fan,0,32);                   // 2016-03-25, 由于低压非电量保护装置没有模拟量，因此在开关量保护结束后直接发送“不带中止的扰动数据传输的结束”帧,和丁浩川的通讯装置完成联调
            }
            else
            {
                genrtAsdu27(dp,fan,pIec103->acc_number[0]); // 第一个传输通道
            }
            break;
        default:
            break;
    }
    
    return;
}

// 生成扰动数据表
// test ok 2007-10-04
int genrtAsdu23(APP103 *dp,Uint8 cot_type)
{
    Uint8  vsq=0,sended_flag,count=0,max_num=0,rec_flag=0;
    Uint16 local_fan,local_ms;
    struct tm local_tm;
    time_t local_time_t;
    Uint16 start_addr,end_addr;
    int i,buf_size=0;
    ASDU23_A local_asdu23_a;
    ASDU23_B local_asdu23_b;
    char temp_buf[256];
    int prio;
    
    if(dp->active==0) return -1;
//    if(dp->sram_wave_file->header.wave_gate==0) return -1;   // 若为总查询的情况，此时也必须上送一帧i=0的数据帧    

    // 读列表操作全部回，其余情况只回最新的16个波形
    if (cot_type==IEC103_WAVE_LIST_REQ)
    {
        max_num = pIec103->sram_wave_file->header.wave_num + pIec103->sram_wave_lock_file->header.wave_num;
    } 
    else
    {
        max_num = 16;
    }

    local_asdu23_a.type = 0x17;
    local_asdu23_a.vsq = 0;
    local_asdu23_a.cot = 31;
    local_asdu23_a.com_addr = dp->addr;
    local_asdu23_a.fun = pIec103->main_function_type;
    local_asdu23_a.inf = 0x00;

    if (cot_type == IEC103_WAVE_LIST_SPON)
    {
        prio = FUNSOE;
    } 
    else if (cot_type == IEC103_WAVE_LIST_GI)
    {
        prio = FUNGI;
    } 
    else
    {
        prio = FUNRCD;
    }
            
    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
    {
        start_addr = (pIec103->sram_wave_file->header.wave_addr+pIec103->sram_wave_file->header.wave_num-1)
                    &(pIec103->sram_wave_file->header.wave_num-1);
        end_addr = start_addr;
    }
    else
    {
        // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
        start_addr = (pIec103->sram_wave_file->header.wave_addr+pIec103->sram_wave_file->header.wave_num-1)
                    &(pIec103->sram_wave_file->header.wave_num-1);
        end_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate+pIec103->sram_wave_file->header.wave_num-1)
                  &(pIec103->sram_wave_file->header.wave_num-1);
    }
    
    if(pIec103->sram_wave_file->header.wave_gate)  // 加入本判断，防止清报文由于不清内容且指针不回0，在总查询时上送无效报文内容
    {
        do 
        {
            // history_wave_flag标志为1的波形不支持扰动数据方式传送
            if((pIec103->sram_wave_file->content[start_addr].history_wave_flag==0)&&(count<max_num))
            {
                rec_flag = 0;
                for(i=0;i<pIec103->sram_wave_file->content[start_addr].wave_fan_num;i++)
                {
                    // 本if(vsq==0)段程序必须放于for循环内,因为一次NOF可能包含多个FAN,当上帧 vsq==8发送后,但NOF未完,有下个FAN时,则保证正确
                    if(vsq==0)
                    {
                        buf_size = 0;
                        
                        memcpy(temp_buf+buf_size,&local_asdu23_a,sizeof(ASDU23_A));
                        buf_size += sizeof(ASDU23_A);
                    }
                    
                    if(cot_type == IEC103_WAVE_LIST_REQ)  // 主动召唤情况下,无论是否上送过都全部上送
                    {
                        sended_flag = 0;
                    }
                    else                                // 总召和突发上送时，仅上送没有送过的波形列表
                    {
                        sended_flag = (pIec103->sram_wave_file->content[start_addr].wave_fan[i].com_port_sended>>dp->port)&0x0001;
                    }
                    
                    if( sended_flag||(strlen(pIec103->sram_wave_file->content[start_addr].wave_file_name)==0) ) continue;

                    rec_flag = 1;
                    
                    local_fan = pIec103->sram_wave_file->content[start_addr].wave_fan[i].fan;
                
                    local_asdu23_b.fan_l = LSB(local_fan);
                    local_asdu23_b.fan_h = MSB(local_fan);
//                  local_asdu23_b.sof = dp->sram_wave_file->content[start_addr].wave_fan[i].sof&0x0F;
                    if(pIec103->sram_wave_file->content[start_addr].trip_lock==1) // 如果本次整组报告锁存则认为是故障跳闸
                    {
                        local_asdu23_b.sof = 1;
                    }
                    else
                    {
                        local_asdu23_b.sof = 0;
                    }
                    
                    // 第一个FAN 区分录波开始时间(ASDU26) 与 录波触发时间(ASDU23)
                    if(i==0)
                        local_time_t = pIec103->sram_wave_file->content[start_addr].nof_trig_time_s;
                    else
                        local_time_t = pIec103->sram_wave_file->content[start_addr].wave_fan[i].fan_start_time_s;
                
                    localtime_r(&local_time_t, &local_tm);
                    if(i==0)
                        local_ms = local_tm.tm_sec*1000+pIec103->sram_wave_file->content[start_addr].nof_trig_time_ms;
                    else
                        local_ms = local_tm.tm_sec*1000+pIec103->sram_wave_file->content[start_addr].wave_fan[i].fan_start_time_ms;
                    
                    local_asdu23_b.s_time.ms_l = LSB(local_ms);
                    local_asdu23_b.s_time.ms_h = MSB(local_ms);
                    local_asdu23_b.s_time.minu = local_tm.tm_min;
                    local_asdu23_b.s_time.hour = local_tm.tm_hour;
                    local_asdu23_b.s_time.date = local_tm.tm_mday;
                    local_asdu23_b.s_time.month = local_tm.tm_mon+1;
                    if(local_tm.tm_year >= 100)
                    {
                        local_asdu23_b.s_time.year = local_tm.tm_year-100;
                    }
                    else
                    {
                        local_asdu23_b.s_time.year = local_tm.tm_year;
                    }
                    
                    vsq++;
                    memcpy(temp_buf+buf_size,&local_asdu23_b,sizeof(ASDU23_B));
                    buf_size += sizeof(ASDU23_B);
                    
                    if(vsq>=8)
                    {
                        if( dp->is_uapc_debug )
                            temp_buf[1] = 0x80|vsq;
                        else
                            temp_buf[1] = vsq;
                        
                        addL1ListBufWithCheck(dp,temp_buf,prio,buf_size);
                        vsq = 0;
                    }
                }
            }
            if ((rec_flag)&&(count<max_num))
            {
                count++;
            }
            start_addr = (start_addr+pIec103->sram_wave_file->header.wave_num-1)&(pIec103->sram_wave_file->header.wave_num-1);
        } while((start_addr!=end_addr)&&(count<max_num));
    }

    if(pIec103->sram_wave_lock_file->header.wave_gate==pIec103->sram_wave_lock_file->header.wave_num)
    {
        start_addr = (pIec103->sram_wave_lock_file->header.wave_addr+pIec103->sram_wave_lock_file->header.wave_num-1)
                    &(pIec103->sram_wave_lock_file->header.wave_num-1);
        end_addr = start_addr;
    }
    else
    {
        // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
        start_addr = (pIec103->sram_wave_lock_file->header.wave_addr+pIec103->sram_wave_lock_file->header.wave_num-1)
                    &(pIec103->sram_wave_lock_file->header.wave_num-1);
        end_addr = (pIec103->sram_wave_lock_file->header.wave_addr-pIec103->sram_wave_lock_file->header.wave_gate+pIec103->sram_wave_lock_file->header.wave_num-1)
                  &(pIec103->sram_wave_lock_file->header.wave_num-1);
    }
    
    if(pIec103->sram_wave_lock_file->header.wave_gate)  // 加入本判断，防止清报文由于不清内容且指针不回0，在总查询时上送无效报文内容
    {
        do 
        {
            // history_wave_flag标志为1的波形不支持扰动数据方式传送
            if((pIec103->sram_wave_lock_file->content[start_addr].history_wave_flag==0)&&(count<max_num))
            {
                rec_flag = 0;
                for(i=0;i<pIec103->sram_wave_lock_file->content[start_addr].wave_fan_num;i++)
                {
                    // 本if(vsq==0)段程序必须放于for循环内,因为一次NOF可能包含多个FAN,当上帧 vsq==8发送后,但NOF未完,有下个FAN时,则保证正确
                    if(vsq==0)
                    {
                        buf_size = 0;
                        
                        memcpy(temp_buf+buf_size,&local_asdu23_a,sizeof(ASDU23_A));
                        buf_size += sizeof(ASDU23_A);
                    }
                    
                    if(cot_type == IEC103_WAVE_LIST_REQ)  // 主动召唤情况下,无论是否上送过都全部上送
                    {
                        sended_flag = 0;
                    }
                    else                                // 总召和突发上送时，仅上送没有送过的波形列表
                    {
                        sended_flag = (pIec103->sram_wave_lock_file->content[start_addr].wave_fan[i].com_port_sended>>dp->port)&0x0001;
                    }
                    if( sended_flag||(strlen(pIec103->sram_wave_lock_file->content[start_addr].wave_file_name)==0) ) continue;

                    rec_flag = 1;
                    
                    local_fan = pIec103->sram_wave_lock_file->content[start_addr].wave_fan[i].fan;
                
                    local_asdu23_b.fan_l = LSB(local_fan);
                    local_asdu23_b.fan_h = MSB(local_fan);
//                  local_asdu23_b.sof = dp->sram_wave_lock_file->content[start_addr].wave_fan[i].sof&0x0F;
                    if(pIec103->sram_wave_lock_file->content[start_addr].trip_lock==1) // 如果本次整组报告锁存则认为是故障跳闸
                    {
                        local_asdu23_b.sof = 1;
                    }
                    else
                    {
                        local_asdu23_b.sof = 0;
                    }
                    
                    // 第一个FAN 区分录波开始时间(ASDU26) 与 录波触发时间(ASDU23)
                    if(i==0)
                        local_time_t = pIec103->sram_wave_lock_file->content[start_addr].nof_trig_time_s;
                    else
                        local_time_t = pIec103->sram_wave_lock_file->content[start_addr].wave_fan[i].fan_start_time_s;
                
                    localtime_r(&local_time_t, &local_tm);
                    if(i==0)
                        local_ms = local_tm.tm_sec*1000+pIec103->sram_wave_lock_file->content[start_addr].nof_trig_time_ms;
                    else
                        local_ms = local_tm.tm_sec*1000+pIec103->sram_wave_lock_file->content[start_addr].wave_fan[i].fan_start_time_ms;
                        
                    local_asdu23_b.s_time.ms_l = LSB(local_ms);
                    local_asdu23_b.s_time.ms_h = MSB(local_ms);
                    local_asdu23_b.s_time.minu = local_tm.tm_min;
                    local_asdu23_b.s_time.hour = local_tm.tm_hour;
                    local_asdu23_b.s_time.date = local_tm.tm_mday;
                    local_asdu23_b.s_time.month = local_tm.tm_mon+1;
                    if(local_tm.tm_year >= 100)
                    {
                        local_asdu23_b.s_time.year = local_tm.tm_year-100;
                    }
                    else
                    {
                        local_asdu23_b.s_time.year = local_tm.tm_year;
                    }
                    
                    vsq++;
                    memcpy(temp_buf+buf_size,&local_asdu23_b,sizeof(ASDU23_B));
                    buf_size += sizeof(ASDU23_B);
                    
                    if(vsq>=8)
                    {
                        if( dp->is_uapc_debug )
                            temp_buf[1] = 0x80|vsq;
                        else
                            temp_buf[1] = vsq;
                        
                        addL1ListBufWithCheck(dp,temp_buf,prio,buf_size);
                        vsq = 0;
                    }
                }
            }
            if ((rec_flag)&&(count<max_num))
            {
                count++;
            }
            start_addr = (start_addr+pIec103->sram_wave_lock_file->header.wave_num-1)&(pIec103->sram_wave_lock_file->header.wave_num-1);
        } while((start_addr!=end_addr)&&(count<max_num));
    }
    
    // 由于上帧可能有后续标志,因而无论vsq是否为0都发送本帧
    if(vsq==0)
    {
        buf_size = 0;
        
        memcpy(temp_buf+buf_size,&local_asdu23_a,sizeof(ASDU23_A));
        buf_size += sizeof(ASDU23_A);
    }
    temp_buf[1] = vsq;

    addL1ListBufWithCheck(dp,temp_buf,prio,buf_size);

    return 0;
}

// test ok 2007-10-04
int callocWaveData(APP103 *dp, Uint32 nof_dot_num)
{
    int i;
    
    freeWaveData(dp);     // 防止意外情况的多次分配
    
    if(pIec103->wave_analog_num)
    {
        dp->nflash_wave_data.p_analog_max = (double*)calloc(pIec103->wave_analog_num,sizeof(double));
        if(dp->nflash_wave_data.p_analog_max==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_analog_max calloc failed");
            return -1;
        }
        dp->nflash_wave_data.p_analog_coef_a = (double*)calloc(pIec103->wave_analog_num,sizeof(double));
        if(dp->nflash_wave_data.p_analog_coef_a==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_analog_coef_a calloc failed");
            return -1;
        }
        dp->nflash_wave_data.p_analog_coef_b = (double*)calloc(pIec103->wave_analog_num,sizeof(double));
        if(dp->nflash_wave_data.p_analog_coef_b==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_analog_coef_b calloc failed");
            return -1;
        }
        dp->nflash_wave_data.p_analog_primary = (double*)calloc(pIec103->wave_analog_num,sizeof(double));
        if(dp->nflash_wave_data.p_analog_primary==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_analog_primary calloc failed");
            return -1;
        }
        dp->nflash_wave_data.p_analog_secondary = (double*)calloc(pIec103->wave_analog_num,sizeof(double));
        if(dp->nflash_wave_data.p_analog_secondary==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_analog_secondary calloc failed");
            return -1;
        }
        dp->nflash_wave_data.p_comtrade_base = (Uint8*)calloc(pIec103->wave_analog_num,sizeof(Uint8));
        if(dp->nflash_wave_data.p_comtrade_base==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_comtrade_base calloc failed");
            return -1;
        }
        
        // 赋初值，默认值不能为0
        for (i=0; i<pIec103->wave_analog_num; i++)
        {
            dp->nflash_wave_data.p_analog_primary[i] = 1.0;
            dp->nflash_wave_data.p_analog_secondary[i] = 1.0;
        }
        dp->nflash_wave_data.p_analog_buf = (double*)calloc(pIec103->wave_analog_num*nof_dot_num,sizeof(double));
        if(dp->nflash_wave_data.p_analog_buf==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_analog_buf calloc failed");
            return -1;
        }
    }

    if(pIec103->wave_user_bin_int16_num) 
    { 
        dp->nflash_wave_data.p_user_bin_buf = (Uint16*)calloc(pIec103->wave_user_bin_int16_num*nof_dot_num,sizeof(Uint16));
        if(dp->nflash_wave_data.p_user_bin_buf==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_user_bin_buf calloc failed");
            return -1;
        }
    }

    if(pIec103->wave_debug_bin_int16_num)
    {
        dp->nflash_wave_data.p_debug_bin_buf = (Uint16*)calloc(pIec103->wave_debug_bin_int16_num*nof_dot_num,sizeof(Uint16));
        if(dp->nflash_wave_data.p_debug_bin_buf==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_debug_bin_buf calloc failed");
            return -1;
        }
    }

    if(pIec103->all_setting_content_num)
    {
        dp->nflash_wave_data.p_set_buf = (VALUE*)calloc(pIec103->all_setting_content_num,sizeof(VALUE));
        if(dp->nflash_wave_data.p_set_buf==NULL)
        {
            PRINT_ERR_IEC103("nflash_wave_data.p_set_buf calloc failed");
            return -1;
        }
    }
    
    return 0;
}

// test ok 2007-10-04
int freeWaveData(APP103 *dp)
{
    if(pIec103->wave_analog_num)
    {
        if(dp->nflash_wave_data.p_analog_max) 
        {
            free(dp->nflash_wave_data.p_analog_max);
            dp->nflash_wave_data.p_analog_max = NULL;
        }
        if(dp->nflash_wave_data.p_analog_coef_a)
        {
            free(dp->nflash_wave_data.p_analog_coef_a);
            dp->nflash_wave_data.p_analog_coef_a = NULL;
        }
        if(dp->nflash_wave_data.p_analog_coef_b)
        {
            free(dp->nflash_wave_data.p_analog_coef_b);
            dp->nflash_wave_data.p_analog_coef_b = NULL;
        }
        if(dp->nflash_wave_data.p_analog_buf)
        {
            free(dp->nflash_wave_data.p_analog_buf);
            dp->nflash_wave_data.p_analog_buf = NULL;
        }
    }
    
    if(pIec103->wave_user_bin_int16_num) 
    { 
        if(dp->nflash_wave_data.p_user_bin_buf)
        {
            free(dp->nflash_wave_data.p_user_bin_buf);
            dp->nflash_wave_data.p_user_bin_buf = NULL;
        }
    }
    
    if(pIec103->wave_debug_bin_int16_num)
    {
        if(dp->nflash_wave_data.p_debug_bin_buf)
        {
            free(dp->nflash_wave_data.p_debug_bin_buf);
            dp->nflash_wave_data.p_debug_bin_buf = NULL;
        }
    }
    
    if(pIec103->all_setting_content_num)
    {
        if(dp->nflash_wave_data.p_set_buf)
        {
            free(dp->nflash_wave_data.p_set_buf);
            dp->nflash_wave_data.p_set_buf = NULL;
        }
    }
    
    return 0;
}

#define LOCAL_BUFFER_SIZE   (256*1024)              // 256kByte
int readWaveData(APP103 *dp, WAVE_FILE *p_wave_file, Uint32 wave_addr)
{
    Uint16 *uint16_ptr;
    char path_name[64],*p_buffer_ptr_app,err_flag=0;
    char ana_bin_num_str[8],ana_num_str[8],bin_num_str[8],*int8_ptr;
    FILE *fp;
    int ana_bin_num,ana_num,bin_num,ret_val;
    int dat_analog_value=0;
    int dat_bin_value=0;
    int16 data_analog_int16_value=0;
    Uint32 j,k,m,n,read_num,data_size;
    Uint8 comtrade_data_type=0;
    double *double_ptr;
    int lv_bin16_size=0;
    int32 file_size=0,read_round,read_size[2],onedot_size,max_dot_num,dot_num[2],local_read_size,local_dot_num,dot_num_sum=0;
    SUB_FILE_HEADER subfile_header;
    double a,b;
    float pri_value,sec_value;
    Uint8 base;
    int num;
   
    // history_wave_flag标志为1的波形不支持扰动数据方式传送
    if (p_wave_file->content[wave_addr].history_wave_flag)
    {
        PRINT_ERR_IEC103("history wave, and not send");
        return NORMAL_ERROR;
    }
     
    if (dp->wave_buffer == NULL)
    {
        dp->wave_buffer = calloc(LOCAL_BUFFER_SIZE, 1);
        if (dp->wave_buffer == NULL) 
        {
            PRINT_ERR_IEC103("Asdu26 calloc local buffer failed");
            return NORMAL_ERROR;        
        }        
    }
    p_buffer_ptr_app = dp->wave_buffer;
    
    //if (dp->last_rec_total_dot < p_wave_file->content[wave_addr].rec_total_dot_num)       // 考虑上面的逻辑会导致整个运行期间按照最大的录波点数占用内存，所以去掉该逻辑
    //{    
    //    if (callocWaveData(dp, p_wave_file->content[wave_addr].rec_total_dot_num)  <0)
    //    {
    //        dp->last_rec_total_dot = 0;
    //        PRINT_ERR_IEC103("Asdu26 callocWaveData failed");
    //        return NORMAL_ERROR;
    //    }      
    //    dp->last_rec_total_dot = p_wave_file->content[wave_addr].rec_total_dot_num;
    //}

    if (callocWaveData(dp, p_wave_file->content[wave_addr].rec_total_dot_num)  <0)
    {
        PRINT_ERR_IEC103("Asdu26 callocWaveData failed");
        return NORMAL_ERROR;
    }    

    
    // 获取系数a ,b
    sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_file->content[wave_addr].wave_file_name,"CFG");
    fp = fopen(path_name,"r");
    if(fp==NULL)
    {
        PRINT_ERR_IEC103("ASDU26 nandflash open failed,file name is %s(*.CFG)",path_name);
        return NORMAL_ERROR;
    }

    if(myfgets(p_buffer_ptr_app,8192,fp)==NULL)  // 跳过行  station_name(站名),rec_dev_id(设备ID号),rev_year(标准的版本年份) <CR/LF>
    {
        PRINT_ERR_IEC103("first line of cfg file fgets error");
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    if(myfgets(p_buffer_ptr_app,8192,fp)==NULL)  // 解析行  TT(总通道个数),##A(模拟量通道个数),##D(开关量通道个数) <CR/LF>
    {
        PRINT_ERR_IEC103("channel number fgets error");
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    int8_ptr = strtok(p_buffer_ptr_app,", ");
    if(int8_ptr) strcpy(ana_bin_num_str,int8_ptr);
    else err_flag = 1;
    int8_ptr = strtok(NULL,", ");
    if(int8_ptr) strcpy(ana_num_str,int8_ptr);
    else err_flag = 1;
    int8_ptr = strtok(NULL,", ");
    if(int8_ptr) strcpy(bin_num_str,int8_ptr);
    else err_flag = 1;
    int8_ptr = strchr(ana_num_str,'A');
    if(int8_ptr) *int8_ptr = '\0';
    else err_flag = 1;
    int8_ptr = strchr(bin_num_str,'D');
    if(int8_ptr) *int8_ptr = '\0';
    else err_flag = 1;
        
    if(err_flag)
    {
        PRINT_ERR_IEC103("cfg file strtok error");
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    sscanf(ana_bin_num_str,"%d",&ana_bin_num);
    sscanf(ana_num_str,"%d",&ana_num);
    sscanf(bin_num_str,"%d",&bin_num);
    if( (ana_bin_num!=(ana_num+bin_num))
     || (pIec103->wave_inst_user_ctrl_num!=ana_num)
     || (pIec103->wave_bin_user_ctrl_num!=bin_num) ) 
    {
        PRINT_ERR_IEC103("cfg file (ana_bin_num!=(ana_num+bin_num) || (dp->wave_inst_user_ctrl_num!=ana_num) || (dp->wave_bin_user_ctrl_num!=bin_num),file name is %s,file ana_bin=%d,ana=%d,bin=%d,103_ana=%d,103_bin=%d"
            ,path_name,ana_bin_num,ana_num,bin_num,pIec103->wave_inst_user_ctrl_num,pIec103->wave_bin_user_ctrl_num);
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    for(j=0;j<pIec103->wave_inst_user_ctrl_num;j++)
    {
        // An(模拟通道索引号),ch_id(通道描述),ph(相ID符),ccbm(被监测回路描述),uu(量纲),a(乘系数),b(偏移系数),
        // skew(失真时间us),min(最小值),max(最大值),primary(一次系数),secondary(二次系数),PS(一次/二次值选择) <CR/LF>
        p_buffer_ptr_app = dp->wave_buffer;	// 防止连续修正p_buffer_ptr_app指针后，访问溢出缓存数组，by houxd 20161019
        if(myfgets(p_buffer_ptr_app,8192,fp)==NULL)
        {
            PRINT_ERR_IEC103("channel info fgets error");
            err_flag = 1;
            break;
        }
        for(k=0;k<5;k++)
        {
            p_buffer_ptr_app = strchr(p_buffer_ptr_app,',');
            if(p_buffer_ptr_app==NULL)
            {
                PRINT_ERR_IEC103("p_buffer_ptr_app is NULL, k=%ld",k);
                err_flag = 1;
                break;
            }
            p_buffer_ptr_app++;
        }
        if(err_flag) break;        
        
        num = sscanf(p_buffer_ptr_app, "%lf,%lf,%*d,%*d,%*d,%f,%f,%c",
            &a,&b,&pri_value,&sec_value,&base);
        if (num != 5)
        {
            PRINT_ERR_IEC103("parse cfg failed");
            err_flag = 1;
            break;
        }       
        
        if(dp->nflash_wave_data.p_analog_coef_a && dp->nflash_wave_data.p_analog_coef_b)
        {
            dp->nflash_wave_data.p_analog_coef_a[j] = a;
            dp->nflash_wave_data.p_analog_coef_b[j] = b;
        }
        
        if(dp->nflash_wave_data.p_analog_primary && dp->nflash_wave_data.p_analog_secondary)
        {
            dp->nflash_wave_data.p_analog_primary[j] = pri_value;
            dp->nflash_wave_data.p_analog_secondary[j] = sec_value;
        }            
        
        if(dp->nflash_wave_data.p_comtrade_base)
        {
            dp->nflash_wave_data.p_comtrade_base[j] = (base == 'P') ? 1 : 0;            
        }
    }
    if(err_flag)
    {
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    p_buffer_ptr_app = dp->wave_buffer;
    // 获取DAT文件类型（BINARY或ASCII）
    while(1)
    {
        if(myfgets(p_buffer_ptr_app,8192,fp)==NULL)
        {
            PRINT_ERR_IEC103("dat file fgets error");
            err_flag = 1;
            break;
        }
        if(feof(fp))  // 已到文件尾
        {
            PRINT_ERR_IEC103("dat file %s have been destroried",path_name);
            err_flag = 1;
            break;
        }
        
        if((strstr(p_buffer_ptr_app,"BINARY")==NULL)
        && (strstr(p_buffer_ptr_app,"ASCII")==NULL) ) continue;
        
        if(strstr(p_buffer_ptr_app,"BINARY"))
            comtrade_data_type = 0;
        else
            comtrade_data_type = 1;
        break;
    }
    
    fclose(fp);
    
    if(err_flag)
    {
        return NORMAL_ERROR;
    }
    
    // 获取非调试部分数据
    sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_file->content[wave_addr].wave_file_name,"DAT");
    
    file_size = getOneFileSize(path_name);
    if(file_size<=0) // 没有用户级录波数据，直接置波形无效
    {
        PRINT_ERR_IEC103("getOneFileSize of %s <= 0",path_name);
        return NORMAL_ERROR;
    }
    
    onedot_size = 8 + (pIec103->wave_inst_user_ctrl_num * sizeof(int16)) + (pIec103->wave_bin_user_ctrl_num + 15) / 16 * sizeof(Uint16);
    if((p_wave_file->content[wave_addr].rec_total_dot_num*onedot_size) != file_size)       // 判断文件尺寸的正确性
    {
        PRINT_ERR_IEC103("FileSize(=%ld) of %s != rec_total_dot_num(=%ld) * onedot_size(=%ld)"
                            ,file_size
                            ,path_name
                            ,p_wave_file->content[wave_addr].rec_total_dot_num
                            ,onedot_size);
        return NORMAL_ERROR;
    }
    
    max_dot_num = LOCAL_BUFFER_SIZE / onedot_size;                     // 每次可读最大点数                
    read_size[0] = max_dot_num * onedot_size;                          // 每次最大使用缓存大小（字节单位）
    read_round = (file_size + read_size[0] - 1) / read_size[0];        // 计算读取次数
    read_size[1] = file_size % read_size[0];                           // 最后一次读取需要的缓存大小
    if(read_size[1] == 0) read_size[1] = read_size[0];                 // 整除情况下的修正
    if(read_round == 1) read_size[0] = read_size[1];                   // 仅需读取一次时修正read_size[0]
    dot_num[0] = read_size[0] / onedot_size;                           // 计算单次读取的数据点数
    dot_num[1] = read_size[1] / onedot_size;
    
    fp = fopen(path_name,"r");
    if(fp==NULL)
    {
        PRINT_ERR_IEC103("ASDU26 nandflash open failed,file name is %s(*.DAT)",path_name);
        return NORMAL_ERROR;
    }
    
    p_buffer_ptr_app = dp->wave_buffer;
    // BINARY
    if(comtrade_data_type==0)
    {
        lv_bin16_size = (pIec103->wave_bin_user_ctrl_num+15)/16;
        
//        PRINT_ERR_IEC103("user_data onedot_size=%ld, max_dot_num=%ld, read_round=%ld, read_size=%ld:%ld, dot_num=%ld:%ld"
//                    ,onedot_size
//                    ,max_dot_num
//                    ,read_round
//                    ,read_size[0]
//                    ,read_size[1]
//                    ,dot_num[0]
//                    ,dot_num[1]);

        dot_num_sum = 0;                    
        for(n=0; n<read_round; n++)
        {
            if ((n+1) != read_round)
            {
                local_read_size = read_size[0];
                local_dot_num = dot_num[0];
            }
            else
            {
                local_read_size = read_size[1];
                local_dot_num = dot_num[1];
            }
            
            p_buffer_ptr_app = dp->wave_buffer;                  // 初始化数据缓冲区指针
            read_num = fread(p_buffer_ptr_app, 1, local_read_size, fp);
            if (read_num != local_read_size)
            {
                PRINT_ERR_IEC103("n=%ld, local_read_size(=%ld) != read_num(=%ld)"
                        ,n
                        ,local_read_size
                        ,read_num);
                fclose(fp);
                return NORMAL_ERROR;
            }
            
            for(j=0;j<local_dot_num;j++)
            {                            
                if(dp->nflash_wave_data.p_analog_buf)
                {
                    int8_ptr = p_buffer_ptr_app + 8;
                    double_ptr = dp->nflash_wave_data.p_analog_buf + (j + dot_num_sum) * pIec103->wave_analog_num;
                    for(k=0;k<pIec103->wave_inst_user_ctrl_num;k++)
                    {
                        data_analog_int16_value = (*(int8_ptr+1)<<8) | *int8_ptr;
                        int8_ptr += 2;
                                            
                        *(double_ptr++) = data_analog_int16_value;
                    }
                }
                if(dp->nflash_wave_data.p_user_bin_buf)
                {
                    int8_ptr = p_buffer_ptr_app + 8 + sizeof(int16) * pIec103->wave_inst_user_ctrl_num;
                    uint16_ptr = dp->nflash_wave_data.p_user_bin_buf + (j + dot_num_sum) * pIec103->wave_user_bin_int16_num;
                    for(k=0;k<lv_bin16_size;k++)
                    {
                        dat_bin_value = (*(int8_ptr+1)<<8) | *int8_ptr;
                        int8_ptr += 2;
                    
                        *(uint16_ptr++) = dat_bin_value;
                    }
                }                                                       
                p_buffer_ptr_app += onedot_size;                            
            }
            dot_num_sum += local_dot_num;
        }
    }
    // ASCII
    else
    {
        for(j=0;j<p_wave_file->content[wave_addr].rec_total_dot_num;j++)
        {
            // 一次读取文件中的一个点数据（即ASCII格式DAT文件的一行）
            if(myfgets(p_buffer_ptr_app,8192,fp)==NULL)
            {
                PRINT_ERR_IEC103("ascii dat file fgets error");
                fclose(fp);
                return NORMAL_ERROR;
            }
            
            strtok(p_buffer_ptr_app,",\t\n ");  // n(序号)
            strtok(NULL,",\t\n ");              // timestamp(时间戳)
            for(k=0;k<pIec103->wave_inst_user_ctrl_num;k++)
            {
                int8_ptr = strtok(NULL,",\t\n ");
                sscanf(int8_ptr,"%d",&dat_analog_value);
        
                m = k;
                // 此时p_analog_buf为原始值
                if(dp->nflash_wave_data.p_analog_buf)
                    dp->nflash_wave_data.p_analog_buf[j*pIec103->wave_analog_num+m] = dat_analog_value;   
            }
            for(k=0;k<pIec103->wave_bin_user_ctrl_num;k++)
            {
                int8_ptr = strtok(NULL,",\t\n ");
                sscanf(int8_ptr,"%d",&dat_bin_value);
        
                m = k;
                if(dp->nflash_wave_data.p_user_bin_buf)
                {
                    if(dat_bin_value)
                        dp->nflash_wave_data.p_user_bin_buf[j*pIec103->wave_user_bin_int16_num+(m>>4)] |= (1<<(m&0x0f));
                    else
                        dp->nflash_wave_data.p_user_bin_buf[j*pIec103->wave_user_bin_int16_num+(m>>4)] &= ~(1<<(m&0x0f));
                }
            }
        }
    }

    fclose(fp);
    
    if((dp->is_uapc_debug) && ((pIec103->wave_inst_debug_ctrl_num) || (pIec103->wave_bin_debug_ctrl_num)))
    {
        // 获取调试部分数据
        sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_file->content[wave_addr].wave_file_name,"DBG");
        
        file_size = getOneFileSize(path_name);
        if(file_size<0)
        {
            PRINT_ERR_IEC103("getOneFileSize of %s < 0",path_name);
            return NORMAL_ERROR;
        }
        
        if(file_size==0)
            onedot_size = 0;
        else
            onedot_size = 8 + (pIec103->wave_inst_debug_ctrl_num * sizeof(int16)) + (pIec103->wave_bin_debug_ctrl_num + 15) / 16 * sizeof(Uint16);
        if((p_wave_file->content[wave_addr].rec_total_dot_num*onedot_size) != file_size)       // 判断文件尺寸的正确性
        {
           PRINT_ERR_IEC103("FileSize(=%ld) of %s != rec_total_dot_num(=%ld) * onedot_size(=%ld)"
                                ,file_size
                                ,path_name
                                ,p_wave_file->content[wave_addr].rec_total_dot_num
                                ,onedot_size);
            return NORMAL_ERROR;
        }
        
        if(onedot_size)
            max_dot_num = LOCAL_BUFFER_SIZE / onedot_size;                 // 每次可读最大点数                
        else
            max_dot_num = 0;
        read_size[0] = max_dot_num * onedot_size;                          // 每次最大使用缓存大小（字节单位）
        if(onedot_size&&read_size[0])
        {
            read_round = (file_size + read_size[0] - 1) / read_size[0];    // 计算读取次数
            read_size[1] = file_size % read_size[0];                       // 最后一次读取需要的缓存大小
        }
        else
        {
            read_round = 0;                                                // 如果没有调试级录波，则置0；仅录用户级波形
            read_size[1] = 0;                                              // 置0
        }
        if(read_size[1] == 0) read_size[1] = read_size[0];                 // 整除情况下的修正
        if(read_round == 1) read_size[0] = read_size[1];                   // 仅需读取一次时修正read_size[0]
        if(onedot_size)
        {
            dot_num[0] = read_size[0] / onedot_size;                       // 计算单次读取的数据点数
            dot_num[1] = read_size[1] / onedot_size;                    
        }
        else
        {
            dot_num[0] = 0;
            dot_num[1] = 0;
        }
        
        fp = fopen(path_name,"r");
        if(fp==NULL)
        {
            PRINT_ERR_IEC103("ASDU26 nandflash open failed,file name is %s(*.DBG)",path_name);
            return NORMAL_ERROR;
        }

        lv_bin16_size = (pIec103->wave_bin_debug_ctrl_num+15)/16;
        
//        PRINT_ERR_IEC103("debug_data onedot_size=%ld, max_dot_num=%ld, read_round=%ld, read_size=%ld:%ld, dot_num=%ld:%ld"
//                    ,onedot_size
//                    ,max_dot_num
//                    ,read_round
//                    ,read_size[0]
//                    ,read_size[1]
//                    ,dot_num[0]
//                    ,dot_num[1]);

        dot_num_sum = 0;
        for(n=0; n<read_round; n++)
        {
            if ((n+1) != read_round)
            {
                local_read_size = read_size[0];
                local_dot_num = dot_num[0];
            }
            else
            {
                local_read_size = read_size[1];
                local_dot_num = dot_num[1];
            }
            
            p_buffer_ptr_app = dp->wave_buffer;                  // 初始化数据缓冲区指针
            read_num = fread(p_buffer_ptr_app, 1, local_read_size, fp);
            if (read_num != local_read_size)
            {
                PRINT_ERR_IEC103("n=%ld, local_read_size(=%ld) != read_num(=%ld)"
                        ,n
                        ,local_read_size
                        ,read_num);
                        
                fclose(fp);
                return NORMAL_ERROR;
            }
            
            for(j=0;j<local_dot_num;j++)
            {                            
                if(dp->nflash_wave_data.p_analog_buf)
                {
                    int8_ptr = p_buffer_ptr_app + 8;
                    double_ptr = dp->nflash_wave_data.p_analog_buf + (j + dot_num_sum) * pIec103->wave_analog_num + pIec103->wave_inst_user_ctrl_num;
                    for(k=0;k<pIec103->wave_inst_debug_ctrl_num;k++)
                    {
                        data_analog_int16_value = (*(int8_ptr+1)<<8) | *int8_ptr;
                        int8_ptr += 2;
                                            
                        *(double_ptr++) = data_analog_int16_value;
                    }
                }
                if(dp->nflash_wave_data.p_debug_bin_buf)
                {
                    int8_ptr = p_buffer_ptr_app + 8 + sizeof(int16) * pIec103->wave_inst_debug_ctrl_num;
                    uint16_ptr = dp->nflash_wave_data.p_debug_bin_buf + (j + dot_num_sum) * pIec103->wave_debug_bin_int16_num;
                    for(k=0;k<lv_bin16_size;k++)
                    {
                        dat_bin_value = (*(int8_ptr+1)<<8) | *int8_ptr;
                        int8_ptr += 2;
                    
                        *(uint16_ptr++) = dat_bin_value;
                    }
                }
                p_buffer_ptr_app += onedot_size;                            
            }
            dot_num_sum += local_dot_num;
        }
        
        fclose(fp);
    }
    
    // 获取模拟量最大、最小值
    sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_file->content[wave_addr].wave_file_name,"CMP");
    fp = fopen(path_name,"rb");
    if(fp==NULL)
    {
        PRINT_ERR_IEC103("nandflash open failed,file name is %s",path_name);
        return NORMAL_ERROR;
    }

    ret_val = getSubFileHeader(fp, SUB_FILE_INDEX_MAX, &subfile_header);
    if(ret_val == NORMAL_ERROR)
    {
        PRINT_ERR_IEC103("get header of subfile(\"MAX\") failed, file_name=\"%s\"", p_wave_file->content[wave_addr].wave_file_name);
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    if(subfile_header.file_length > LOCAL_BUFFER_SIZE)
    {
        PRINT_ERR_IEC103("subfile_length(=%ld) > LOCAL_BUFFER_SIZE(=%ld)", subfile_header.file_length, (Uint32)LOCAL_BUFFER_SIZE);
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    p_buffer_ptr_app = dp->wave_buffer;                  // 初始化数据缓冲区指针
    ret_val = getSubFileContent(fp, subfile_header, p_buffer_ptr_app);
    if(ret_val == NORMAL_ERROR)
    {
        PRINT_ERR_IEC103("get content of subfile(\"MAX\") failed, file_name=\"%s\"", p_wave_file->content[wave_addr].wave_file_name);
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    if(dp->nflash_wave_data.p_analog_max)
    {       
//        for(k=0;k<pIec103->wave_inst_user_ctrl_num;k++)
//        {
//            read_num = fread(&double_value,sizeof(double),1,fp);
//            dp->nflash_wave_data.p_analog_max[k] = double_value;
//        }
//        for(k=0;k<pIec103->wave_inst_debug_ctrl_num;k++)
//        {
//            read_num = fread(&double_value,sizeof(double),1,fp);
//            dp->nflash_wave_data.p_analog_max[pIec103->wave_inst_user_ctrl_num+k] = double_value;
//        }

        data_size = (pIec103->wave_inst_user_ctrl_num + pIec103->wave_inst_debug_ctrl_num) * sizeof(double);
        memcpy((void*)dp->nflash_wave_data.p_analog_max, p_buffer_ptr_app, data_size);
        p_buffer_ptr_app += data_size;
    }
    if(dp->nflash_wave_data.p_analog_coef_a && dp->nflash_wave_data.p_analog_coef_b)
    {
//        for(k=0;k<pIec103->wave_inst_debug_ctrl_num;k++)
//        {
//            read_num = fread(&double_value,sizeof(double),1,fp);
//            dp->nflash_wave_data.p_analog_coef_a[pIec103->wave_inst_user_ctrl_num+k] = double_value;
//        }
//        for(k=0;k<pIec103->wave_inst_debug_ctrl_num;k++)
//        {
//            read_num = fread(&double_value,sizeof(double),1,fp);
//            dp->nflash_wave_data.p_analog_coef_b[pIec103->wave_inst_user_ctrl_num+k] = double_value;
//        }

        data_size = pIec103->wave_inst_debug_ctrl_num * sizeof(double);
        memcpy((void*)&dp->nflash_wave_data.p_analog_coef_a[pIec103->wave_inst_user_ctrl_num], p_buffer_ptr_app, data_size);
        p_buffer_ptr_app += data_size;
        memcpy((void*)&dp->nflash_wave_data.p_analog_coef_b[pIec103->wave_inst_user_ctrl_num], p_buffer_ptr_app, data_size);
    }
    
    fclose(fp);
        
    dp->nflash_wave_data.content = p_wave_file->content[wave_addr];
    dp->nandflash_wave_addr = wave_addr;
        
    return NORMAL_SUCCESS;
}

// 扰动数据传输准备就绪
// test ok 2007-10-04
int genrtAsdu26(APP103 *dp,Uint16 fan)
{
    Uint16 local_freq=10,local_nof,local_noe;
    Uint32 start_addr,end_addr,wave_addr=0,local_ms,local_acc_num,no_fan=0;
    time_t local_time_t;
    struct tm local_tm;
    Uint32 i;
    int buf_size=0;
    ASDU26 local_asdu26;
    char temp_buf[256];
    WAVE_FILE *p_wave_file;

    // 搜索原始存储波形         
    p_wave_file = pIec103->sram_wave_file;
    if(p_wave_file->header.wave_gate==p_wave_file->header.wave_num)
    {
        start_addr = p_wave_file->header.wave_addr;
        end_addr = start_addr;
    }
    else
    {
        // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
        start_addr = (p_wave_file->header.wave_addr-p_wave_file->header.wave_gate)
                    &(p_wave_file->header.wave_num-1);
        end_addr = p_wave_file->header.wave_addr;
    }
    
    if(p_wave_file->header.wave_gate)
    {
        do {
            for(i=0;i<p_wave_file->content[start_addr].wave_fan_num;i++)
            {
                if(p_wave_file->content[start_addr].wave_fan[i].fan!=fan) continue;
                no_fan = 1;
                wave_addr = start_addr;
                dp->fan_index = i;
                dp->asdu26_fan = fan;
                break;
            }
            
            start_addr = (start_addr+1)&(p_wave_file->header.wave_num-1);
        } while( (start_addr!=end_addr) && (no_fan==0) );
    }

    if(no_fan == 0)     // 搜索历史锁存波形
    {
        p_wave_file = pIec103->sram_wave_lock_file;
        if(p_wave_file->header.wave_gate==p_wave_file->header.wave_num)
        {
            start_addr = p_wave_file->header.wave_addr;
            end_addr = start_addr;
        }
        else
        {
            // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
            start_addr = (p_wave_file->header.wave_addr-p_wave_file->header.wave_gate)
                        &(p_wave_file->header.wave_num-1);
            end_addr = p_wave_file->header.wave_addr;
        }
        
        if(p_wave_file->header.wave_gate)
        {
            do {
                for(i=0;i<p_wave_file->content[start_addr].wave_fan_num;i++)
                {
                    if(p_wave_file->content[start_addr].wave_fan[i].fan!=fan) continue;
           
                    no_fan = 1;
                    wave_addr = start_addr;
                    dp->fan_index = i;
                    dp->asdu26_fan = fan;
                    break;
                }
                
                start_addr = (start_addr+1)&(p_wave_file->header.wave_num-1);
            } while( (start_addr!=end_addr) && (no_fan==0) );
        }
    }

    if(no_fan == 1)
    {
        // 读取波形数据，出错返回-1
        if ((dp->last_wave_addr!=wave_addr)&&(readWaveData(dp, p_wave_file, wave_addr) < 0))           
        {
            dp->nandflash_wave_addr = 0xFFFF; // 置无效波形地址,以使得保护自己可以中断扰动传输
            dp->last_wave_addr = 0x10000;     // 出错则付初值，防止有问题
        }
        else
        {
            dp->last_wave_addr = wave_addr;	  // 读正确则更新地址
        }
    }
    
    if( (no_fan==0) || (dp->nandflash_wave_addr==0xFFFF) ) 
    {
        // 由继电保护所中止的扰动数据传输结束
        genrtAsdu31(dp,fan,0,34);
        PRINT_ERR_IEC103("wave not find and 103 asdu26 terminate!");
        return -1;
    }
    if (dp->is_uapc_debug)
        local_acc_num = pIec103->wave_inst_user_ctrl_num+pIec103->wave_inst_debug_ctrl_num;
    else
        local_acc_num = pIec103->wave_inst_user_ctrl_num;
    if (local_acc_num > 254) local_acc_num = 254;
    
    local_asdu26.type = 0x1a;
    local_asdu26.vsq = IEC103_VSQ;
    local_asdu26.cot = 31;
    local_asdu26.com_addr = dp->addr;
    local_asdu26.fun = pIec103->main_function_type;
    local_asdu26.unused1 = 0;
    local_asdu26.unused2 = 0;
    local_asdu26.tov = 0x01;
    local_asdu26.fan_l = LSB(fan);
    local_asdu26.fan_h = MSB(fan);                   // 故障序号FAN
    local_nof = dp->nflash_wave_data.content.nof;
    local_asdu26.nof_l = LSB(local_nof);
    local_asdu26.nof_h = MSB(local_nof);             // 电网故障序号NOF
    local_asdu26.noc = local_acc_num;                // 通道数目NOC
    local_noe = dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_end
               -dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_start;
    local_asdu26.noe_l = LSB(local_noe);             // 一个通道信息元素的数目NOE（一次FAN中一个通道的录波点数）
    local_asdu26.noe_h = MSB(local_noe); 
    if(dp->nflash_wave_data.content.wave_fan[dp->fan_index].freq)
        local_freq = 1000000/dp->nflash_wave_data.content.wave_fan[dp->fan_index].freq;
    local_asdu26.intvl_l = LSB(local_freq);          // 信息元素间的间隔(us)INT（相当于录波频率）
    local_asdu26.intvl_h = MSB(local_freq);
    
    local_time_t = dp->nflash_wave_data.content.wave_fan[dp->fan_index].fan_start_time_s;
    localtime_r(&local_time_t, &local_tm);
    local_ms = local_tm.tm_sec*1000+dp->nflash_wave_data.content.wave_fan[dp->fan_index].fan_start_time_ms;
    
    local_asdu26.f_time.ms_l = LSB(local_ms);
    local_asdu26.f_time.ms_h = MSB(local_ms);
    local_asdu26.f_time.minu = local_tm.tm_min;
    local_asdu26.f_time.hour = local_tm.tm_hour;
    
    memcpy(temp_buf,&local_asdu26,sizeof(ASDU26));
    buf_size += sizeof(ASDU26);

    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    return 0;
}

// 被记录的通道传输准备就绪
// test ok 2007-10-04
void genrtAsdu27(APP103 *dp,Uint16 fan,Uint8 acc)
{
    Uint16 n_acc,local_acc_num;
    Uint32 i,k;
    //DESCRIPTION *p_signal_desc; // 消除cgel not used告警
    float local_f_value;
    int buf_size=0;
    ASDU27 local_asdu27;
    char temp_buf[256];
    Uint32 const *lv_p_data;

    if( (dp->asdu26_fan!=fan) || (dp->nandflash_wave_addr==0xFFFF) )
    {
        // 由继电保护终止的带标志的通道传输的结束
        genrtAsdu31(dp,fan,0,37);
        return;
    }
    
    local_asdu27.type = 0x1b;
    local_asdu27.vsq = IEC103_VSQ;
    local_asdu27.cot = 31;
    local_asdu27.com_addr = dp->addr;
    local_asdu27.fun = pIec103->main_function_type;
    local_asdu27.unused1 = 0;
    local_asdu27.unused2 = 0;
    local_asdu27.tov = 0x01;                                        // 扰动值类型TOV
    local_asdu27.fan_l = LSB(fan);
    local_asdu27.fan_h = MSB(fan);                                  // 故障序号FAN
    local_asdu27.acc = acc;                                         // 实际通道序号ACC
    
    if (dp->is_uapc_debug)
        local_acc_num = pIec103->wave_inst_user_ctrl_num+pIec103->wave_inst_debug_ctrl_num;
    else
        local_acc_num = pIec103->wave_inst_user_ctrl_num;
    if (local_acc_num > 254) local_acc_num = 254;

    for(n_acc=0;n_acc<local_acc_num;n_acc++) 
        if(acc == pIec103->acc_number[n_acc]) break;
    if(n_acc>=local_acc_num)
    {
        genrtAsdu31(dp,fan,0,37);          // 通道号不对应则终止通道传输
        return;
    }
    
    k = 0;
    for(i=0;i<pIec103->wave_inst_user_refer_table->num+pIec103->wave_inst_debug_refer_table->num;i++)
    {
        if(pIec103->p_wave_analog_ctrl_value[i]) k++;
        if(k && ((k-1)==n_acc) ) break;
    }
    //p_signal_desc = pIec103->wave_analog_description[i]; // 消除cgel not used告警
                                    
    // 一次额定值 (暂时一次额定值等于二次额定值)
    local_f_value = dp->nflash_wave_data.p_analog_primary[n_acc];
    lv_p_data = (Uint32 const *)(&local_f_value);
    for(i=0;i<4;i++)
        local_asdu27.rpv[i] = ((*lv_p_data) >> (i * 8)) & 0xff;//*((char*)(&local_f_value)+4-1-i);
    
    // 二次额定值
    local_f_value = dp->nflash_wave_data.p_analog_secondary[n_acc];
    lv_p_data = (Uint32 const *)(&local_f_value);
    for(i=0;i<4;i++)
        local_asdu27.rsv[i] = ((*lv_p_data) >> (i * 8)) & 0xff;//*((char*)(&local_f_value)+4-1-i);
    
    // 参比因子(为系数a的倒数) 由于没有考虑系数b，因而在WAVE参数comtrade_coef_b_zero为0的情况下，上送数据有误差或错误
    if(dp->nflash_wave_data.p_analog_coef_a && dp->nflash_wave_data.p_analog_coef_a[n_acc])
        local_f_value = 1.0/dp->nflash_wave_data.p_analog_coef_a[n_acc];
    
    // 如果从波形读到的数据是一次值，则上送时，a要进行缩小prm/sec倍，对应着参比因子放大prm/sec倍，扰动数据只支持二次值上送
    if((dp->nflash_wave_data.p_comtrade_base[n_acc]==1)&&(dp->nflash_wave_data.p_analog_secondary[n_acc]))
    {
        local_f_value *= (dp->nflash_wave_data.p_analog_primary[n_acc]/dp->nflash_wave_data.p_analog_secondary[n_acc]);
    }    

    lv_p_data = (Uint32 const *)(&local_f_value);
    for(i=0;i<4;i++)
        local_asdu27.rfa[i] = ((*lv_p_data) >> (i * 8)) & 0xff;//*((char*)(&local_f_value)+4-1-i);

    memcpy(temp_buf+buf_size,&local_asdu27,sizeof(ASDU27));
    buf_size += sizeof(ASDU27);

    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    return;
}

// 带标志的状态变位传输准备就绪
// test ok 2007-10-04
void genrtAsdu28(APP103 *dp,Uint16 fan)
{
    int buf_size=0;
    ASDU28 local_asdu28;
    char temp_buf[256];
    
    if( (dp->asdu26_fan!=fan) || (dp->nandflash_wave_addr==0xFFFF) )
    {
        // 由继电保护终止的带标志的状态变位传输的结束
        genrtAsdu31(dp,fan,0,40);
        return;
    }

    local_asdu28.type = 0x1c;
    local_asdu28.vsq = IEC103_VSQ;
    local_asdu28.cot = 31;
    local_asdu28.com_addr = dp->addr;
    local_asdu28.fun = pIec103->main_function_type;
    local_asdu28.unused1 = 0;
    local_asdu28.unused2 = 0;
    local_asdu28.unused3 = 0;
    local_asdu28.fan_l = LSB(fan);
    local_asdu28.fan_h = MSB(fan);                                       // 故障序号FAN

    memcpy(temp_buf+buf_size,&local_asdu28,sizeof(ASDU28));
    buf_size += sizeof(ASDU28);

    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    return;
}

// test ok 2007-10-04
void freeStChgData(APP103 *dp)
{
    if(dp->state_chg)
    {
        free(dp->state_chg);
        dp->state_chg = NULL;
    }
}

// test ok 2007-10-04
int callocStChgData(APP103 *dp)
{
    freeStChgData(dp); // 防止意外情况的多次分配
    
    dp->state_chg = calloc(dp->num_state_chg,sizeof(STATE_CHG));
    if(dp->state_chg==NULL)
    {
        PRINT_ERR_IEC103("callocStChgData failed");
        return -1;
    }

    return 0;
}

// 对应于FAN号的状态变位（本个FAN对应的所有状态变位）
// test ok 2007-10-04
int arrngStChg(APP103 *dp,Uint16 fan,Uint8 get_data_flag)
{
    Uint32 i,n,m,sc=0,dot_num,init_dot_tap,new_dot_tap;
    Uint8* p_local_state_old,local_state_value=0;
    Uint8 local_state_new=0;

    if( (dp->asdu26_fan!=fan) || (dp->nandflash_wave_addr==0xFFFF) )
    {
        // 由继电保护终止的带标志的状态变位传输的结束
        genrtAsdu31(dp,fan,0,40);
        return -1;
    }
    
    p_local_state_old = (Uint8 *)calloc(pIec103->wave_bin_bit_num,sizeof(Uint8));
    if(p_local_state_old==NULL)
    {
        PRINT_ERR_IEC103("asdu29 calloc fail");
        return -1;
    }

    // 状态量初始值
    init_dot_tap = dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_start;
    m = 0;
    for(i=0;i<pIec103->wave_bin_user_refer_table->num;i++)
    {
        // 是否上送控制
        if(pIec103->p_wave_bin_ctrl_value[i]==0) continue;
        
        if(dp->nflash_wave_data.p_user_bin_buf)
            local_state_value = (dp->nflash_wave_data.p_user_bin_buf[init_dot_tap*pIec103->wave_user_bin_int16_num+(m>>4)]>>(m&0x0f))&0x01;
        p_local_state_old[i] = local_state_value;
        if(get_data_flag)
        {
            dp->state_chg[sc].tap = 0;
            dp->state_chg[sc].fun = pIec103->p_wave_bin_fun_value[i];
            dp->state_chg[sc].inf = pIec103->p_wave_bin_inf_value[i];
            dp->state_chg[sc].gin = pIec103->p_wave_bin_gin_value[i];
            dp->state_chg[sc].dpi = local_state_value+1;
        }
        sc++;
        m++;
    }
    // 内部变量只上送DBG口
    if(dp->is_uapc_debug)
    {
        m = 0;
        for(i=0;i<pIec103->wave_bin_debug_refer_table->num;i++)
        {
            // 是否上送控制
            if(pIec103->p_wave_bin_ctrl_value[pIec103->wave_bin_user_refer_table->num+i]==0) continue;

            if(dp->nflash_wave_data.p_debug_bin_buf)
                local_state_value = (dp->nflash_wave_data.p_debug_bin_buf[init_dot_tap*pIec103->wave_debug_bin_int16_num+(m>>4)]>>(m&0x0f))&0x01;
            p_local_state_old[i+pIec103->wave_bin_user_refer_table->num] = local_state_value;
            if(get_data_flag)
            {
                dp->state_chg[sc].tap = 0;
                dp->state_chg[sc].fun = pIec103->p_wave_bin_fun_value[pIec103->wave_bin_user_refer_table->num+i];
                dp->state_chg[sc].inf = pIec103->p_wave_bin_inf_value[pIec103->wave_bin_user_refer_table->num+i];
                dp->state_chg[sc].gin = pIec103->p_wave_bin_gin_value[pIec103->wave_bin_user_refer_table->num+i];
                dp->state_chg[sc].dpi = local_state_value+1;
            }
            sc++;
            m++;
        }
    }
    
    // 状态量变化值
    dot_num = dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_end
             -dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_start;
    
    // 跳过初始值点
    for(n=1;n<dot_num;n++)
    {
        new_dot_tap = dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_start+n;
        m = 0;
        for(i=0;i<pIec103->wave_bin_user_refer_table->num;i++)
        {
            // 是否上送控制
            if(pIec103->p_wave_bin_ctrl_value[i]==0) continue;

            if(dp->nflash_wave_data.p_user_bin_buf)
                local_state_new = (dp->nflash_wave_data.p_user_bin_buf[(init_dot_tap+n)*pIec103->wave_user_bin_int16_num+(m>>4)]>>(m&0x0f))&0x01;
            if(local_state_new!=p_local_state_old[i])
            {
                if(get_data_flag)
                {
                    dp->state_chg[sc].tap = new_dot_tap-init_dot_tap;
                    dp->state_chg[sc].fun = pIec103->p_wave_bin_fun_value[i];
                    dp->state_chg[sc].inf = pIec103->p_wave_bin_inf_value[i];
                    dp->state_chg[sc].gin = pIec103->p_wave_bin_gin_value[i];
                    dp->state_chg[sc].dpi = local_state_new+1;
                }
                sc++;
                p_local_state_old[i] = local_state_new;
            }
            m++;
        }
        // 内部变量只上送DBG口
        if(dp->is_uapc_debug)
        {
            m = 0;
            for(i=0;i<pIec103->wave_bin_debug_refer_table->num;i++)
            {
                // 是否上送控制
                if(pIec103->p_wave_bin_ctrl_value[pIec103->wave_bin_user_refer_table->num+i]==0) continue;

                if(dp->nflash_wave_data.p_debug_bin_buf)
                    local_state_new = (dp->nflash_wave_data.p_debug_bin_buf[(init_dot_tap+n)*pIec103->wave_debug_bin_int16_num+(m>>4)]>>(m&0x0f))&0x01;
                if(local_state_new!=p_local_state_old[pIec103->wave_bin_user_refer_table->num+i])
                {
                    if(get_data_flag)
                    {
                        dp->state_chg[sc].tap = new_dot_tap-init_dot_tap;
                        dp->state_chg[sc].fun = pIec103->p_wave_bin_fun_value[pIec103->wave_bin_user_refer_table->num+i];
                        dp->state_chg[sc].inf = pIec103->p_wave_bin_inf_value[pIec103->wave_bin_user_refer_table->num+i];
                        dp->state_chg[sc].gin = pIec103->p_wave_bin_gin_value[pIec103->wave_bin_user_refer_table->num+i];
                        dp->state_chg[sc].dpi = local_state_new+1;
                    }
                    sc++;
                    p_local_state_old[pIec103->wave_bin_user_refer_table->num+i] = local_state_new;
                }
                m++;
            }
        }
    }
    dp->num_state_chg = sc;
    
    free(p_local_state_old);
    p_local_state_old = NULL;
    
    return 0;
}

// 带标志的状态变位传输
// test ok 2007-10-04
int genrtAsdu29(APP103 *dp,Uint16 fan)
{
    Uint8   numot=0;
    Uint16  tap=0;
    Uint32  j;
    int  buf_size=0;
    ASDU29_A local_asdu29_a;
    ASDU29_B local_asdu29_b;
    char temp_buf[256];

    if( (dp->asdu26_fan!=fan) || (dp->nandflash_wave_addr==0xFFFF) )
    {
        // 由继电保护终止的带标志的状态变位传输的结束
        genrtAsdu31(dp,fan,0,40);
        return -1;
    }

    local_asdu29_a.type = 0x1d;
    local_asdu29_a.vsq = IEC103_VSQ;
    local_asdu29_a.cot = 31;
    local_asdu29_a.com_addr = dp->addr;
    local_asdu29_a.fun = pIec103->main_function_type;
    local_asdu29_a.unused = 0x00;
    local_asdu29_a.fan_l = LSB(fan);
    local_asdu29_a.fan_h = MSB(fan);                                 // 故障序号FAN
    local_asdu29_a.numot = 0;

    buf_size = sizeof(ASDU29_A);

    for(j=0;j<dp->num_state_chg;j++) 
    {
        // 一帧最多传送24个数据 且必须时标TAP相同
        if( (numot>=24) || (dp->state_chg[j].tap!=tap) ) 
        {
            local_asdu29_a.numot = numot;
            local_asdu29_a.tap_l = LSB(tap);
            local_asdu29_a.tap_h = MSB(tap);
            
            memcpy(temp_buf+0,&local_asdu29_a,sizeof(ASDU29_A));

            addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

            // 为下一帧做准备

            buf_size = sizeof(ASDU29_A);
            numot = 0;
            tap = dp->state_chg[j].tap;
        }

//        if((Mode103[unit]!=0)||(unit==ETHNET1)||(unit==RSDBG)) {              // 标准103
            local_asdu29_b.fun = dp->state_chg[j].fun;
            local_asdu29_b.inf = dp->state_chg[j].inf;
            local_asdu29_b.dpi = dp->state_chg[j].dpi;
//        }
//        else {
//          local_asdu29_b.fun = LSB(dp->state_chg[unit][j].gin);
//          local_asdu29_b.inf = MSB(dp->state_chg[unit][j].gin);
//          local_asdu29_b.dpi = dp->state_chg[unit][j].dpi;
//        }
        numot++;
        
        memcpy(temp_buf+buf_size,&local_asdu29_b,sizeof(ASDU29_B));
        buf_size += sizeof(ASDU29_B);
    }

    // 处理最后一帧
    if(numot)
    {
        local_asdu29_a.numot = numot;
        local_asdu29_a.tap_l = LSB(tap);
        local_asdu29_a.tap_h = MSB(tap);
        
        memcpy(temp_buf+0,&local_asdu29_a,sizeof(ASDU29_A));

        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    }
    
    // 不带中止的带标志的状态变位的传输的结束
    genrtAsdu31(dp,fan,0,38);

    return 0;
}

// 传输扰动值
// test ok 2007-10-04
int genrtAsdu30(APP103 *dp,Uint16 fan,Uint8 acc)
{
    Uint32 local_acc_num,frame_num,each_frame_dot_num,last_frame_dot_num;
    Uint16 n_acc;
    int local_smpl_data;
    double local_double_value;
    Uint32 m,j,total_dot_num,init_dot_start;
    int buf_size=0;
    ASDU30_A local_asdu30_a;
    ASDU30_B local_asdu30_b;
    char temp_buf[256];

    if( (dp->asdu26_fan!=fan) || (dp->nandflash_wave_addr==0xFFFF) )
    {
        // 由继电保护终止的带标志的通道传输的结束
        genrtAsdu31(dp,fan,0,37);
        return -1;
    }

    if (dp->is_uapc_debug)
        local_acc_num = pIec103->wave_inst_user_ctrl_num+pIec103->wave_inst_debug_ctrl_num;
    else
        local_acc_num = pIec103->wave_inst_user_ctrl_num;
    if (local_acc_num > 254) local_acc_num = 254;

    for(n_acc=0;n_acc<local_acc_num;n_acc++) 
        if(acc == pIec103->acc_number[n_acc]) break;
    if(n_acc>=local_acc_num)
    {
        genrtAsdu31(dp,fan,0,37);          // 通道号不对应则终止通道传输
        return -1;
    }
    
    init_dot_start = dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_start;
    total_dot_num = dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_end
                   -dp->nflash_wave_data.content.wave_fan[dp->fan_index].wave_start;
    frame_num = (total_dot_num+NUM_SMPL_EACH_CYCLE-1)/NUM_SMPL_EACH_CYCLE;
    last_frame_dot_num = total_dot_num%NUM_SMPL_EACH_CYCLE;
             
    local_asdu30_a.type = 0x1e;
    local_asdu30_a.vsq = IEC103_VSQ;
    local_asdu30_a.cot = 31;
    local_asdu30_a.com_addr = dp->addr;
    local_asdu30_a.fun = pIec103->main_function_type;
    local_asdu30_a.unused1 = 0x00;
    local_asdu30_a.unused2 = 0x00;
    local_asdu30_a.tov = 0x01;
    local_asdu30_a.fan_l = LSB(fan);
    local_asdu30_a.fan_h = MSB(fan);
    local_asdu30_a.acc = acc;

    for(m=0;m<frame_num;m++) 
    {
        local_asdu30_a.nfe_l = LSB(m*NUM_SMPL_EACH_CYCLE);
        local_asdu30_a.nfe_h = MSB(m*NUM_SMPL_EACH_CYCLE);

        if(m!=(frame_num-1))
            each_frame_dot_num = NUM_SMPL_EACH_CYCLE;
        else
        {
            if(last_frame_dot_num)
                each_frame_dot_num = last_frame_dot_num;
            else
                each_frame_dot_num = NUM_SMPL_EACH_CYCLE;
        }
        local_asdu30_a.ndv = each_frame_dot_num;
        
        buf_size = 0;
        memcpy(temp_buf+buf_size,&local_asdu30_a,sizeof(ASDU30_A));
        buf_size += sizeof(ASDU30_A);

        for(j=0;j<each_frame_dot_num;j++) 
        {
            if( dp->nflash_wave_data.p_analog_buf)
                local_double_value = dp->nflash_wave_data.p_analog_buf[(init_dot_start+m*NUM_SMPL_EACH_CYCLE+j)*pIec103->wave_analog_num+n_acc];
            else
                local_double_value = 0;
            local_smpl_data = rint(local_double_value);
            local_asdu30_b.sdv_l = LSB(local_smpl_data);
            local_asdu30_b.sdv_h = MSB(local_smpl_data);
            
            memcpy(temp_buf+buf_size,&local_asdu30_b,sizeof(ASDU30_B));
            buf_size += sizeof(ASDU30_B);
        }
        
        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    }
    
    // 不带中止的通道的传输结束
    genrtAsdu31(dp,fan,acc,35);
    
    return 0;
}

// 扰动数据传输结束
// test ok 2007-10-04
void genrtAsdu31(APP103 *dp,Uint16 fan,Uint8 acc,Uint8 too)
{
    int buf_size=0;
    ASDU31   local_asdu31;
    char temp_buf[256];
    
    local_asdu31.type = 0x1f;
    local_asdu31.vsq = IEC103_VSQ;
    local_asdu31.cot = 31;
    local_asdu31.com_addr = dp->addr;
    local_asdu31.fun = pIec103->main_function_type;
    local_asdu31.unused = 0;
    local_asdu31.too = too;
    local_asdu31.tov = 0x01;
    local_asdu31.fan_l = LSB(fan);
    local_asdu31.fan_h = MSB(fan);
    local_asdu31.acc = acc;
    
    memcpy(temp_buf+buf_size,&local_asdu31,sizeof(ASDU31));
    buf_size += sizeof(ASDU31);
    
    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    return;
}

// ----------------------------------------------------------------------------
//      以文件形式直接传送波形
// ----------------------------------------------------------------------------
void fileTrans(APP103 *dp,ASDU221_227 *asdu)
{
    Uint16 nof,local_index;
    int m;

    if( dp->wave_send_way==0 ) return;
    if( asdu->vsq!=0x81 ) return;
    if( asdu->cot!=0x82 ) return;

    nof = (asdu->fnam_h<<8) | asdu->fnam_l;
    
    if( (asdu->scq_afq==2)&&(asdu->type==221)
    && pIec103->mon_block_state
    && (dp->is_uapc_debug==0) )   // 若为召唤文件命令,则考虑监视方向闭锁功能,其他命令正常处理
    {
        dp->filetrand_snam_finsish = 0xFF;         // 带停止激活的节传输
        genrtAsdu226(dp,asdu->inf,nof,asdu->snam,1,asdu);
        return;
    }

    if(asdu->type==221)
    {
        switch(asdu->scq_afq) 
        {
            case 1:                                             // 选择文件
                genrtAsdu223(dp,asdu->inf,nof,asdu);
                break;
            case 2:                                             // 召唤文件 (准备第一节)
                genrtAsdu224(dp,asdu->inf,nof,asdu->snam,asdu);
                break;
            case 3:                                             // 停止激活文件
                dp->filetrand_snam_finsish = 0xFF;         // 带停止激活的节传输
                genrtAsdu226(dp,asdu->inf,nof,asdu->snam,1,asdu);
                break;
            case 4:                                             // 删除文件 (不支持)
                break;
            case 5:                                             // 召唤节
                genrtAsdu225(dp,asdu->inf,nof,asdu->snam,asdu);
                genrtAsdu226(dp,asdu->inf,nof,asdu->snam,0,asdu);      // 段传输结束
                break;
            case 6:                                             // 停止激活节
                dp->filetrans_snam++;                      // 停止激活节则发送下节准备就绪
                genrtAsdu224(dp,asdu->inf,nof,asdu->snam,asdu);
                break;
            case 7:                                             // 召唤目录
                genrtAsdu222(dp,asdu->inf,IEC103_WAVE_LIST_REQ);
                break;
            default:
                break;
        }
    }
    else    // 227
    {
        switch(asdu->scq_afq&0x0f) 
        {
            case 1:                                             // 文件传输肯定认可
            case 2:                                             // 文件传输否定认可
                if( (asdu->scq_afq&0x0f)==1 )
                {
                    for(m=0;m<pIec103->sram_wave_file->header.wave_gate;m++) 
                    {
                        local_index = (pIec103->sram_wave_file->header.wave_addr-1-m)&(pIec103->sram_wave_file->header.wave_num-1);
                        if(pIec103->sram_wave_file->content[local_index].nof==nof)
                        {
                            pIec103->sram_wave_file->content[local_index].com_port_sended |= (1<<(dp->port));
                            break;
                        }
                    }
                }
                break;
            case 3:                                             // 节传输肯定认可
                if( (asdu->inf==0) && (dp->filetrans_snam<2) )
                {
                    dp->filetrans_snam++;
                    genrtAsdu224(dp,asdu->inf,nof,asdu->snam,asdu);  // 下个节传输准备就绪
                }
                else
                {
                    genrtAsdu226(dp,asdu->inf,nof,asdu->snam,1,asdu);   // 节传输结束
                }
                break;
            case 4:                                               // 节传输否定认可 (则重传本节)
                genrtAsdu224(dp,asdu->inf,nof,asdu->snam,asdu);        // 本节传输准备就绪
                break;
            default:
                break;
        }
    }
    
    return;
}

// 获取文件大小
int getOneFileSize(char* p_file_name)
{
    int fhandle,f_stat,f_size=0;
    struct stat stat_buf; 
    FILE *fp;
    
    fp = fopen(p_file_name,"r");
    if(fp==NULL)
    {
        perror("IEC103 SYS: getOneFileSize fopen");
        PRINT_ERR_IEC103("getOneFileSize open %s file failed!",p_file_name);
        return -1;
    }
    
    fhandle = fileno(fp);
    f_stat = fstat(fhandle,&stat_buf);
    if(f_stat<0)
    {
        PRINT_ERR_IEC103("getOneFileSize get %s fstat error",p_file_name);
        fclose(fp);
        return -1;
    }
    
    f_size = stat_buf.st_size;
    fclose(fp);
    
    return f_size;
}

// 生成文件目录响应
// test ok 2007-10-05
int genrtAsdu222(APP103 *dp,Uint8 inf,Uint8 cot_type)
{
    Uint8  error_flag=0,sended_flag,gdwk_valid_flag,count=0,max_num=0;
    Uint16 vsq=0,local_nof,local_ms;
    struct tm local_tm;
    time_t local_time_t;
    Uint16 start_addr,end_addr,lv_ushort_temp;
    int buf_size=0,prio;
    int f_hdr_size,f_cfg_size,f_dat_size;
    Uint32 f_size=0;
    char fname[64];
    ASDU222_A local_asdu222_a;
    ASDU222_B local_asdu222_b;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;
    unsigned long long local_long_start_us,local_long_end_us,local_long_rpt_us;
    WAVE_CONTENT *lv_p_wave_content;    
    static char temp_buf[4096];   // 此buf由于直接组成网口报文，不能以256串口方式处理
    
    if (cot_type == IEC103_WAVE_LIST_SPON)
    {
        prio = FUNSOE;
    } 
    else if (cot_type == IEC103_WAVE_LIST_GI)
    {
        prio = FUNGI;
    } 
    else
    {
        prio = FUNRCD;
    }
    
//    if(dp->sram_wave_file->header.wave_gate==0) return -1;   // 若为总查询的情况，此时也必须上送一帧i=0的数据帧
    if(dp->active==0) return -1;

    // 读列表操作全部回，其余情况只回最新的16个波形
    if ((cot_type==IEC103_WAVE_LIST_REQ)||(cot_type==IEC103_WAVE_LIST_GDWK219))
    {
        max_num = pIec103->sram_wave_file->header.wave_num;
    } 
    else
    {
        max_num = 16;
    }

    local_asdu222_a.type = 0xDE;
    local_asdu222_a.vsq = 0;
    if(dp->special_103_type & PT103_GDWK)		// 广东稳控103的COT与常规103不同
    {
        if( (cot_type==IEC103_WAVE_LIST_GDWK219) || (cot_type==IEC103_WAVE_LIST_REQ) )
        {
            local_asdu222_a.cot = 0x05;     // 后台请求
        }
        else
        {
            local_asdu222_a.cot = 0x03;     // 突发上送
        }
    }
    else
    {    
        local_asdu222_a.cot = 0x82;			// 文件传输原因
    }
    local_asdu222_a.com_addr = dp->addr;
    local_asdu222_a.fun = 0xFF;    // dp->main_function_type;
    local_asdu222_a.inf = inf;

    if(cot_type==IEC103_WAVE_LIST_GDWK219)
    {
        local_long_start_us = ((unsigned long long)dp->filetrans_time_start.tv_sec)*1000000 + dp->filetrans_time_start.tv_usec;
        local_long_end_us = ((unsigned long long)dp->filetrans_time_end.tv_sec)*1000000 + dp->filetrans_time_end.tv_usec;
    }
    else
    {
        local_long_start_us = 0;
        local_long_end_us = 0;    
    }
            
    // 加入dp->sram_wave_file->header.wave_gate判断，防止清报文由于不清内容且指针不回0，在总查询时上送无效报文内容
    if( (inf==0) && pIec103->sram_wave_file->header.wave_gate )         // 根据ASDU221规定,inf=0为波形文件
    {
        if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        {
            start_addr = (pIec103->sram_wave_file->header.wave_addr+pIec103->sram_wave_file->header.wave_num-1)
                &(pIec103->sram_wave_file->header.wave_num-1);
            end_addr = start_addr;
        }
        else
        {
            // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
            start_addr = (pIec103->sram_wave_file->header.wave_addr+pIec103->sram_wave_file->header.wave_num-1)
                &(pIec103->sram_wave_file->header.wave_num-1);
            end_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate+pIec103->sram_wave_file->header.wave_num-1)
                &(pIec103->sram_wave_file->header.wave_num-1);
        }
        
        do 
        {
            if(vsq==0)
            {
                buf_size = 0;

                memcpy(temp_buf+buf_size,&local_asdu222_a,sizeof(ASDU222_A));
                buf_size += sizeof(ASDU222_A);

                if(dp->special_103_type & PT103_GDWK)
                {
                    temp_buf[buf_size++] = 0x01;        // 广东稳控103专用，1表示后面还有文件目录，0表示文件目录传输完毕    
                }
            }
                        
            lv_p_wave_content = &pIec103->sram_wave_file->content[start_addr];
            
            if(cot_type == IEC103_WAVE_LIST_REQ)  // 主动召唤情况下,无论是否上送过都全部上送
            {
                sended_flag = 0;
            }
            else if(cot_type == IEC103_WAVE_LIST_GDWK219)
            {
                gdwk_valid_flag = 0;
                
                if(dp->filetrans_tripflag == 0x01)      // 要求仅上传动作波形（非空启动）
                {
                    // 若动作报文条目数>2，则认为不仅仅是起动
                    lv_ushort_temp = pIec103->sram_trip_file->header.rpt_num + lv_p_wave_content->trip_end - lv_p_wave_content->trip_start;
                    lv_ushort_temp &= (pIec103->sram_trip_file->header.rpt_num - 1);
                    if (lv_ushort_temp > 2)
                    {
                        gdwk_valid_flag |= 0x01;
                    }
                }
                else
                {
                    gdwk_valid_flag |= 0x01;    
                }
                
                local_long_rpt_us = 0;
                if(dp->filetrans_stageflag == 0x01)      // 要求满足搜索时间段要求
                {
                    local_comtrade_time_s = lv_p_wave_content->nof_trig_time_s;
                    local_comtrade_time_us = lv_p_wave_content->nof_trig_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况                    
                    local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;
                    
                    if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
                    {
                        gdwk_valid_flag |= 0x02;
                    }
                }
                else
                {
                    gdwk_valid_flag |= 0x02;    
                }
                
                if(gdwk_valid_flag == 0x03)     // 文件标志和时段标志均满足才上送
                {
                    sended_flag = 0;
                }
                else
                {
                    sended_flag = 1;        
                }
            }
            else
            {
                // 和祁忠协商后定为总查询及突发上送时sended_flag起作用,但221召唤目录时不起作用（全部上送）
                sended_flag = (lv_p_wave_content->com_port_sended>>(dp->port))&0x0001;                
            }

            if( sended_flag || (strlen(lv_p_wave_content->wave_file_name)==0) ) 
            {
                start_addr = (start_addr+pIec103->sram_wave_file->header.wave_num-1)&(pIec103->sram_wave_file->header.wave_num-1);
                if((start_addr!=end_addr)&&(count<max_num))
                    continue;
                else break;
            }
        
            local_nof = lv_p_wave_content->nof; // ASDU222文件名使用对应波形的NOF
            local_asdu222_b.fnam_l = LSB(local_nof);
            local_asdu222_b.fnam_h = MSB(local_nof);
            
            error_flag = 0;
            if(lv_p_wave_content->wave_file_name[0]!=0)
            {
                sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,lv_p_wave_content->wave_file_name,"HDR");
                f_hdr_size = getOneFileSize(fname);
        
                sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,lv_p_wave_content->wave_file_name,"CFG");
                f_cfg_size = getOneFileSize(fname);
        
                sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,lv_p_wave_content->wave_file_name,"DAT");
                f_dat_size = getOneFileSize(fname);
                
                if( (f_hdr_size<0) || (f_cfg_size<0) || (f_dat_size<0) ) error_flag = 1;
                else f_size = f_hdr_size+f_cfg_size+f_dat_size;
            }
            else
            {
                error_flag = 1;
            }
        
            if(error_flag==0)
            {
                local_asdu222_b.flen_ll = LLSB(f_size);
                local_asdu222_b.flen_lh = LNLSB(f_size);
                local_asdu222_b.flen_hl = LNMSB(f_size);
                local_asdu222_b.flen_hh = LMSB(f_size);
                
//              local_asdu222_b.sof = 0;                   // Bit7:FA-文件等待传输
//              local_asdu222_b.sof |= 0x20;               // Bit5: 扩展，有后续帧标志

                if( (dp->special_103_type & PT103_GDWK)
                 && (lv_p_wave_content->trip_lock==1)) // 广东稳控规约整组报告锁存则认为是故障跳闸
                {
                    local_asdu222_b.sof = 1;
                }
                else
                {
                    local_asdu222_b.sof = 0;
                }

                local_time_t = lv_p_wave_content->nof_trig_time_s;
                localtime_r(&local_time_t, &local_tm);
                local_ms = local_tm.tm_sec*1000 + lv_p_wave_content->nof_trig_time_ms;
                
                local_asdu222_b.s_time.ms_l = LSB(local_ms);
                local_asdu222_b.s_time.ms_h = MSB(local_ms);
                local_asdu222_b.s_time.minu = local_tm.tm_min;
                local_asdu222_b.s_time.hour = local_tm.tm_hour;
                local_asdu222_b.s_time.date = local_tm.tm_mday;
                local_asdu222_b.s_time.month = local_tm.tm_mon+1;
                if(local_tm.tm_year >= 100)
                {
                    local_asdu222_b.s_time.year = local_tm.tm_year-100;
                }
                else
                {
                    local_asdu222_b.s_time.year = local_tm.tm_year;
                }
                
                vsq++;

                if (count<max_num)
                {
                    count++;
                } 

                if(vsq>1)
                    temp_buf[buf_size-sizeof(SEVEN_TIME)-1] |= 0x20;               // Bit5: 扩展，有后续帧标志（置前个文件有后续帧标志）
                
                memcpy(temp_buf+buf_size,&local_asdu222_b,sizeof(ASDU222_B));
                buf_size += sizeof(ASDU222_B);

                if(vsq>=127)   // 此处则也限制了最大录波次数为127，但一般为64，应能满足要求（由于vsq限制了只有一个字节）
                {
                    temp_buf[1] = vsq;
                    if(dp->special_103_type & PT103_GDWK)
                    {
                        temp_buf[1] |= 0x80;                        // 广东稳控103ASDU222的VSQ最高位固定置1
                    }
                    addL1ListBufWithCheck(dp,temp_buf,prio,buf_size);
                    vsq = 0;
                }
            }
            start_addr = (start_addr+pIec103->sram_wave_file->header.wave_num-1)&(pIec103->sram_wave_file->header.wave_num-1);
        } while((start_addr!=end_addr)&&(count<max_num));
    }
    else      // 若读取的不是暂态波形文件（）
    {
    }
    
    if(vsq==0)
    {
        buf_size = 0;

        memcpy(temp_buf+buf_size,&local_asdu222_a,sizeof(ASDU222_A));
        buf_size += sizeof(ASDU222_A);

        if(dp->special_103_type & PT103_GDWK)
        {
            temp_buf[buf_size++] = 0x00;                // 广东稳控103专用，1表示后面还有文件目录，0表示文件目录传输完毕    
        }
    }
    else
    {
        if(dp->special_103_type & PT103_GDWK)
        {
            temp_buf[sizeof(ASDU222_A)] = 0x00;         // 广东稳控103专用，1表示后面还有文件目录，0表示文件目录传输完毕    
        }
    }
    
    // 发送vsq<255的最后一帧
    temp_buf[1] = vsq;
    if(dp->special_103_type & PT103_GDWK)
    {
        temp_buf[1] |= 0x80;                            // 广东稳控103ASDU222的VSQ最高位固定置1
    }
                        
    addL1ListBufWithCheck(dp,temp_buf,prio,buf_size);

    return 0;
}

// 文件准备就绪
void fillAsdu223FlenFrq(ASDU223 *p_asdu223,Uint32 f_size,Uint8 frq)
{
    p_asdu223->flen_ll = LLSB(f_size);
    p_asdu223->flen_lh = LNLSB(f_size);
    p_asdu223->flen_hl = LNMSB(f_size);
    p_asdu223->flen_hh = LMSB(f_size);
    p_asdu223->frq = frq;    // 文件准备就绪肯定/否定确认
    
    return;
}

// test ok 2007-10-05
int genrtAsdu223(APP103 *dp,Uint8 inf,Uint16 nof,ASDU221_227 *asdu)
{
    Uint8  error_flag=0,no_nof=0;
    Uint16 start_addr,end_addr,file_addr;
    int buf_size=0;
    int i,f_hdr_size,f_cfg_size,f_dat_size,f_dyn_size;
    Uint32 f_size=0;
    char fname[128];
    ASDU223 local_asdu223;
    char temp_buf[512];
    
    local_asdu223.type = 0xDF;
    local_asdu223.vsq = 0x81;
    local_asdu223.cot = 0x82;
    local_asdu223.com_addr = dp->addr;
    local_asdu223.fun = asdu->fun;  // 接收什么就回复什么（保证与标准后台和Pmu应用兼容）
    local_asdu223.inf = inf;
    local_asdu223.fnam_l = 0;
    local_asdu223.fnam_h = 0;
//    PRINT_TIP_IEC103("223 recv 221_fun=%d\n",asdu->fun);
            
    dp->nandflash_wave_addr = 0xFFFF;
    
    if(inf==0)       // 读暂态录波波形文件
    {
        if(pIec103->sram_wave_file->header.wave_gate)
        {
            if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
            {
                start_addr = pIec103->sram_wave_file->header.wave_addr;
                end_addr = start_addr;
            }
            else
            {
                // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
                start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                            &(pIec103->sram_wave_file->header.wave_num-1);
                end_addr = pIec103->sram_wave_file->header.wave_addr;
            }
            
            do
            {
                if( strlen(pIec103->sram_wave_file->content[start_addr].wave_file_name)==0 ) 
                {
                    start_addr = (start_addr+1)&(pIec103->sram_wave_file->header.wave_num-1);
                    continue;
                }
            
                if(pIec103->sram_wave_file->content[start_addr].nof==nof)
                {
                    if(pIec103->sram_wave_file->content[start_addr].wave_file_name[0]!=0)
                    {
                        dp->nandflash_wave_addr = start_addr;
                        
                        sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[start_addr].wave_file_name,"HDR");
                        f_hdr_size = getOneFileSize(fname);
                    
                        sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[start_addr].wave_file_name,"CFG");
                        f_cfg_size = getOneFileSize(fname);
                    
                        sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[start_addr].wave_file_name,"DAT");
                        f_dat_size = getOneFileSize(fname);
                        
                        if( (f_hdr_size<0) || (f_cfg_size<0) || (f_dat_size<0) ) error_flag = 1;
                        else f_size = f_hdr_size+f_cfg_size+f_dat_size;
                        
                        no_nof = 1;
                        break;
                    }
                }
                start_addr = (start_addr+1)&(pIec103->sram_wave_file->header.wave_num-1);
            } while( (start_addr!=end_addr));
            
            local_asdu223.fnam_l = LSB(nof);
            local_asdu223.fnam_h = MSB(nof);
            if( (error_flag==0) && (no_nof==1) )
                fillAsdu223FlenFrq(&local_asdu223,f_size,0); // 文件准备就绪肯定确认
            else
                fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
        }
        else
            fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
    }
    else if(inf==IEC103_FILE_TRANS_INF_DYNAREC)     // 自定义inf=201，动态录波文件
    {
        if(pIec103->sram_dynarec_file->header.file_gate)
        {
            for(i=0;i<pIec103->sram_dynarec_file->header.file_gate;i++)
            {
                file_addr = (pIec103->sram_dynarec_file->header.file_addr + pIec103->sram_dynarec_file->header.file_num - i - 1)   \
                             % pIec103->sram_dynarec_file->header.file_num;

                if(strcmp(pIec103->sram_dynarec_file->content[file_addr].file_name,asdu->file_name)==0)
                {
                    if(asdu->fun>=16)
                    {
                        fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
                        break;
                    }
                    dp->dynarec_waveaddr[asdu->fun] = file_addr;
                    dp->nandflash_wave_addr = 0; // 保证判断0xFFFF有效
                    
                    sprintf(fname,"%s%s.dyn",DYNAREC_DIR,asdu->file_name);                    
                    f_dyn_size = getOneFileSize(fname);
                    
                    if(f_dyn_size<0) 
                    {
                        fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
                        PRINT_ERR_IEC103("fillAsdu223FlenFrq neg f_dyn_size<0");
                    }
                    else
                    {
                        fillAsdu223FlenFrq(&local_asdu223,f_dyn_size,0); // 文件准备就绪肯定确认
                        PRINT_TIP_IEC103("fillAsdu223FlenFrq success,file=\"%s\"",fname);
                    }
                    break;
                }
            }
            if(i==pIec103->sram_dynarec_file->header.file_gate)
            {
                fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
                PRINT_ERR_IEC103("fillAsdu223FlenFrq not find valid file(%s)",asdu->file_name);
            }
            
            local_asdu223.fnam_l = 0;
            local_asdu223.fnam_h = 0;
        }
        else
        {
            fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
            PRINT_ERR_IEC103("fillAsdu223FlenFrq not exist dynarec file");
        }
    }
    else
    {
        fillAsdu223FlenFrq(&local_asdu223,0,1);      // 文件准备就绪否定确认
        PRINT_ERR_IEC103("223 inf not valid");
    }

    memcpy(temp_buf+buf_size,&local_asdu223,sizeof(ASDU223));
    buf_size += sizeof(ASDU223);
    
    if( inf==IEC103_FILE_TRANS_INF_DYNAREC)     // 自定义inf=201，动态录波文件
    {
        // 帧后扩展增加文件名
        if(local_asdu223.frq==0) // 肯定确认
        {
            strcpy(fname,asdu->file_name);
            if(strlen(asdu->file_name)<ASDU221_227_FILENAME_LENG)
                memset(fname+strlen(asdu->file_name),0,ASDU221_227_FILENAME_LENG-strlen(asdu->file_name));
            memcpy(temp_buf+buf_size,fname,ASDU221_227_FILENAME_LENG);
        }
        else
        {
            memset(temp_buf+buf_size,0,ASDU221_227_FILENAME_LENG);
        }
        buf_size += ASDU221_227_FILENAME_LENG;
    }
    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    if((inf==0) || (inf==IEC103_FILE_TRANS_INF_DYNAREC) )
        dp->filetrans_snam = 0;        // 若是波形文件(COMTRADE暂态录波、动态录波),则置节为0,为ASDU224做准备

    if(error_flag==0) return 0;
    else return -1;
}

// 节准备就绪
void fillAsdu224SlenSrq(ASDU224 *p_asdu224,Uint32 slen,Uint8 srq)
{
    p_asdu224->slen_ll = LLSB(slen);
    p_asdu224->slen_lh = LNLSB(slen);
    p_asdu224->slen_hl = LNMSB(slen);
    p_asdu224->slen_hh = LMSB(slen);
    p_asdu224->srq = srq;    // 文件准备就绪肯定/否定确认
    
    return;
}
// test ok 2007-10-05
int genrtAsdu224(APP103 *dp,Uint8 inf,Uint16 nof,Uint8 snam,ASDU221_227 *asdu)
{
    Uint8  error_flag=0;
    int buf_size=0;
    int s_size=0;
    char fname[128],dname[64];
    ASDU224 local_asdu224;
    char temp_buf[512];
    
    local_asdu224.type = 0xE0;
    local_asdu224.vsq = 0x81;
    local_asdu224.cot = 0x82;
    local_asdu224.com_addr = dp->addr;
    local_asdu224.fun = asdu->fun;  // 接收什么就回复什么（保证与标准后台和Pmu应用兼容）
    local_asdu224.inf = inf;
    local_asdu224.fnam_l = 0;
    local_asdu224.fnam_h = 0;
    local_asdu224.snam = 0;
                
    if( dp->nandflash_wave_addr!=0xFFFF )
    {
        // 读暂态录波波形文件
        if(inf==0)
        {
            if(pIec103->sram_wave_file->header.wave_gate)
            {
                sprintf(fname,"%s%s",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[dp->nandflash_wave_addr].wave_file_name);
                if(dp->filetrans_snam==0) strcat(fname,"HDR");
                else if(dp->filetrans_snam==1) strcat(fname,"CFG");
                else if(dp->filetrans_snam==2) strcat(fname,"DAT");
                else fname[0] = '\0';
            
                s_size = getOneFileSize(fname);
                if(s_size<0) error_flag = 1;
                
                local_asdu224.fnam_l = LSB(nof);
                local_asdu224.fnam_h = MSB(nof);
                local_asdu224.snam = dp->filetrans_snam;
                if(error_flag==0)
                    fillAsdu224SlenSrq(&local_asdu224,s_size,0); // 节准备好装载
                else
                    fillAsdu224SlenSrq(&local_asdu224,0,1); // 节未准备好装载
            }
            else
                fillAsdu224SlenSrq(&local_asdu224,0,1); // 节未准备好装载
        }
        else if(inf==IEC103_FILE_TRANS_INF_DYNAREC)      // 读动态录波文件
        {
            if(pIec103->sram_dynarec_file->header.file_gate)
            {
//                sprintf(fname,"%s%s",DYNAREC_DIR,pIec103->sram_dynarec_file->content[dp->dynarec_waveaddr[asdu->fun]].file_name);

                strcpy(dname,pIec103->sram_dynarec_file->content[dp->dynarec_waveaddr[asdu->fun]].file_name);
                sprintf(fname,"%s%s.dyn",DYNAREC_DIR,dname);                
                s_size = getOneFileSize(fname);
                if(s_size<0) error_flag = 1;
                
                // local_asdu224.fnam_l = 0;
                // local_asdu224.fnam_h = 0;
                // local_asdu224.snam = 0;
                if(error_flag==0)
                    fillAsdu224SlenSrq(&local_asdu224,s_size,0); // 节准备好装载
                else
                    fillAsdu224SlenSrq(&local_asdu224,0,1); // 节未准备好装载
             }
             else
                 fillAsdu224SlenSrq(&local_asdu224,0,1); // 节未准备好装载
        }
        // 系统文件
        else
            fillAsdu224SlenSrq(&local_asdu224,0,1); // 节未准备好装载
    }
    else
        fillAsdu224SlenSrq(&local_asdu224,0,1); // 节未准备好装载
    

    memcpy(temp_buf+buf_size,&local_asdu224,sizeof(ASDU224));
    buf_size += sizeof(ASDU224);
    
    if( inf==IEC103_FILE_TRANS_INF_DYNAREC)     // 自定义inf=201，动态录波文件
    {
        // 帧后扩展增加文件名
        if(local_asdu224.srq==0) // 肯定确认
        {
//            p_file_name = pIec103->sram_dynarec_file->content[dp->dynarec_waveaddr[asdu->fun]].file_name;
            strcpy(fname,dname);
            if(strlen(dname)<ASDU221_227_FILENAME_LENG)
                memset(fname+strlen(dname),0,ASDU221_227_FILENAME_LENG-strlen(dname));
            memcpy(temp_buf+buf_size,fname,ASDU221_227_FILENAME_LENG);
        }
        else
            memset(temp_buf+buf_size,0,ASDU221_227_FILENAME_LENG);
        buf_size += ASDU221_227_FILENAME_LENG;
    }
    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    dp->filetrand_snam_finsish = 0x55;
    
    if(error_flag==0) return 0;
    else return -1;
}

//--------------------------------------------------------------------------------
//   Function: asdu247For985Send
//      Input: 
//     Output: 
//     Return: 
//Description: 段的发送帧
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue    2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                     造成TCPbuffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
int genrtAsdu225(APP103 *dp,Uint8 inf,Uint16 nof,Uint8 snam,ASDU221_227 *asdu)
{
    int buf_size=0;
    ssize_t read_num;
    ASDU225 local_asdu225;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    char fname[128],dname[64];
    Uint16 local_content_len,local_frame_cps;
    int i,local_fd,local_loop_num;
    struct stat file_stat;
    struct timespec lv_elapse_time;
    Uint32 local_sleep_ns=30000000;
    
    local_asdu225.type = 0xE1;
    local_asdu225.vsq = 0x81;
    local_asdu225.cot = 0x82;
    local_asdu225.com_addr = dp->addr;
    local_asdu225.fun = asdu->fun;  // 接收什么就回复什么（保证与标准后台和Pmu应用兼容）
    local_asdu225.inf = inf;
    
    if( (dp->nandflash_wave_addr!=0xFFFF) && (snam==dp->filetrans_snam) )        
    {
        // 读暂态录波波形文件
        if(inf==0)
        {
            if(pIec103->sram_wave_file->header.wave_gate==0) return -1;

            // 读取文件
            if(dp->is_pmu_console)
            {
                local_content_len = (asdu->content_len_h<<8) | asdu->content_len_l;
                local_frame_cps = (asdu->frame_cps_h<<8) | asdu->frame_cps_l;
                PRINT_TIP_IEC103("local_frame_cps=%d,local_content_len=%d",local_frame_cps,local_content_len);
                if(local_frame_cps)
                    local_sleep_ns = 1000000000/local_frame_cps;
                else
                    local_sleep_ns = 30000000; // 默认30ms
            }
            else
                local_content_len = 900;

            sprintf(fname,"%s%s",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[dp->nandflash_wave_addr].wave_file_name);
            if(dp->filetrans_snam==0) strcat(fname,"HDR");
            else if(dp->filetrans_snam==1) strcat(fname,"CFG");
            else if(dp->filetrans_snam==2) strcat(fname,"DAT");
            else return -1;
            
            if(stat(fname,&file_stat)<0)
            {
                PRINT_ERR_IEC103("ASDU225 stat file %s failed",fname);
                return -1;
            }
            // 若是传输文件，则还需在每帧中加入文件名64字节，导致帧数变化
            if(dp->is_pmu_console)
            {
                if(local_content_len>64)
                    local_content_len -= 64;
                else
                    PRINT_ERR_IEC103("PMU trans error: offline_content_len < 64");
            }
            local_loop_num = (file_stat.st_size + local_content_len-1)/local_content_len;
            
            local_fd = open(fname,O_RDONLY|O_NONBLOCK);
            if(local_fd<0)
            {
                PRINT_ERR_IEC103("ASDU225 open file %s failed",fname);
                return -1;
            }

            pIec103->disable_timeout = 1;
            for(i=0;i<local_loop_num;i++)
            {
                buf_size = 0;
                read_num = read(local_fd,dp->filetrans_buf,local_content_len);
                if(read_num<0) 
                {
                    PRINT_ERR_IEC103("ASDU225 read file %s failed",fname);
                    close(local_fd);
                    return -1;
                }
                
                local_asdu225.fnam_l = LSB(nof);
                local_asdu225.fnam_h = MSB(nof);
                local_asdu225.snam = dp->filetrans_snam;
                local_asdu225.dlen_l = LSB(read_num);
                local_asdu225.dlen_h = MSB(read_num);
                
                memcpy(temp_buf+buf_size,&local_asdu225,sizeof(ASDU225));
                buf_size += sizeof(ASDU225);
                
                memcpy(temp_buf+buf_size,dp->filetrans_buf,read_num);
                buf_size += read_num;

                addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

                checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
                if(dp->is_pmu_console)
                {
                    lv_elapse_time.tv_sec  = 0;
                    lv_elapse_time.tv_nsec = local_sleep_ns;
                    nanosleep(&lv_elapse_time, NULL);
                }
                
//                dp->console->tcp_timeout = 0; // 防止在送波形延时很长时误断开
            }
            pIec103->disable_timeout = 0;
            close(local_fd);

            dp->filetrand_snam_finsish = 0xAA;
        }
        // 读动态录波文件
        else if(inf==IEC103_FILE_TRANS_INF_DYNAREC)
        {
            if(pIec103->sram_dynarec_file->header.file_gate==0) return -1;

            if(dp->is_pmu_console)
            {
                local_content_len = (asdu->content_len_h<<8) | asdu->content_len_l;
                local_frame_cps = (asdu->frame_cps_h<<8) | asdu->frame_cps_l;
                if(local_frame_cps)
                    local_sleep_ns = 1000000000/local_frame_cps;
                else
                    local_sleep_ns = 30000000; // 默认30ms
            }
            else
                local_content_len = 900;
            
//            sprintf(fname,"%s%s",DYNAREC_DIR,pIec103->sram_dynarec_file->content[dp->dynarec_waveaddr[asdu->fun]].file_name);
            
            strcpy(dname,pIec103->sram_dynarec_file->content[dp->dynarec_waveaddr[asdu->fun]].file_name);
            sprintf(fname,"%s%s.dyn",DYNAREC_DIR,dname);
            if(stat(fname,&file_stat)<0)
            {
                PRINT_ERR_IEC103("ASDU225 stat file %s failed",fname);
                return -1;
            }
            local_loop_num = (file_stat.st_size + local_content_len-1)/local_content_len;

            local_fd = open(fname,O_RDONLY|O_NONBLOCK);
            if(local_fd<0)
            {
                PRINT_ERR_IEC103("ASDU225 open file %s failed",fname);
                return -1;
            }

            strcpy(fname,dname);
            if(strlen(dname)<ASDU221_227_FILENAME_LENG)
                memset(fname+strlen(dname),0,ASDU221_227_FILENAME_LENG-strlen(dname));

            pIec103->disable_timeout = 1;
            for(i=0;i<local_loop_num;i++)
            {
                buf_size = 0;
                read_num = read(local_fd,dp->filetrans_buf,local_content_len);
                if(read_num<0) 
                {
                    PRINT_ERR_IEC103("ASDU225 read file %s failed",fname);
                    close(local_fd);
                    return -1;
                }
                
                local_asdu225.fnam_l = 0;
                local_asdu225.fnam_h = 0;
                local_asdu225.snam = 0;
                local_asdu225.dlen_l = LSB(read_num);
                local_asdu225.dlen_h = MSB(read_num);
                
                memcpy(temp_buf+buf_size,&local_asdu225,sizeof(ASDU225));
                buf_size += sizeof(ASDU225);
                
                // 数据内容之前扩展增加文件名
                memcpy(temp_buf+buf_size,fname,ASDU221_227_FILENAME_LENG);
                
                buf_size += ASDU221_227_FILENAME_LENG;
                
                memcpy(temp_buf+buf_size,dp->filetrans_buf,read_num);
                buf_size += read_num;

                addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

                checkMsgToSend(); // 一帧一帧发送，降低网络负载，避免发送错误
                if(dp->is_pmu_console)
                {
                   lv_elapse_time.tv_sec  = 0;
                   lv_elapse_time.tv_nsec = local_sleep_ns;
                   nanosleep(&lv_elapse_time, NULL);
//                dp->console->tcp_timeout = 0; // 防止在送波形延时很长时误断开
                }
            }
            pIec103->disable_timeout = 0;
            
            close(local_fd);
            
            dp->filetrand_snam_finsish = 0xAA;
        }
        // 读系统文件
        else
            return -1;
    }
    else 
        return -1;

    return 0;
}

// 最后的段、节的表示帧
// test ok 2007-10-05
int genrtAsdu226(APP103 *dp,Uint8 inf,Uint16 nof,Uint8 snam,Uint8 s_end,ASDU221_227 *asdu)
{
    int buf_size=0;
    ASDU226 local_asdu226;
    char temp_buf[256];
    char fname[128];
    char *p_file_name;
    
    local_asdu226.type = 0xE2;
    local_asdu226.vsq = 0x81;
    local_asdu226.cot = 0x82;
    local_asdu226.com_addr = dp->addr;
    local_asdu226.fun = asdu->fun;  // 接收什么就回复什么（保证与标准后台和Pmu应用兼容）
    local_asdu226.inf = inf;
    local_asdu226.fnam_l = 0;
    local_asdu226.fnam_h = 0;
    local_asdu226.lsq = 0;
    
    if( (dp->nandflash_wave_addr!=0xFFFF) && (snam==dp->filetrans_snam) )        
    {
        if(inf==0)       // 读暂态录波波形文件
        {
            if(pIec103->sram_wave_file->header.wave_gate)
            {
                local_asdu226.fnam_l = LSB(nof);
                local_asdu226.fnam_h = MSB(nof);
                if(dp->filetrand_snam_finsish==0xAA)
                {
                    if(s_end)
                        local_asdu226.lsq = 1;            // 不带停止激活的节传输
                    else
                        local_asdu226.lsq = 3;            // 不带停止激活的段传输
                }
                else
                {
                    if(s_end)
                        local_asdu226.lsq = 2;            // 带停止激活的节传输
                    else
                        local_asdu226.lsq = 4;            // 带停止激活的段传输
                }
            }
            else
            {
                if(s_end)
                    local_asdu226.lsq = 2;            // 带停止激活的节传输
                else
                    local_asdu226.lsq = 4;            // 带停止激活的段传输
            }
        }
        // 读动态录波文件
        else if(inf==IEC103_FILE_TRANS_INF_DYNAREC)
        {
            if(pIec103->sram_dynarec_file->header.file_gate)
            {
                local_asdu226.fnam_l = 0;
                local_asdu226.fnam_h = 0;
                if(dp->filetrand_snam_finsish==0xAA)
                {
                    if(s_end)
                        local_asdu226.lsq = 1;            // 不带停止激活的节传输
                    else
                        local_asdu226.lsq = 3;            // 不带停止激活的段传输
                }
                else
                {
                    if(s_end)
                        local_asdu226.lsq = 2;            // 带停止激活的节传输
                    else
                        local_asdu226.lsq = 4;            // 带停止激活的段传输
                }
            }
            else
            {
                if(s_end)
                    local_asdu226.lsq = 2;            // 带停止激活的节传输
                else
                    local_asdu226.lsq = 4;            // 带停止激活的段传输
            }
        }
        // 读系统文件
        else
        {
            if(s_end)
                local_asdu226.lsq = 2;            // 带停止激活的节传输
            else
                local_asdu226.lsq = 4;            // 带停止激活的段传输
        }
    }
    
    memcpy(temp_buf+buf_size,&local_asdu226,sizeof(ASDU226));
    buf_size += sizeof(ASDU226);
    
    if( inf==IEC103_FILE_TRANS_INF_DYNAREC)     // 自定义inf=201，动态录波文件
    {
        // 帧后扩展增加文件名
        p_file_name = pIec103->sram_dynarec_file->content[dp->dynarec_waveaddr[asdu->fun]].file_name;
        strcpy(fname,p_file_name);
        if(strlen(p_file_name)<ASDU221_227_FILENAME_LENG)
            memset(fname+strlen(p_file_name),0,ASDU221_227_FILENAME_LENG-strlen(p_file_name));
        memcpy(temp_buf+buf_size,fname,ASDU221_227_FILENAME_LENG);

        buf_size += ASDU221_227_FILENAME_LENG;
    }
    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: listValueToGsData
//      Input: APP103 *dp
//             Uint16 gin
//             Uint32 addr
//     Output: APP103 *dp
//     Return: int
//Description: 通用分类服务G1525,计算通用分类中列表的文本阵列和值阵列,用于定值
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   LiDewen        2011-04-19 22:15           creat
//--------------------------------------------------------------------------------
int listValueToGsData(APP103 *dp,char *list_value_buf,Uint16 gin,Uint32 addr)
{
    Uint8 gin_l,gin_h;
    Uint32 i,m,uint32_value,local_and_value;
    DESCRIPTION *p_signal_desc;
    int local_int_value=0,str8_size,min,lv_min;
    float local_float_value=0;
    LIST_ITEM *p_list_item=NULL;
    char *p_char_value;
    double *p_local_double_value;
    Uint32 const *lv_p_data;

    if(list_value_buf==NULL)
    {
        PRINT_ERR_IEC103("list_value_buf==NULL");
        return -1;
    }
    
    gin_l = LSB(gin);                       // 得到GIN组号
    gin_h = MSB(gin);                       // 得到条目号

    // 若为组标题,则直接返回
    if(gin_h==0) return -1;

    if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
     || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
     || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI) )
    {
        p_signal_desc = pIec103->setting_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;

        if(dp->edit_set_section==31)
            p_local_double_value = getSpecificSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,pIec103->multiset_group_max_value,pIec103->gs_data_attr[gin].index,pIec103->p_set_buf[pIec103->gs_data_attr[gin].index]);
        else
            p_local_double_value = getSpecificSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,dp->edit_set_section,pIec103->gs_data_attr[gin].index,pIec103->p_set_buf[pIec103->gs_data_attr[gin].index]);
        if((p_signal_desc->list_num > 0) && ((int)(*p_local_double_value) < p_signal_desc->list_num))
        {
            p_list_item = getDeviceSettingList(p_signal_desc->list_no);
            if(p_list_item!=NULL)
                p_char_value = p_list_item[(int)(*p_local_double_value)].str_list_value[pIec103->language_type];
            else
                p_char_value = (char *)p_local_double_value;
        }
        else
            p_char_value = (char *)p_local_double_value;

        min = rintf(p_signal_desc->config.d_float.min);//,max=rintf(p_signal_desc->config.d_float.max);
        if ((min > 0) && (min < p_signal_desc->list_num))
        {
            lv_min = min;
        }
        else // 认为无效
        {
            lv_min = 0;
        }
        
        switch(pIec103->gs_data_103[addr].type)
        {
            case 0x01:                                          // ASCII
                if( (pIec103->gs_data_103[addr].kod == 0x15) && (p_signal_desc->list_num > 0) && (p_list_item != NULL) )
                {
                    for(m=0;m<pIec103->gs_data_103[addr].num;m++)
                    {
                        strncpy(list_value_buf+m*pIec103->gs_data_103[addr].size,p_list_item[m+lv_min].str_list_value[pIec103->language_type],pIec103->gs_data_103[addr].size-1);
                        list_value_buf[(m+1)*pIec103->gs_data_103[addr].size-1] = '\0';
                    }
                }
                else if( (pIec103->gs_data_103[addr].kod == 0x16) && (p_signal_desc->list_num > 0) && (p_list_item != NULL) )
                {
                    for(m=0;m<pIec103->gs_data_103[addr].num;m++)
                    {
                        strncpy(list_value_buf+m*pIec103->gs_data_103[addr].size,p_list_item[m+lv_min].str_list_value[pIec103->language_type],pIec103->gs_data_103[addr].size-1);
                        list_value_buf[(m+1)*pIec103->gs_data_103[addr].size-1] = '\0';
                    }
                }
                else
                {
                    strcpy(list_value_buf,p_char_value);
                }
                break;
            case 0x02:                                          // BSI8
                uint32_value = (Uint32)rint(*p_local_double_value);
                
                // %b，则只上送部分数据值
                if( strchr((const char*)p_signal_desc->format,'b') ) 
                {
                    str8_size = getFormatbValue(p_signal_desc);

                    local_and_value = 0;
                    for(i=0;i<str8_size;i++)
                        local_and_value |= (1<<i);
                    
                    uint32_value &= local_and_value;
                }
                for(i=0;i<(pIec103->gs_data_103[addr].size+7)/8*pIec103->gs_data_103[addr].num;i++)
                    list_value_buf[i] = (uint32_value>>(i+lv_min)*8)&0xff; 
                break; 
            case 0x03:                                          // 无符号整数
            case 0x04:                                          // 有符号整数
                if( (pIec103->gs_data_103[addr].kod == 0x15) && (p_signal_desc->list_num > 0) && (p_list_item != NULL) )
                {
                    for(m=0;m<pIec103->gs_data_103[addr].num;m++)
                    {
                        strncpy(list_value_buf+m*pIec103->gs_data_103[addr].size,p_list_item[m+lv_min].str_list_value[pIec103->language_type],pIec103->gs_data_103[addr].size-1);
                        list_value_buf[(m+1)*pIec103->gs_data_103[addr].size-1] = '\0';
                    }
                }
                else if( (pIec103->gs_data_103[addr].kod == 0x16) && (p_signal_desc->list_num > 0) && (p_list_item != NULL) )
                {
                    for(m=0;m<pIec103->gs_data_103[addr].num;m++)
                    {
                        if(p_signal_desc->type == INT32_LIST_TYPE)
                        {
                            if(pIec103->gs_data_103[addr].type==0x03)  // 无符号
                            {
                                sscanf(p_list_item[m+lv_min].str_list_value[pIec103->language_type],"%u",(unsigned int*)&uint32_value);
                                for(i=0;i<pIec103->gs_data_103[addr].size;i++)
                                    list_value_buf[m*pIec103->gs_data_103[addr].size+i] = (uint32_value>>i*8)&0xff;
                            }
                            else
                            {
                                sscanf(p_list_item[m+lv_min].str_list_value[pIec103->language_type],"%d",&local_int_value);
                                for(i=0;i<pIec103->gs_data_103[addr].size;i++)
                                    list_value_buf[m*pIec103->gs_data_103[addr].size+i] = (local_int_value>>i*8)&0xff;
                            }
                        }
                        // 对于bl,sl类型只上送下标
                        else
                        {
                            for(i=0;i<pIec103->gs_data_103[addr].size;i++)
                            {
                                if(pIec103->gs_data_103[addr].type==0x03)  // 无符号
                                    list_value_buf[m*pIec103->gs_data_103[addr].size+i] = (((Uint32)(m+lv_min))>>(i*8))&0xff;
                                else
                                    list_value_buf[m*pIec103->gs_data_103[addr].size+i] = (((int)(m+lv_min))>>(i*8))&0xff;
                            }
                        }  
                    }
                }
                else
                {
                    if(p_signal_desc->type == INT32_LIST_TYPE)
                    {
                        if(pIec103->gs_data_103[addr].type==0x03)  // 无符号
                        {
                            sscanf(p_char_value,"%u",(unsigned int*)&uint32_value);
                            for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                                list_value_buf[i] = (uint32_value>>(i+lv_min)*8)&0xff;
                        }
                        else
                        {
                            sscanf(p_char_value,"%d",&local_int_value);
                            for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                                list_value_buf[i] = (local_int_value>>(i+lv_min)*8)&0xff;
                        }
                    }
                    // 对于bl,sl类型只上送下标
                    else
                    {
                        for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                        {
                            if(pIec103->gs_data_103[addr].type==0x03)  // 无符号
                                list_value_buf[i] = (((Uint32)rint(*p_local_double_value))>>((i+lv_min)*8))&0xff;
                            else
                                list_value_buf[i] = (((int)rint(*p_local_double_value))>>((i+lv_min)*8))&0xff;
                        }
                    }  
                }
                break;
            case 0x07:                                          // R32.23短实数
                if( (pIec103->gs_data_103[addr].kod == 0x15) && (p_signal_desc->list_num > 0) && (p_list_item != NULL) )
                {
                    for(m=0;m<pIec103->gs_data_103[addr].num;m++)
                    {
                        strncpy(list_value_buf+m*pIec103->gs_data_103[addr].size,p_list_item[m+lv_min].str_list_value[pIec103->language_type],pIec103->gs_data_103[addr].size-1);
                        list_value_buf[(m+1)*pIec103->gs_data_103[addr].size-1] = '\0';
                    }
                }
                else if( (pIec103->gs_data_103[addr].kod == 0x16) && (p_signal_desc->list_num > 0) && (p_list_item != NULL) )
                {
                    for(m=0;m<pIec103->gs_data_103[addr].num;m++)
                    {
                        if( (p_signal_desc->type == FLOAT_LIST_TYPE)
                         || (p_signal_desc->type == INT32_LIST_TYPE) )  // 此时为INT32_LIST_TYPE则一定额定值不为0
                            sscanf(p_list_item[m+lv_min].str_list_value[pIec103->language_type],"%f",&local_float_value);
                        
                        lv_p_data = (Uint32 const *)(&local_float_value);
                        for(i=0;i<pIec103->gs_data_103[addr].size;i++)
                            list_value_buf[m*pIec103->gs_data_103[addr].size+i] = (*lv_p_data >> (i * 8)) & 0xff;
                    }
                }
                else
                {
                    if( (p_signal_desc->type == FLOAT_LIST_TYPE)
                     || (p_signal_desc->type == INT32_LIST_TYPE) )  // 此时为INT32_LIST_TYPE则一定额定值不为0
                        sscanf(p_char_value,"%f",&local_float_value);
                    else
                    {
                        if(strcmp(p_signal_desc->unit,mS_str)==0)
                        {
                            local_float_value = *p_local_double_value;
                            local_float_value /= 1000.0;
                        }
                        else
                            local_float_value = *p_local_double_value;
                    }
                    
                    lv_p_data = (Uint32 const *)(&local_float_value);
                    for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                        list_value_buf[i] = (*lv_p_data >> ((i+lv_min) * 8)) & 0xff;    
                }
                break;
            case 0x09:                                          // 双点信息
                list_value_buf[0] = (((Uint32)rint(*p_local_double_value))&0x01) + 1;
                break;
            case 0x0a:                                          // 单点信息
                list_value_buf[0] = (((Uint32)rint(*p_local_double_value))&0x01) + 0;
                break;
            default:
                return -1;
        }
        
        return 0;
    }
    else
    {
        PRINT_ERR_IEC103("invalid setting gin no, gin_l=%d, gin_h=%d",gin_l,gin_h);
        return -1;
    }
}

//--------------------------------------------------------------------------------
//   Function: matrixValueToGsData
//      Input: APP103 *dp
//             Uint16 gin
//             Uint32 addr
//     Output: APP103 *dp
//     Return: int
//Description: 通用分类服务G1525,计算通用分类中相关联的条目,用于跳闸矩阵定值位描述
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   LiDewen        2011-09-15 15:45           creat
//--------------------------------------------------------------------------------
int matrixValueToGsData(APP103 *dp,char *list_value_buf,Uint16 gin,Uint32 addr)
{
    Uint8 gin_l,gin_h;
    int i;

    if(list_value_buf==NULL)
    {
        PRINT_ERR_IEC103("list_value_buf==NULL");
        return -1;
    }
    
    gin_l = LSB(gin);                       // 得到GIN组号
    gin_h = MSB(gin);                       // 得到条目号

    // 若为组标题,则直接返回
    if(gin_h==0) return -1;

    if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
     || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
     || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI) )
    {
        for(i=0;i<pIec103->gs_data_103[addr].num;i++)
        {
            list_value_buf[i*2] = LSB(pIec103->p_matrix_gin_value[i]);
            list_value_buf[i*2+1] = MSB(pIec103->p_matrix_gin_value[i]);
        }
        
        return 0;
    }
    else
    {
        PRINT_ERR_IEC103("invalid setting gin no, gin_l=%d, gin_h=%d",gin_l,gin_h);
        return -1;
    }
}

//--------------------------------------------------------------------------------
//   Function: valueToGsData
//      Input: APP103 *dp
//             Uint16 gin
//             Uint32 addr
//     Output: APP103 *dp
//     Return: int
//Description: 通用分类服务G1525,计算通用分类中实际值,包括定值、保护模拟、SOE事件
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-06-18 10:15     修正模拟量等的处理%f及%d数不正确的bug
//   YanDengxue     2010-08-09 21:30     将float型数据转换成Uint32指针指向的数据后处理103的最大最小值
//                                       以消除字节序对程序的影响
//   LiDewen        2011-03-16 22:15     增加遥测置数时遥测量处理
//   LiDewen        2011-07-15 11:15     如果模拟量某组全部隐含，则不再上送给后台
//--------------------------------------------------------------------------------
int valueToGsData(APP103 *dp,Uint16 gin,Uint32 addr)
{
    Uint8 gin_l,gin_h,temp_type,local_ov_bit,local_er_bit;
    Uint32 i,uint32_value,local_and_value;
    DESCRIPTION *p_signal_desc;
    int local_int_value=0,str8_size;
    float local_float_value=0;
    double local_double_value;
    IN_VALUE *p_in_value;
    SEVEN_TIME local_current_time;
    LIST_ITEM *p_list_item=NULL;
    char *p_char_value;
    double *p_local_double_value;
    Uint32 const *lv_p_data;
    Uint32 new_time_val_s;
    Uint16 new_time_val_ms;
    struct tm local_tm;
    time_t local_time_t;

    gin_l = LSB(gin);                       // 得到GIN组号
    gin_h = MSB(gin);                       // 得到条目号

    // 若为组标题,则直接返回
    if(gin_h==0) return -1;
    
    // 装置描述组无需重新赋值
    if (pIec103->gs_group_info[gin_l].type == GSDT_EQUIP_DESC) return -1;
    
    if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
     || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
     || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI) )
    {
        p_signal_desc = pIec103->setting_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;

        if(dp->edit_set_section==31)
            p_local_double_value = getSpecificSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,pIec103->multiset_group_max_value,pIec103->gs_data_attr[gin].index,pIec103->p_set_buf[pIec103->gs_data_attr[gin].index]);
        else
            p_local_double_value = getSpecificSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,dp->edit_set_section,pIec103->gs_data_attr[gin].index,pIec103->p_set_buf[pIec103->gs_data_attr[gin].index]);
        if((p_signal_desc->list_num > 0) && ((int)(*p_local_double_value) < p_signal_desc->list_num))
        {
            p_list_item = getDeviceSettingList(p_signal_desc->list_no);
            if(p_list_item!=NULL)
                p_char_value = p_list_item[(int)(*p_local_double_value)].str_list_value[pIec103->language_type];
            else
                p_char_value = (char *)p_local_double_value;
        }
        else
            p_char_value = (char *)p_local_double_value;
        switch(pIec103->gs_data_103[addr].type)
        {
            case 0x01:                                          // ASCII
                memset(dp->gs_data_value,0,sizeof(char)*64);
                if(p_signal_desc->type == NET_ADDR_TYPE)
                {
                    local_int_value = (Uint32)rint(*p_local_double_value);
                    sprintf(dp->gs_data_value,"%ld.%ld.%ld.%ld", ((Uint32)local_int_value>>24)&0xff, ((Uint32)local_int_value>>16)&0xff, ((Uint32)local_int_value>>8)&0xff, (Uint32)local_int_value&0xff);
                }
                else
                    strcpy(dp->gs_data_value,p_char_value);
                break;
            case 0x02:                                          // BSI8
                uint32_value = (Uint32)rint(*p_local_double_value);
                
                // %b，则只上送部分数据值
                if( strchr((const char*)p_signal_desc->format,'b') ) 
                {
                    str8_size = getFormatbValue(p_signal_desc);

                    local_and_value = 0;
                    for(i=0;i<str8_size;i++)
                        local_and_value |= (1<<i);
                    
                    uint32_value &= local_and_value;
                }
                for(i=0;i<(pIec103->gs_data_103[addr].size+7)/8*pIec103->gs_data_103[addr].num;i++)
                    dp->gs_data_value[i] = (uint32_value>>i*8)&0xff;
                break; 
            case 0x03:                                          // 无符号整数
            case 0x04:                                          // 有符号整数
                if(p_signal_desc->type == INT32_LIST_TYPE)
                {
                    if(pIec103->gs_data_103[addr].type==0x03)  // 无符号
                    {
                        sscanf(p_char_value,"%u",(unsigned int*)&uint32_value);
                        for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                            dp->gs_data_value[i] = (uint32_value>>i*8)&0xff;
                    }
                    else
                    {
                        sscanf(p_char_value,"%d",&local_int_value);
                        for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                            dp->gs_data_value[i] = (local_int_value>>i*8)&0xff;
                    }
                }
                // 对于bl,sl类型只上送下标
                else
                {
                    for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                    {
                        if(pIec103->gs_data_103[addr].type==0x03)  // 无符号
                            dp->gs_data_value[i] = (((Uint32)rint(*p_local_double_value))>>(i*8))&0xff;
                        else
                            dp->gs_data_value[i] = (((int)rint(*p_local_double_value))>>(i*8))&0xff;
                    }
                }
                break;
            case 0x07:                                          // R32.23短实数
                if( (p_signal_desc->type == FLOAT_LIST_TYPE)
                 || (p_signal_desc->type == INT32_LIST_TYPE) )  // 此时为INT32_LIST_TYPE则一定额定值不为0
                    sscanf(p_char_value,"%f",&local_float_value);
                else
                {
                    if(strcmp(p_signal_desc->unit,mS_str)==0)
                    {
                        local_float_value = *p_local_double_value;
                        local_float_value /= 1000.0;
                    }
                    else
                        local_float_value = *p_local_double_value;
                }

                lv_p_data = (Uint32 const *)(&local_float_value);
                for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                    dp->gs_data_value[i] = (*lv_p_data >> (i * 8)) & 0xff;
                break;
            case 0x09:                                          // 双点信息
                dp->gs_data_value[0] = (((Uint32)rint(*p_local_double_value))&0x01) + 1;
                break;
            case 0x0a:                                          // 单点信息
                dp->gs_data_value[0] = (((Uint32)rint(*p_local_double_value))&0x01) + 0;
                break;
            default:
                return -1;
        }
        
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP)
    {
        if(gin_h==(RUN_SETTING_GROUP_IDX+1))
            local_int_value = pIec103->sys_to_app.p_settinggrps->current_section;
        else if(gin_h==(EDIT_SETTING_GROUP_IDX+1))
            local_int_value = dp->edit_set_section;
        else
            local_int_value = 254;  // 非有效值
        for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
            dp->gs_data_value[i] = (local_int_value>>i*8)&0xff;

        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_MEASURE)
    {
        p_signal_desc = pIec103->analog_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;
        
        p_in_value = getInVarVal(pIec103->p_analog_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_analog_value getInVarVal NULL");
            return -1;
        }
        
        switch(pIec103->gs_data_103[addr].type)
        {
            case 0x02:                                          // 成组8位串
            case 0x03:                                          // 无符号整数
            case 0x04:                                          // 有符号整数
            case 0x07:                                          // R32.23短实数
                if(p_signal_desc->type == FLOAT_TYPE)
                {
                    local_float_value = p_in_value->f_value;
                    if(p_signal_desc->config.d_float.prm>1e-3)
                        local_float_value = local_float_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                    if( strcmp(p_signal_desc->unit,mS_str)==0 )
                        local_float_value /= 1000.0;
                        
                    lv_p_data = (Uint32 const *)(&local_float_value);
                    for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                        dp->gs_data_value[i] = (*lv_p_data >> (i * 8)) & 0xff;
                }
                else
                {
                    if(p_signal_desc->type == BITS_TYPE)
                        local_int_value = ((Uint8)p_in_value->c_value) & 0x01;
                    else if(p_signal_desc->type == INT8_TYPE)
                    {
                        if( p_signal_desc->is_unsigned
                         || strchr(p_signal_desc->format,'u')
                         || strchr(p_signal_desc->format,'x')
                         || strchr(p_signal_desc->format,'X')
                         || strchr(p_signal_desc->format,'o') )
                            local_int_value = (Uint8)p_in_value->c_value;
                        else
                            local_int_value = (char)p_in_value->c_value;
                    }
                    else if(p_signal_desc->type == INT16_TYPE)
                    {
                        if( p_signal_desc->is_unsigned
                         || strchr(p_signal_desc->format,'u')
                         || strchr(p_signal_desc->format,'x')
                         || strchr(p_signal_desc->format,'X')
                         || strchr(p_signal_desc->format,'o') )
                            local_int_value = (Uint16)p_in_value->i_value;
                        else
                            local_int_value = (int16)p_in_value->i_value;
                    }
                    else if(p_signal_desc->type == INT32_TYPE)
                    {
                        if( p_signal_desc->is_unsigned
                         || strchr(p_signal_desc->format,'u')
                         || strchr(p_signal_desc->format,'x')
                         || strchr(p_signal_desc->format,'X')
                         || strchr(p_signal_desc->format,'o') )
                            local_int_value = (Uint32)p_in_value->l_value;
                        else
                            local_int_value = (int32)p_in_value->l_value;
                    }
                    else 
                        local_int_value = 0;

                    local_float_value = local_int_value;
                    if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                    {
                        local_double_value = local_int_value;
                        local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                        if( strcmp(p_signal_desc->unit,mS_str)==0 )
                            local_float_value /= 1000.0;
                        local_int_value = local_float_value;
                    }

                    // 短实数类型使用float上送,其他使用int上送
                    if (0x07 == pIec103->gs_data_103[addr].type)
                    {
                        lv_p_data = (Uint32 const *)(&local_float_value);
                        for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
                        {
                            dp->gs_data_value[i] = (*lv_p_data >> (i * 8)) & 0xff;
                        }
                    }
                    else
                    {
                        for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
                        {
                            dp->gs_data_value[i] = (((int)local_int_value) >> (i * 8)) & 0xff;
                        }
                    }
                }
                break;
            default:
                return -1;
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_TELEMETER)
    {
        p_signal_desc = pIec103->telemeter_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;
        
        p_in_value = getInVarVal(pIec103->p_telemeter_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telemeter_value getInVarVal NULL");
            return -1;
        }
        
        //调试工具召唤遥测量时，固定按照短实数上送
        temp_type = pIec103->gs_data_103[addr].type;
        if(dp->is_uapc_debug)
            temp_type = 0x07;
        
        switch(temp_type)
        {
            case 0x03:                                          // 无符号整数
            case 0x04:                                          // 有符号整数
                if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value) & 0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                     || strchr(p_signal_desc->format,'u')
                     || strchr(p_signal_desc->format,'x')
                     || strchr(p_signal_desc->format,'X')
                     || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                     || strchr(p_signal_desc->format,'u')
                     || strchr(p_signal_desc->format,'x')
                     || strchr(p_signal_desc->format,'X')
                     || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                     || strchr(p_signal_desc->format,'u')
                     || strchr(p_signal_desc->format,'x')
                     || strchr(p_signal_desc->format,'X')
                     || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else if(p_signal_desc->type == FLOAT_TYPE)
                {
                    local_float_value = p_in_value->f_value;
                }
                else 
                    local_int_value = 0;
                
                if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                {
                    if(p_signal_desc->type == FLOAT_TYPE) local_double_value = local_float_value;
                    else local_double_value = local_int_value;
                    local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                    local_int_value = local_float_value;
                }
                else
                {
                    if(p_signal_desc->type == FLOAT_TYPE) local_int_value = local_float_value;
                }
                
                // 遥测置数,得到的是有名值
                if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[pIec103->gs_data_attr[gin].index] )
                    local_int_value = (int)pIec103->p_test_telemeter_value[pIec103->gs_data_attr[gin].index];
                
                // 使用int上送
                for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
                {
                    dp->gs_data_value[i] = (((int)local_int_value) >> (i * 8)) & 0xff;
                }
                break;
            case 0x07:                                          // R32.23短实数
                if(p_signal_desc->type == FLOAT_TYPE)
                    local_float_value = p_in_value->f_value;
                else if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value)&0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;

                if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                {
                    if(p_signal_desc->type == FLOAT_TYPE) local_double_value = local_float_value;
                    else local_double_value = local_int_value;
                    local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                }
                else
                {
                   if(p_signal_desc->type != FLOAT_TYPE)  local_float_value = local_int_value;
                }
                
                // 遥测置数,得到的是有名值
                if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[pIec103->gs_data_attr[gin].index] )
                    local_float_value = pIec103->p_test_telemeter_value[pIec103->gs_data_attr[gin].index];

                lv_p_data = (Uint32 const *)(&local_float_value);
                for(i=0;i<4;i++)
                    dp->gs_data_value[i] = ((*lv_p_data) >> (i * 8)) & 0xff;//*((char*)(&local_float_value)+4-1-i);
                break;
            case 12:
                if(p_signal_desc->type == FLOAT_TYPE)
                    local_float_value = p_in_value->f_value;
                else if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value)&0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;
                
                if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                {
                    if(p_signal_desc->type == FLOAT_TYPE) local_double_value = local_float_value;
                    else local_double_value = local_int_value;
                    local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                }
                else
                {
                   if(p_signal_desc->type != FLOAT_TYPE)  local_float_value = local_int_value;
                }
                
                // 遥测置数
                if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[pIec103->gs_data_attr[gin].index] )
                    local_float_value = pIec103->p_test_telemeter_value[pIec103->gs_data_attr[gin].index];

                local_ov_bit = 0;
                local_er_bit = 0;

                // 有名值，转化为AD值
                if (((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)>=(-0.001))
                    && ((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)<=0.001))
                {
                    local_int_value = 0;
                    local_er_bit = 1;
                }
                else
                {
                    // 注：经过《南瑞继保遥测通信规范》评审，规定应用人员在配置max和min时，按照规范中内容配置：
                    // max对应码值为4095，min对应码值为0,2*min-max对应-4095，ov位按照x<2*min-max 和 x>max 判定
                    if((local_float_value > p_signal_desc->config.d_float.max))
                    {
                        local_float_value = p_signal_desc->config.d_float.max;
                        local_ov_bit = 1;
                    }

                    if(local_float_value < (2 * p_signal_desc->config.d_float.min - p_signal_desc->config.d_float.max))
                    {
                        local_float_value = p_signal_desc->config.d_float.min;
                        local_ov_bit = 1;
                    }

                    local_float_value = (local_float_value-p_signal_desc->config.d_float.min)
                                       *4095/(p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min);
                    local_int_value = local_float_value;
                }
                dp->gs_data_value[0] = (local_int_value<<3)&0xF8;
                dp->gs_data_value[1] = (local_int_value>>5)&0xFF;
                
                if(local_ov_bit==1)
                {
                    dp->gs_data_value[0] |= 0x01;
                }
                if(local_er_bit==1)
                {
                    dp->gs_data_value[0] |= 0x02;
                }

                break;
            default:
                return -1;
        }
        return 0;
    }
    if (pIec103->gs_group_info[gin_l].type == GSDT_TRIP)
    {
        p_in_value = getInVarVal(pIec103->p_trip_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_trip_value getInVarVal NULL");
            return -1;
        }
        dp->gs_data_value[0] = (p_in_value->c_value&0x01) + 1; // 双点信息

        getCurrentSevenTime(&local_current_time);
        if(dp->time_103==1)
        {
            dp->gs_data_value[1] = 0;
            dp->gs_data_value[2] = 0;
            dp->gs_data_value[3] = 0;
            dp->gs_data_value[4] = 0;
            dp->gs_data_value[5] = local_current_time.ms_l;
            dp->gs_data_value[6] = local_current_time.ms_h;
            dp->gs_data_value[7] = local_current_time.minu;
            dp->gs_data_value[8] = local_current_time.hour;
            dp->gs_data_value[9] = local_current_time.date;
            dp->gs_data_value[10] = local_current_time.month;
            dp->gs_data_value[11] = local_current_time.year;
            dp->gs_data_value[12] = 0;
        }
        else
        {
            dp->gs_data_value[1] = 0;
            dp->gs_data_value[2] = 0;
            dp->gs_data_value[3] = 0;
            dp->gs_data_value[4] = 0;
            dp->gs_data_value[5] = local_current_time.ms_l;
            dp->gs_data_value[6] = local_current_time.ms_h;
            dp->gs_data_value[7] = local_current_time.minu;
            dp->gs_data_value[8] = local_current_time.hour;
            dp->gs_data_value[9] = 0;
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_SELFSUPERV)
    {
        p_in_value = getInVarVal(pIec103->p_selfsuperv_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_selfsuperv_value getInVarVal NULL");
            return -1;
        }
        dp->gs_data_value[0] = (p_in_value->c_value&0x01) + 1; // 双点信息

        getCurrentSevenTime(&local_current_time);
        if(dp->time_103==1)
        {
            dp->gs_data_value[1] = local_current_time.ms_l;
            dp->gs_data_value[2] = local_current_time.ms_h;
            dp->gs_data_value[3] = local_current_time.minu;
            dp->gs_data_value[4] = local_current_time.hour;
            dp->gs_data_value[5] = local_current_time.date;
            dp->gs_data_value[6] = local_current_time.month;
            dp->gs_data_value[7] = local_current_time.year;
            dp->gs_data_value[8] = 0;
        }
        else
        {
            dp->gs_data_value[1] = local_current_time.ms_l;
            dp->gs_data_value[2] = local_current_time.ms_h;
            dp->gs_data_value[3] = local_current_time.minu;
            dp->gs_data_value[4] = local_current_time.hour;
            dp->gs_data_value[5] = 0;
        }
        return 0;
    }
    else if ( (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_BI)
           || (pIec103->gs_group_info[gin_l].type == GSDT_BINARY))
    {
        p_in_value = getInVarVal(pIec103->p_binchg_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_binchg_value getInVarVal NULL");
            return -1;
        }
        
        if((pIec103->binchg_description[pIec103->gs_data_attr[gin].index])&&(pIec103->binchg_description[pIec103->gs_data_attr[gin].index]->is_dps))
        {
            dp->gs_data_value[0] = (p_in_value->c_value>>6)&0x03; // 双点信息
        }
        else
        {
            dp->gs_data_value[0] = (p_in_value->c_value&0x01) + 1; // 双点信息
        }
        
        getCurrentSevenTime(&local_current_time);
        if(dp->time_103==1)
        {
            dp->gs_data_value[1] = local_current_time.ms_l;
            dp->gs_data_value[2] = local_current_time.ms_h;
            dp->gs_data_value[3] = local_current_time.minu;
            dp->gs_data_value[4] = local_current_time.hour;
            dp->gs_data_value[5] = local_current_time.date;
            dp->gs_data_value[6] = local_current_time.month;
            dp->gs_data_value[7] = local_current_time.year;
            dp->gs_data_value[8] = 0;
        }
        else
        {
            dp->gs_data_value[1] = local_current_time.ms_l;
            dp->gs_data_value[2] = local_current_time.ms_h;
            dp->gs_data_value[3] = local_current_time.minu;
            dp->gs_data_value[4] = local_current_time.hour;
            dp->gs_data_value[5] = 0;
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_DISTURB_ANA)
    {
        dp->gs_data_value[0] = pIec103->acc_number[gin_h-1];
        return 0;
    }
    else if ( (pIec103->gs_group_info[gin_l].type == GSDT_DISTURB_BIN)
           || (pIec103->gs_group_info[gin_l].type == GSDT_DISTURB_BIN_DBG))
    {
        for(i=0;i<10;i++)
        {
            if(pIec103->gs_data_103[addr+i].kod == 0x13)
            {
                dp->gs_data_value[0] = pIec103->gs_data_103[addr+i].value[0];
                dp->gs_data_value[1] = pIec103->gs_data_103[addr+i].value[1];
                break;
            }
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_TELEPLUSE)
    {
        p_signal_desc = pIec103->telepulse_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;
        
        p_in_value = getInVarVal(pIec103->p_telepulse_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telepulse_value getInVarVal NULL");
            return -1;
        }
        
        temp_type = pIec103->gs_data_103[addr].type;
        switch(temp_type)
        {
            case 0xC9:
                if(p_signal_desc->type == FLOAT_TYPE)
                    local_float_value = p_in_value->f_value;
                else if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value)&0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;

                if (p_signal_desc->type == FLOAT_TYPE)
                {
                    local_double_value = local_float_value;
                } 
                else
                {
                    local_double_value = local_int_value;
                }

                if (p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                {
                    local_double_value = local_double_value * p_signal_desc->config.d_float.norm / p_signal_desc->config.d_float.prm;
                }

                local_int_value = local_double_value;

                lv_p_data = (Uint32 const *)(&local_int_value);
                for(i=0;i<4;i++)
                    dp->gs_data_value[i] = ((*lv_p_data) >> (i * 8)) & 0xff;
                dp->gs_data_value[4] = 0;
                break;
            default:
                return -1;
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_TEST_OP)
    {
        return -1;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_TEST_ZPG)
    {
        p_signal_desc = pIec103->test_zpg_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;
        
        p_in_value = getInVarVal(pIec103->p_test_zpg_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_test_zpg_value getInVarVal NULL");
            return -1;
        }
        
        temp_type = pIec103->gs_data_103[addr].type;
        switch(temp_type)
        {
        case 0x03:                                          // 无符号整数
        case 0x04:                                          // 有符号整数
            if(p_signal_desc->type == BITS_TYPE)
                local_int_value = ((Uint8)p_in_value->c_value) & 0x01;
            else if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }
            else if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            else if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            else if(p_signal_desc->type == FLOAT_TYPE)
            {
                local_float_value = p_in_value->f_value;
            }
            else 
                local_int_value = 0;
            
            if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                if(p_signal_desc->type == FLOAT_TYPE) local_double_value = local_float_value;
                else local_double_value = local_int_value;
                local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                if( strcmp(p_signal_desc->unit,mS_str)==0 )
                    local_float_value /= 1000.0;
                local_int_value = local_float_value;
            }
            else
            {
                if(p_signal_desc->type == FLOAT_TYPE)
                {
                    if( strcmp(p_signal_desc->unit,mS_str)==0 )
                        local_float_value /= 1000.0;
                    local_int_value = local_float_value;
                }
            }
            
            // 使用int上送
            for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
            {
                dp->gs_data_value[i] = (((int)local_int_value) >> (i * 8)) & 0xff;
            }
            break;
        case 0x07:                                          // R32.23短实数
            if(p_signal_desc->type == FLOAT_TYPE)
                local_float_value = p_in_value->f_value;
            else
            {
                if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value) & 0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;
            }
            
            if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                if(p_signal_desc->type == FLOAT_TYPE) local_double_value = local_float_value;
                else local_double_value = local_int_value;
                local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
            else
            {
                if(p_signal_desc->type != FLOAT_TYPE)  local_float_value = local_int_value;
            }

            if( strcmp(p_signal_desc->unit,mS_str)==0 )
                local_float_value /= 1000.0;
            
            
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(i=0;i<4;i++)
                dp->gs_data_value[i] = ((*lv_p_data) >> (i * 8)) & 0xff;//*((char*)(&local_float_value)+4-1-i);
            break;
        case 0x09:
            if(p_signal_desc->type == FLOAT_TYPE)
                local_int_value = p_in_value->f_value;
            else if(p_signal_desc->type == BITS_TYPE)
                local_int_value = ((Uint8)p_in_value->c_value)&0x01;
            else if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }
            else if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            else if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            else 
                local_int_value = 0;

            dp->gs_data_value[0] = (local_int_value&0x01) + 1;
            break;
        default:
            return -1;
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_EXPORT)
    {
        return -1;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_SECTION_MODE_GDWK)
    {
        p_signal_desc = pIec103->section_mode_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;
            
        p_in_value = getInVarVal(pIec103->p_section_mode_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_section_mode_value getInVarVal NULL");
            return -1;
        }                                                   
        
        if(p_signal_desc->type == BITS_TYPE)
            local_int_value = ((Uint8)p_in_value->c_value) & 0x01;
        else if(p_signal_desc->type == INT8_TYPE)
        {
            if( p_signal_desc->is_unsigned
             || strchr(p_signal_desc->format,'u')
             || strchr(p_signal_desc->format,'x')
             || strchr(p_signal_desc->format,'X')
             || strchr(p_signal_desc->format,'o') )
                local_int_value = (Uint8)p_in_value->c_value;
            else
                local_int_value = (char)p_in_value->c_value;
        }
        else if(p_signal_desc->type == INT16_TYPE)
        {
            if( p_signal_desc->is_unsigned
             || strchr(p_signal_desc->format,'u')
             || strchr(p_signal_desc->format,'x')
             || strchr(p_signal_desc->format,'X')
             || strchr(p_signal_desc->format,'o') )
                local_int_value = (Uint16)p_in_value->i_value;
            else
                local_int_value = (int16)p_in_value->i_value;
        }
        else if(p_signal_desc->type == INT32_TYPE)
        {
            if( p_signal_desc->is_unsigned
             || strchr(p_signal_desc->format,'u')
             || strchr(p_signal_desc->format,'x')
             || strchr(p_signal_desc->format,'X')
             || strchr(p_signal_desc->format,'o') )
                local_int_value = (Uint32)p_in_value->l_value;
            else
                local_int_value = (int32)p_in_value->l_value;
        }
        else 
            local_int_value = 0;
            
        for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
        {
            dp->gs_data_value[i] = (((int)local_int_value) >> (i * 8)) & 0xff;
        }
        
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_COMMON_APP)
    {
        p_signal_desc = pIec103->common_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;

        p_in_value = getInVarVal(pIec103->p_common_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_common_value getInVarVal NULL");
            return -1;
        }

        switch(pIec103->gs_data_103[addr].type)
        {
        case 0x02:                                          // 成组8位串
        case 0x03:                                          // 无符号整数
        case 0x04:                                          // 有符号整数
        case 0x07:                                          // R32.23短实数
            if(p_signal_desc->type == FLOAT_TYPE)
            {
                local_float_value = p_in_value->f_value;
                if(p_signal_desc->config.d_float.prm>1e-3)
                    local_float_value = local_float_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                if( strcmp(p_signal_desc->unit,mS_str)==0 )
                    local_float_value /= 1000.0;

                lv_p_data = (Uint32 const *)(&local_float_value);
                for(i=0;i<pIec103->gs_data_103[addr].size*pIec103->gs_data_103[addr].num;i++)
                    dp->gs_data_value[i] = (*lv_p_data >> (i * 8)) & 0xff;
            }
            else
            {
                if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value) & 0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;

                local_float_value = local_int_value;
                if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
                {
                    local_double_value = local_int_value;
                    local_float_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
                    if( strcmp(p_signal_desc->unit,mS_str)==0 )
                        local_float_value /= 1000.0;
                    local_int_value = local_float_value;
                }

                // 短实数类型使用float上送,其他使用int上送
                if (0x07 == pIec103->gs_data_103[addr].type)
                {
                    lv_p_data = (Uint32 const *)(&local_float_value);
                    for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
                    {
                        dp->gs_data_value[i] = (*lv_p_data >> (i * 8)) & 0xff;
                    }
                }
                else
                {
                    for (i = 0; i < pIec103->gs_data_103[addr].size * pIec103->gs_data_103[addr].num; i++)
                    {
                        dp->gs_data_value[i] = (((int)local_int_value) >> (i * 8)) & 0xff;
                    }
                }
            }
            break;
        case 0x01:  //字符串
            if(strchr(p_signal_desc->format,'c'))    //通道号类型
            {
                local_int_value = (Uint8)p_in_value->c_value;
                dp->gs_data_value[0] = local_int_value;
                dp->gs_data_value[1] = '\0';
                pIec103->gs_data_103[addr].size = strlen(dp->gs_data_value)+1;
            }
            else if(strchr(p_signal_desc->format,'t')) //时间类型
            {
                struct tm local_tm;
                localtime_r((time_t *)p_in_value,&local_tm);
                sprintf(dp->gs_data_value,"%02d-%02d-%02d %02d:%02d:%02d",(local_tm.tm_year+1900)%100,local_tm.tm_mon+1,
                    local_tm.tm_mday,local_tm.tm_hour,local_tm.tm_min,local_tm.tm_sec);
                pIec103->gs_data_103[addr].size = strlen(dp->gs_data_value)+1;
            }
            else if(strchr(p_signal_desc->format,'b'))   //纵联码类型
            {
                int len;
                
                if(p_signal_desc->type == FLOAT_TYPE)
                    local_int_value = p_in_value->f_value;
                else if(p_signal_desc->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value)&0x01;
                else if(p_signal_desc->type == INT8_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(p_signal_desc->type == INT16_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(p_signal_desc->type == INT32_TYPE)
                {
                    if( p_signal_desc->is_unsigned
                        || strchr(p_signal_desc->format,'u')
                        || strchr(p_signal_desc->format,'x')
                        || strchr(p_signal_desc->format,'X')
                        || strchr(p_signal_desc->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;

                if(p_signal_desc->format[1] == '-') sscanf(p_signal_desc->format+2,"%db",&len);
                else sscanf(p_signal_desc->format+1,"%db",&len);
                if(local_int_value > powf(2,len)-1) strcpy(dp->gs_data_value,"-----");
                else sprintf(dp->gs_data_value,"%d",local_int_value);
                pIec103->gs_data_103[addr].size = strlen(dp->gs_data_value)+1;
            }
            else   //其它的配法目前不支持
            {
                dp->gs_data_value[0] = '\0';
                pIec103->gs_data_103[addr].size = 1;
            }
            break;
        default:
            return -1;
        }
        return 0;
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_EVENT_WITH_DATA)
    {
       if ((pIec103->ewd_refer_table!=NULL) && (pIec103->ewd_refer_table->num))
       {
           p_in_value = getInVarVal(pIec103->p_ewd_value[pIec103->gs_data_attr[gin].index]);
           if(p_in_value==NULL)
           {
               PRINT_ERR_IEC103("p_ewd_value getInVarVal NULL");
               return -1;
           }
           dp->gs_data_value[0] = (p_in_value->c_value&0x01) + 1; // 双点信息

           getCurrentSevenTime(&local_current_time);
           //if (pIec103->p_ewd_type_value[pIec103->gs_data_attr[gin].index] == EWD_TYPE_TRP)
           //{
           //    if(dp->time_103==1)
           //    {
           //        dp->gs_data_value[1] = 0;
           //        dp->gs_data_value[2] = 0;
           //        dp->gs_data_value[3] = 0;
           //        dp->gs_data_value[4] = 0;
           //        dp->gs_data_value[5] = local_current_time.ms_l;
           //        dp->gs_data_value[6] = local_current_time.ms_h;
           //        dp->gs_data_value[7] = local_current_time.minu;
           //        dp->gs_data_value[8] = local_current_time.hour;
           //        dp->gs_data_value[9] = local_current_time.date;
           //        dp->gs_data_value[10] = local_current_time.month;
           //        dp->gs_data_value[11] = local_current_time.year;
           //        dp->gs_data_value[12] = 0;
           //    }
           //    else
           //    {
           //        dp->gs_data_value[1] = 0;
           //        dp->gs_data_value[2] = 0;
           //        dp->gs_data_value[3] = 0;
           //        dp->gs_data_value[4] = 0;
           //        dp->gs_data_value[5] = local_current_time.ms_l;
           //        dp->gs_data_value[6] = local_current_time.ms_h;
           //        dp->gs_data_value[7] = local_current_time.minu;
           //        dp->gs_data_value[8] = local_current_time.hour;
           //        dp->gs_data_value[9] = 0;
           //    }
           //} 
           //else
           //{
           if(dp->time_103==1)
           {
               dp->gs_data_value[1] = local_current_time.ms_l;
               dp->gs_data_value[2] = local_current_time.ms_h;
               dp->gs_data_value[3] = local_current_time.minu;
               dp->gs_data_value[4] = local_current_time.hour;
               dp->gs_data_value[5] = local_current_time.date;
               dp->gs_data_value[6] = local_current_time.month;
               dp->gs_data_value[7] = local_current_time.year;
               dp->gs_data_value[8] = 0;
           }
           else
           {
               dp->gs_data_value[1] = local_current_time.ms_l;
               dp->gs_data_value[2] = local_current_time.ms_h;
               dp->gs_data_value[3] = local_current_time.minu;
               dp->gs_data_value[4] = local_current_time.hour;
               dp->gs_data_value[5] = 0;
           }
           //}
           return 0;
       } 
       else
       {
           return -1;
       }
    }
    else if (pIec103->gs_group_info[gin_l].type == GSDT_TELESTEP)
    {
        p_signal_desc = pIec103->telestep_description[pIec103->gs_data_attr[gin].index];
        if(p_signal_desc==NULL) return -1;

        p_in_value = getInVarVal(pIec103->p_telestep_value[pIec103->gs_data_attr[gin].index]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telestep_value getInVarVal NULL");
            return -1;
        }

        temp_type = pIec103->gs_data_103[addr].type;
        switch(temp_type)
        {
        case 0xCA:
            if(p_signal_desc->type == FLOAT_TYPE)
                local_float_value = p_in_value->f_value;
            else if(p_signal_desc->type == BITS_TYPE)
                local_int_value = ((Uint8)p_in_value->c_value)&0x01;
            else if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }
            else if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            else if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            else 
                local_int_value = 0;

            if (p_signal_desc->type == FLOAT_TYPE)
            {
                local_double_value = local_float_value;
            } 
            else
            {
                local_double_value = local_int_value;
            }

            if (p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                local_double_value = local_double_value * p_signal_desc->config.d_float.norm / p_signal_desc->config.d_float.prm;
            }

            // 目前仅考虑档位，此数应该为整数，特殊处理
            local_int_value = rint(local_double_value);
            local_float_value = local_int_value;
            HEX_TO_BCD_FLOAT(local_float_value,(Uint8 *)dp->gs_data_value,4,2);
            dp->gs_data_value[3] = 0;

            new_time_val_s  = local_s;
            new_time_val_ms = local_ms;
            local_time_t = new_time_val_s;
            localtime_r(&local_time_t, &local_tm);
            dp->gs_data_value[4] = LSB(local_tm.tm_sec*1000+new_time_val_ms);
            dp->gs_data_value[5] = MSB(local_tm.tm_sec*1000+new_time_val_ms);
            dp->gs_data_value[6] = local_tm.tm_min;
            dp->gs_data_value[7] = local_tm.tm_hour;
            break;
        default:
            return -1;
        }
        return 0;
    }
    else
    {
//        PRINT_ERR_IEC103("invalid gin no, gin_l=%d, gin_h=%d",gin_l,gin_h);
        return -1;
    }
}

// ----------------------------------------------------------------------------
//      通用分类命令 —— 读条目或通用分类总查询
// ----------------------------------------------------------------------------
// test ok 2007-10-02
void genericReadOrGenI(APP103 *dp,ASDU21 *asdu)
{
    Uint16 gin;
    if( asdu->vsq!=0x81 ) return;
    if( asdu->fun!=0xfe ) return;
    
    dp->ngd_count = 0;
    gin = (asdu->data->gin_h << 8) | asdu->data->gin_l;

    if( pIec103->mon_block_state
    && (dp->is_uapc_debug==0) ) 
    {
        if(asdu->inf==245)
        {
            gsGiEnd(dp,asdu->rii);
        }
        else if (asdu->inf==240)
        {
            asdu10Cot4x(dp,0,asdu->rii,240,0x15,0x01,0x03);
        } 
        else if (asdu->inf==241)
        {
            asdu10Cot4x(dp,gin,asdu->rii,241,0x15,0x01,0x03);
        } 
        else if (asdu->inf==243)
        {
            asdu10Cot4x(dp,gin,asdu->rii,243,0x15,0x01,0x03);
        } 
        else if (asdu->inf==244)
        {
            asdu10Cot4x(dp,gin,asdu->rii,244,0x15,0x01,0x03);
        } 
        else
        {
            ;
        }
        return;
    }
    
    switch(asdu->inf) 
    {
        case 240:                                           // 读所有被定义组的标题
            if(asdu->cot != 42) return;
            headToGsBuf(dp,asdu);
            break;
        case 241:                                           // 读一个组内的所有条目的值或属性
            if(asdu->cot != 42) return;
            vlAttrToGsBuf(dp,asdu);
            break;
        case 243:                                           // 读单个条目的目录
            if((asdu->cot!=42) || (asdu->data[0].kod!=0x00)) return;
            rdDirSnglToGsBuf(dp,asdu);
            break;
        case 244:                                           // 读单个条目的值或属性
            if(asdu->cot != 42) return;
            rdSnglToGsBuf(dp,asdu);
            break;
        case 245:                                           // 通用分类数据的总查询
            if(asdu->cot != 9) return;
            if(dp->is_serial_port==1)
            {
                if(dp->mode_103 == 0)
                {
                    // 删除上次的总召报文
                    delL1ListBufbykey(dp,FUNGI);
                    dp->gi_index = 0;//总召索引从0开始
                    dp->gi_step_index = 0;//总召索引从0开始
                    dp->gi_flag = GI_ASDU10;//asdu10总召
                    dp->scn = asdu->rii;//记录rii
                }
            }
            else
            {    
                if(dp->special_103_type & PT103_GDWK)       // 广东稳控103使用ASDU42响应总查询
                {
                    gdwkGenrtAsdu42Gs(dp,asdu->rii);
                    gdwkGenrtAsdu70(dp, MSW(sram_ctrl->sram_file_time_sum) + LSW(sram_ctrl->sram_file_time_sum), 0x09);   // 总查询结束时上送配置版本信息
                }
                else
                {
                    asdu10Gs(dp,asdu->rii);
                }
                
                // 给录波器后台（祁忠）上送暂态录波文件信息
                if(dp->is_recorder_console)
                {
                   if(pIec103->is_hongkong_recorder)
                       readCurrentRptNo(dp, 1);         // 突发上送最新报文编号
//                       genrtFaultyAnalysisRpt(dp);  // 根据施志良要求，总查询不上送故障简报
                    else if(pIec103->is_985_recorder)
                        asdu247For985Send(dp);
                    else
                        nofFanFileNameFrameFormed(dp);
                }
                else
                {
                    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
                    {
                        zjGenrtAsdu19(dp);
                    }
                    else if(dp->special_103_type & PT103_GDWK)
                    {
                        genrtAsdu222(dp,0,IEC103_WAVE_LIST_GI);
                    }
                    else
                    {
                        if(dp->wave_send_way==0)
                            genrtAsdu23(dp,IEC103_WAVE_LIST_GI);
                        else
                            genrtAsdu222(dp,0,IEC103_WAVE_LIST_GI);
                    }
                }
                if(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)
                {
                    sponSettingGroupSend(dp);
                }
                gsGiEnd(dp,asdu->rii);
            }
        default:
            break;
    }
    
    return;
}

// 读所有被定义组的标题---240  因描述名称的最大长度小于等于32字节，每帧考虑传送GsGroupFrame个标题
// test ok 2007-09-29
int headToGsBuf(APP103 *dp,ASDU21 *asdu)
{
    Uint16 num_gin=0,group_max=0;
    Uint32 frame_num,each_frame_item_num,last_frame_item_num;
    Uint32 i,j,k=0,m,n,len=0;
    int buf_size=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];
    
    for (i=0;i<GS_DATA_GROUP_MAX;i++)
    {
        if (pIec103->gs_group_info[i].valid)
        {
            if(!dp->is_uapc_debug)              // 非调试口
            {
                if(pIec103->gs_group_info[i].debug)
                {
                    continue;
                }
            }
            
            group_max++;
        }
    }
    
    frame_num = (group_max+GS_GROUP_FRAME-1)/GS_GROUP_FRAME;
    last_frame_item_num = group_max%GS_GROUP_FRAME;

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 42;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = 240;
    local_asdu10_a.rii = asdu->rii;

    n = 0;
    for(m=0;m<frame_num;m++)
    {
        buf_size = 0;
        
        if(m!=frame_num-1)
        {
            each_frame_item_num = GS_GROUP_FRAME;
            local_asdu10_a.ngd = each_frame_item_num|0x80|dp->ngd_count;
        }
        else
        {
            if(last_frame_item_num)
                each_frame_item_num = last_frame_item_num;
            else
                each_frame_item_num = GS_GROUP_FRAME;
            local_asdu10_a.ngd = each_frame_item_num|dp->ngd_count;
        }
        dp->ngd_count ^= 0x40;
        
        memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size += sizeof(ASDU10_A);
        
        i = 0;
        while((i<each_frame_item_num) && (n<GS_DATA_GROUP_MAX))
        {
            if (pIec103->gs_group_info[n].valid)
            {
                if(!dp->is_uapc_debug)
                {
                    if(pIec103->gs_group_info[n].debug)
                    {
                        n++;
                        continue;
                    }
                }
                
                if (dp->is_uapc_debug||(pIec103->group_header_fix_chinese==0))
                {
                    j = pIec103->gs_group_info[n].gs_start_index;
                    for(k=0;k<10;k++)                  // 每个条目最多10个属性
                    {
                        if(pIec103->gs_data_103[j+k].kod!=0x0a) continue;
                        local_asdu10_b.gin_l = LSB(pIec103->gs_data_103[j+k].gin);
                        local_asdu10_b.gin_h = MSB(pIec103->gs_data_103[j+k].gin);
                        local_asdu10_b.kod = pIec103->gs_data_103[j+k].kod;
                        local_asdu10_b.gdd_type = pIec103->gs_data_103[j+k].type;
                        local_asdu10_b.gdd_size = pIec103->gs_data_103[j+k].size;
                        local_asdu10_b.gdd_num = pIec103->gs_data_103[j+k].num;
                        len = local_asdu10_b.gdd_size*local_asdu10_b.gdd_num;
                        
                        memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                        buf_size += sizeof(ASDU10_B);
                        
                        memcpy(temp_buf+buf_size,pIec103->gs_data_103[j+k].value,len);
                        buf_size += len;
                        
                        i++;
                        num_gin++;
                        break;
                    }
                }
                else if (pIec103->group_header_fix_chinese==2)				// 固定使用英文
                {
                    local_asdu10_b.gin_l = LSB(pIec103->gs_title_eng[n].gin);
                    local_asdu10_b.gin_h = MSB(pIec103->gs_title_eng[n].gin);
                    local_asdu10_b.kod = pIec103->gs_title_eng[n].kod;
                    local_asdu10_b.gdd_type = pIec103->gs_title_eng[n].type;
                    local_asdu10_b.gdd_size = pIec103->gs_title_eng[n].size;
                    local_asdu10_b.gdd_num = pIec103->gs_title_eng[n].num;
                    len = local_asdu10_b.gdd_size*local_asdu10_b.gdd_num;
                    
                    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                    buf_size += sizeof(ASDU10_B);
                    
                    memcpy(temp_buf+buf_size,pIec103->gs_title_eng[n].value,len);
                    buf_size += len;
                    
                    i++;
                    num_gin++;
                }
                else								// 不是PCS_PC的时候,且投上固定上送中文
                {
                    local_asdu10_b.gin_l = LSB(pIec103->gs_title_chs[n].gin);
                    local_asdu10_b.gin_h = MSB(pIec103->gs_title_chs[n].gin);
                    local_asdu10_b.kod = pIec103->gs_title_chs[n].kod;
                    local_asdu10_b.gdd_type = pIec103->gs_title_chs[n].type;
                    local_asdu10_b.gdd_size = pIec103->gs_title_chs[n].size;
                    local_asdu10_b.gdd_num = pIec103->gs_title_chs[n].num;
                    len = local_asdu10_b.gdd_size*local_asdu10_b.gdd_num;
                    
                    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                    buf_size += sizeof(ASDU10_B);
                    
                    memcpy(temp_buf+buf_size,pIec103->gs_title_chs[n].value,len);
                    buf_size += len;
                    
                    i++;
                    num_gin++;
                }
                if (   ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
                    && (pIec103->gs_group_info[n].type == GSDT_MEASURE))                        // 最高优先级，高于固定中文组标题
                {
                    num_gin--;
                    buf_size -= sizeof(ASDU10_B);
                    buf_size -= len;
                
                    local_asdu10_b.gin_l = LSB(pIec103->gs_title_uart[n].gin);
                    local_asdu10_b.gin_h = MSB(pIec103->gs_title_uart[n].gin);
                    local_asdu10_b.kod = pIec103->gs_title_uart[n].kod;
                    local_asdu10_b.gdd_type = pIec103->gs_title_uart[n].type;
                    local_asdu10_b.gdd_size = pIec103->gs_title_uart[n].size;
                    local_asdu10_b.gdd_num = pIec103->gs_title_uart[n].num;
                    len = local_asdu10_b.gdd_size*local_asdu10_b.gdd_num;
                    
                    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                    buf_size += sizeof(ASDU10_B);
                    
                    memcpy(temp_buf+buf_size,pIec103->gs_title_uart[n].value,len);
                    buf_size += len;
                    
                    num_gin++;
                }
            }
            n++;
        }
        
        if(num_gin)
            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
    }
    
    if(num_gin==0) 
    {                                        // COT=43, no required data
        asdu10Cot4x(dp,0xff00,asdu->rii,240,43,0x01,0x02);
        return -1;
    }

    return 0;
}

// 读一个组内的所有条目的值或属性---241 // 每帧报文传GS_GROUP_FRAME个数据集
// test ok 2007-09-30
int vlAttrToGsBuf(APP103 *dp,ASDU21 *asdu)
{
    Uint32 start=0,end=0;
    Uint32 ngd,num_gin=0,local_cnt=0,group_fame=0;
    Uint32 frame_num,last_frame_item_num,frame_cnt=0;
    Uint32 i,len;
    Uint16 gin;
    int buf_size=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];
    char list_value_buf[128];

    gin = (asdu->data[0].gin_h<<8) | asdu->data[0].gin_l;
    
    if (pIec103->gs_group_info[LSB(gin)].type != GSDT_UNDEF)
    {
        start = pIec103->gs_group_info[LSB(gin)].gs_start_index;
        end = pIec103->gs_group_info[LSB(gin)].gs_end_index;
    }
    else
    {
        start = 0;
        end = 0;
    }
    
    // 调试变量录波部分不给非调试口获取
    if (dp->is_uapc_debug == 0)
    {
        if (pIec103->gs_group_info[LSB(gin)].type == GSDT_DISTURB_ANA)
        {
            end = start + 2 + pIec103->wave_inst_user_ctrl_num*5;
        }
    }
        
    // 满足条件的条目数
    for(i=start;i<end;i++) 
        if(pIec103->gs_data_103[i].kod==asdu->data[0].kod) local_cnt++;

    if( ( (pIec103->gs_group_info[LSB(gin)].debug==1)&&(dp->is_uapc_debug==0) )
     || (pIec103->gs_group_info[LSB(gin)].valid==0)
     || (start>=end) || (local_cnt==0) )
    {
        asdu10Cot4x(dp,gin,asdu->rii,241,43,0x01,0x01);       // 通用分类回答码：1--无效的通用分类标识序号 Answer invalid GIN
        return -1;
    }

    if(  (asdu->data[0].kod == 0x15)
      || (asdu->data[0].kod == 0x16)
      || (asdu->data[0].kod == 0x17) )
    {
        group_fame = 1;// 如果是列表型值，可能较长
    }
    else
    {
        group_fame = GS_GROUP_FRAME;
    }

    frame_num = (local_cnt+group_fame-1)/group_fame;
    last_frame_item_num = local_cnt%group_fame;

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 42;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = 241;
    local_asdu10_a.rii = asdu->rii;

    buf_size = sizeof(ASDU10_A);

    ngd = 0;
    for(i=start;i<end;i++) 
    {
        if( (LSB(pIec103->gs_data_103[i].gin)!=asdu->data[0].gin_l) 
         || (pIec103->gs_data_103[i].kod!=asdu->data[0].kod))
            continue;                             //GIN组号相同并且KOD相同则有效，否则继续查找

        if ((dp->is_uapc_debug==0)&&(pIec103->gs_data_103[i].attr&0x01))
        {
            continue;
        }
        local_asdu10_b.gin_l = LSB(pIec103->gs_data_103[i].gin);
        local_asdu10_b.gin_h = MSB(pIec103->gs_data_103[i].gin);
        local_asdu10_b.kod = pIec103->gs_data_103[i].kod;
        
        // 调试工具召唤遥测量时，固定按照短实数上送
        if( (pIec103->gs_data_103[i].kod == 0x01)
         && (pIec103->gs_group_info[LSB(gin)].type == GSDT_TELEMETER)
         && (dp->is_uapc_debug) )
        {
            local_asdu10_b.gdd_type = 0x07;
            local_asdu10_b.gdd_size = 0x04;
            local_asdu10_b.gdd_num = 0x01;
        }
        else if ( ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
               && (pIec103->gs_data_103[i].kod == 0x0a) 
               && (pIec103->gs_group_info[LSB(gin)].type == GSDT_MEASURE)
               && (MSB(pIec103->gs_data_103[i].gin) == 0))                                 // 最高优先级，高于固定中文组标题
        {
            local_asdu10_b.gdd_type = pIec103->gs_title_uart[LSB(gin)].type;
            local_asdu10_b.gdd_size = pIec103->gs_title_uart[LSB(gin)].size;
            local_asdu10_b.gdd_num = pIec103->gs_title_uart[LSB(gin)].num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送中文组标题
        {
            local_asdu10_b.gdd_type = pIec103->gs_title_chs[LSB(gin)].type;
            local_asdu10_b.gdd_size = pIec103->gs_title_chs[LSB(gin)].size;
            local_asdu10_b.gdd_num = pIec103->gs_title_chs[LSB(gin)].num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_chs.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送nof中文描述
        {
            local_asdu10_b.gdd_type = pIec103->gs_nof_chs.type;
            local_asdu10_b.gdd_size = pIec103->gs_nof_chs.size;
            local_asdu10_b.gdd_num = pIec103->gs_nof_chs.num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送英文组标题
        {
            local_asdu10_b.gdd_type = pIec103->gs_title_eng[LSB(gin)].type;
            local_asdu10_b.gdd_size = pIec103->gs_title_eng[LSB(gin)].size;
            local_asdu10_b.gdd_num = pIec103->gs_title_eng[LSB(gin)].num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_eng.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送nof英文描述
        {
            local_asdu10_b.gdd_type = pIec103->gs_nof_eng.type;
            local_asdu10_b.gdd_size = pIec103->gs_nof_eng.size;
            local_asdu10_b.gdd_num = pIec103->gs_nof_eng.num;
        }
        else
        {
            local_asdu10_b.gdd_type = pIec103->gs_data_103[i].type;
            local_asdu10_b.gdd_size = pIec103->gs_data_103[i].size;
            local_asdu10_b.gdd_num = pIec103->gs_data_103[i].num;
        }

        memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
        buf_size += sizeof(ASDU10_B);

        if(local_asdu10_b.gdd_type==0x02)  // 成组8位串
            len = (local_asdu10_b.gdd_size+7)/8*local_asdu10_b.gdd_num;
        else
            len = local_asdu10_b.gdd_size*local_asdu10_b.gdd_num;

        // 遥测格式为12时，调试工具利用241召唤遥测量时，上送精度m.n=0.0，由调试工具固定置7位小数
        // if( (pIec103->gs_data_103[i].kod == 0x05)
        // && (pIec103->telemeter_format == 0)
        // && (pIec103->gs_group_info[LSB(gin)].type == GSDT_TELEMETER)
        // && (dp->is_uapc_debug) )
        // {
        //     for(j=0;j<len;j++)
        //         pIec103->gs_data_103[i].value[j] = 0;
        // }
        
        if (   ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
            && (pIec103->gs_data_103[i].kod == 0x0a) 
            && (pIec103->gs_group_info[LSB(gin)].type == GSDT_MEASURE)
            && (MSB(pIec103->gs_data_103[i].gin) == 0))                                 // 最高优先级，高于固定中文组标题
        {
            memcpy(temp_buf+buf_size,pIec103->gs_title_uart[LSB(gin)].value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0)  && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送中文组标题
        {
            memcpy(temp_buf+buf_size,pIec103->gs_title_chs[LSB(gin)].value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_chs.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送nof中文描述
        {
            memcpy(temp_buf+buf_size,pIec103->gs_nof_chs.value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0)  && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送英文组标题
        {
            memcpy(temp_buf+buf_size,pIec103->gs_title_eng[LSB(gin)].value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_eng.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送nof英文描述
        {
            memcpy(temp_buf+buf_size,pIec103->gs_nof_eng.value,len);
        }
        else
        {
            memcpy(temp_buf+buf_size,pIec103->gs_data_103[i].value,len);
        }
        // 如果是实际值,则需要重新赋值
        if(pIec103->gs_data_103[i].kod == 0x01) 
        {
            if(valueToGsData(dp,pIec103->gs_data_103[i].gin,i)==0) 
                memcpy(temp_buf+buf_size,dp->gs_data_value,len);
        }
        else if(  (pIec103->gs_data_103[i].kod == 0x15)
               || (pIec103->gs_data_103[i].kod == 0x16) )
        {
            if(listValueToGsData(dp,list_value_buf,pIec103->gs_data_103[i].gin,i)==0) 
                memcpy(temp_buf+buf_size,list_value_buf,len);
        }
        else if(pIec103->gs_data_103[i].kod == 0x17)
        {
            if(matrixValueToGsData(dp,list_value_buf,pIec103->gs_data_103[i].gin,i)==0) 
                memcpy(temp_buf+buf_size,list_value_buf,len);
        }
        buf_size += len;

        num_gin++;
        ngd++;
        if( (ngd==group_fame)
         || ((frame_cnt==(frame_num-1))&&(ngd==last_frame_item_num)) )
        {
            local_asdu10_a.ngd = ngd|dp->ngd_count;       // continue=1,count
            if(frame_cnt!=(frame_num-1)) local_asdu10_a.ngd |= 0x80;
            dp->ngd_count ^= 0x40;                                  // 一位计数器

            memcpy(temp_buf+0,&local_asdu10_a,sizeof(ASDU10_A));
            
            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);

            buf_size = sizeof(ASDU10_A);
            
            ngd = 0;
            frame_cnt++;
            if(frame_cnt>=frame_num) break;
        }
    }

    if(num_gin==0) 
    {                                        // COT=43, no required data
        asdu10Cot4x(dp,gin,asdu->rii,241,43,0x01,0x02);       // 通用分类回答码：2--不存在所请求的数据
        return -1;
    }
    
    return 0;
}

// 读单个条目的目录---243
// test ok 2007-10-02
int rdDirSnglToGsBuf(APP103 *dp,ASDU21 *asdu)
{
    Uint32 start=0,end=0;
    Uint16 gin;
    Uint8  num_gin=0;
    Uint32 i,len;
    int buf_size=0;
    ASDU11_A local_asdu11_a;
    ASDU11_B local_asdu11_b;
    char temp_buf[256];

    gin = (asdu->data[0].gin_h<<8) | asdu->data[0].gin_l;
    
    if( (dp->is_uapc_debug==0) && (pIec103->gs_group_info[LSB(gin)].debug==1) )
    {
        asdu10Cot4x(dp,gin,asdu->rii,243,43,0x01,0x01);       // 通用分类回答码：1--无效的通用分类标识序号 Answer invalid GIN
        return -1;
    }

    local_asdu11_a.type = 0x0b;
    local_asdu11_a.vsq = IEC103_VSQ;
    local_asdu11_a.cot = 42;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu11_a.com_addr = 1;
    else
        local_asdu11_a.com_addr = dp->addr;
    local_asdu11_a.fun = 0xfe;
    local_asdu11_a.inf = 243;
    local_asdu11_a.rii = asdu->rii;
    local_asdu11_a.gin_l = LSB(gin);
    local_asdu11_a.gin_h = MSB(gin);
    local_asdu11_a.nde = 0x00;                              // 描述元素的数目（NDE）

    memcpy(temp_buf+buf_size,&local_asdu11_a,sizeof(ASDU11_A));
    buf_size += sizeof(ASDU11_A);

    if (pIec103->gs_group_info[LSB(gin)].type != GSDT_UNDEF)
    {
        start = pIec103->gs_group_info[LSB(gin)].gs_start_index;                              // 该组条目的起始号
        end = pIec103->gs_group_info[LSB(gin)].gs_end_index;                                  // 该组条目的结束号
    }
    else
    {
        start = 0;
        end = 0;
    }
    
    // 调试变量录波部分不给非调试口获取
    if( (pIec103->gs_group_info[LSB(gin)].type == GSDT_DISTURB_ANA)
     && (dp->is_uapc_debug==0) ) 
        end -= pIec103->wave_inst_debug_ctrl_num*5;

    for(i=start;i<end;i++) 
    {
        if((pIec103->gs_data_103[i].gin)!=gin) continue;
        if ((dp->is_uapc_debug==0)&&(pIec103->gs_data_103[i].attr&0x01))
        {
            continue;
        }
        
        local_asdu11_b.kod = pIec103->gs_data_103[i].kod;
        
        //调试工具召唤遥测量时，固定按照短实数上送
        if( (pIec103->gs_data_103[i].kod == 0x01)
         && (pIec103->gs_group_info[LSB(gin)].type == GSDT_TELEMETER)
         && (dp->is_uapc_debug) )
        {
            local_asdu11_b.gdd_type = 0x07;
            local_asdu11_b.gdd_size = 0x04;
            local_asdu11_b.gdd_num = 0x01;
        }
        else if ( ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
               && (pIec103->gs_data_103[i].kod == 0x0a) 
               && (pIec103->gs_group_info[LSB(gin)].type == GSDT_MEASURE)
               && (MSB(pIec103->gs_data_103[i].gin) == 0))                                 // 最高优先级，高于固定中文组标题
        {
            local_asdu11_b.gdd_type = pIec103->gs_title_uart[LSB(gin)].type;
            local_asdu11_b.gdd_size = pIec103->gs_title_uart[LSB(gin)].size;
            local_asdu11_b.gdd_num = pIec103->gs_title_uart[LSB(gin)].num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送中文组标题
        {
            local_asdu11_b.gdd_type = pIec103->gs_title_chs[LSB(gin)].type;
            local_asdu11_b.gdd_size = pIec103->gs_title_chs[LSB(gin)].size;
            local_asdu11_b.gdd_num = pIec103->gs_title_chs[LSB(gin)].num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_chs.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送nof中文描述
        {
            local_asdu11_b.gdd_type = pIec103->gs_nof_chs.type;
            local_asdu11_b.gdd_size = pIec103->gs_nof_chs.size;
            local_asdu11_b.gdd_num = pIec103->gs_nof_chs.num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送英文组标题
        {
            local_asdu11_b.gdd_type = pIec103->gs_title_eng[LSB(gin)].type;
            local_asdu11_b.gdd_size = pIec103->gs_title_eng[LSB(gin)].size;
            local_asdu11_b.gdd_num = pIec103->gs_title_eng[LSB(gin)].num;
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_eng.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送nof英文描述
        {
            local_asdu11_b.gdd_type = pIec103->gs_nof_eng.type;
            local_asdu11_b.gdd_size = pIec103->gs_nof_eng.size;
            local_asdu11_b.gdd_num = pIec103->gs_nof_eng.num;
        }
        else
        {
            local_asdu11_b.gdd_type = pIec103->gs_data_103[i].type;
            local_asdu11_b.gdd_size = pIec103->gs_data_103[i].size;
            local_asdu11_b.gdd_num = pIec103->gs_data_103[i].num;
        }
        
        memcpy(temp_buf+buf_size,&local_asdu11_b,sizeof(ASDU11_B));
        buf_size += sizeof(ASDU11_B);
        
        if(local_asdu11_b.gdd_type==0x02)     // 成组8位串
            len = (local_asdu11_b.gdd_size+7)/8*local_asdu11_b.gdd_num;
        else
            len = local_asdu11_b.gdd_size*local_asdu11_b.gdd_num;

        if (   ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
            && (pIec103->gs_data_103[i].kod == 0x0a) 
            && (pIec103->gs_group_info[LSB(gin)].type == GSDT_MEASURE)
            && (MSB(pIec103->gs_data_103[i].gin) == 0))                                 // 最高优先级，高于固定中文组标题
        {
            memcpy(temp_buf+buf_size,pIec103->gs_title_uart[LSB(gin)].value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送中文组标题
        {
            memcpy(temp_buf+buf_size,pIec103->gs_title_chs[LSB(gin)].value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_chs.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送nof中文描述
        {
            memcpy(temp_buf+buf_size,pIec103->gs_nof_chs.value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送英文组标题
        {
            memcpy(temp_buf+buf_size,pIec103->gs_title_eng[LSB(gin)].value,len);
        }
        else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_eng.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送nof英文描述
        {
            memcpy(temp_buf+buf_size,pIec103->gs_nof_eng.value,len);
        }
        else
        {
            memcpy(temp_buf+buf_size,pIec103->gs_data_103[i].value,len);
        }

        // 如果是实际值,则需要重新赋值
        if(pIec103->gs_data_103[i].kod == 0x01) 
        {
            if(valueToGsData(dp,pIec103->gs_data_103[i].gin,i)==0) 
                memcpy(temp_buf+buf_size,dp->gs_data_value,len);
        }
        buf_size += len;
        num_gin++;
    }
    
    if(num_gin==0)
    {                                        // COT=43, no required data
        asdu10Cot4x(dp,gin,asdu->rii,243,43,0x01,0x02);       // 通用分类回答码：2--不存在所请求的数据
        return -1;
    }
    else
    {
        temp_buf[9] = num_gin;
        addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
    }
    
    return 0;
}

// 读单个条目的值或属性--244
// test ok 2007-09-30
int rdSnglToGsBuf(APP103 *dp,ASDU21 *asdu)
{
    Uint32 start=0,end=0,gin,ngd=0;
    Uint8  kod;
    Uint32 i,len,local_step=0,num_gin=0,length;
    int buf_size=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 42;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = 244;
    local_asdu10_a.rii = asdu->rii;
    local_asdu10_a.ngd = 0x01;

    buf_size = sizeof(ASDU10_A);
    length = sizeof(ASDU10_A);

    do {                                                    // cycle nog times or length < 242
        gin = (asdu->data[local_step].gin_h<<8) | asdu->data[local_step].gin_l;
        kod = asdu->data[local_step].kod;

        if (pIec103->gs_group_info[LSB(gin)].type != GSDT_UNDEF)
        {
            start = pIec103->gs_group_info[LSB(gin)].gs_start_index;                          // 该组条目的起始号
            end = pIec103->gs_group_info[LSB(gin)].gs_end_index;                              // 该组条目的结束号
        }
        else
        {
            start = 0;
            end = 0;
        }
        
        for(i=start;i<end;i++) 
        {
            if(pIec103->gs_data_103[i].gin!=gin) continue;
            if(pIec103->gs_data_103[i].kod!=kod) continue;
            if ((dp->is_uapc_debug==0)&&(pIec103->gs_data_103[i].attr&0x01))
            {
                continue;
            }
            
            local_asdu10_b.gin_l = LSB(pIec103->gs_data_103[i].gin);
            local_asdu10_b.gin_h = MSB(pIec103->gs_data_103[i].gin);
            local_asdu10_b.kod = pIec103->gs_data_103[i].kod;
            
            //调试工具召唤遥测量时，固定按照短实数上送
            if( (pIec103->gs_data_103[i].kod == 0x01)
             && (pIec103->gs_group_info[LSB(gin)].type == GSDT_TELEMETER)
             && (dp->is_uapc_debug) )
            {
                local_asdu10_b.gdd_type = 0x07;
                local_asdu10_b.gdd_size = 0x04;
                local_asdu10_b.gdd_num = 0x01;
            }
            else if ( ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
                   && (pIec103->gs_data_103[i].kod == 0x0a) 
                   && (pIec103->gs_group_info[LSB(gin)].type == GSDT_MEASURE)
                   && (MSB(pIec103->gs_data_103[i].gin) == 0))                                 // 最高优先级，高于固定中文组标题
            {
                local_asdu10_b.gdd_type = pIec103->gs_title_uart[LSB(gin)].type;
                local_asdu10_b.gdd_size = pIec103->gs_title_uart[LSB(gin)].size;
                local_asdu10_b.gdd_num = pIec103->gs_title_uart[LSB(gin)].num;
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0)  && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送中文组标题
            {
                local_asdu10_b.gdd_type = pIec103->gs_title_chs[LSB(gin)].type;
                local_asdu10_b.gdd_size = pIec103->gs_title_chs[LSB(gin)].size;
                local_asdu10_b.gdd_num = pIec103->gs_title_chs[LSB(gin)].num;
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_chs.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送nof中文描述
            {
                local_asdu10_b.gdd_type = pIec103->gs_nof_chs.type;
                local_asdu10_b.gdd_size = pIec103->gs_nof_chs.size;
                local_asdu10_b.gdd_num = pIec103->gs_nof_chs.num;
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送英文组标题
            {
                local_asdu10_b.gdd_type = pIec103->gs_title_eng[LSB(gin)].type;
                local_asdu10_b.gdd_size = pIec103->gs_title_eng[LSB(gin)].size;
                local_asdu10_b.gdd_num = pIec103->gs_title_eng[LSB(gin)].num;
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_eng.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送nof英文描述
            {
                local_asdu10_b.gdd_type = pIec103->gs_nof_eng.type;
                local_asdu10_b.gdd_size = pIec103->gs_nof_eng.size;
                local_asdu10_b.gdd_num = pIec103->gs_nof_eng.num;
            }
            else
            {
                local_asdu10_b.gdd_type = pIec103->gs_data_103[i].type;
                local_asdu10_b.gdd_size = pIec103->gs_data_103[i].size;
                local_asdu10_b.gdd_num = pIec103->gs_data_103[i].num;
            }
            
            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);

            if(local_asdu10_b.gdd_type==0x02)
                len = (pIec103->gs_data_103[i].size+7)/8*pIec103->gs_data_103[i].num;
            else
                len = pIec103->gs_data_103[i].size*pIec103->gs_data_103[i].num;

            if (   ((dp == &app103[RS485A]) || (dp == &app103[RS485B]))
                && (pIec103->gs_data_103[i].kod == 0x0a) 
                && (pIec103->gs_group_info[LSB(gin)].type == GSDT_MEASURE)
                && (MSB(pIec103->gs_data_103[i].gin) == 0))                                 // 最高优先级，高于固定中文组标题
            {
                memcpy(temp_buf+buf_size,pIec103->gs_title_uart[LSB(gin)].value,len);
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送中文组标题
            {
                memcpy(temp_buf+buf_size,pIec103->gs_title_chs[LSB(gin)].value,len);
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_chs.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==1))	// 不是PCS_PC则固定上送nof中文描述
            {
                memcpy(temp_buf+buf_size,pIec103->gs_nof_chs.value,len);
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (MSB(pIec103->gs_data_103[i].gin)==0) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送英文组标题
            {
                memcpy(temp_buf+buf_size,pIec103->gs_title_eng[LSB(gin)].value,len);
            }
            else if ( (pIec103->gs_data_103[i].kod==0x0a) && (pIec103->gs_data_103[i].gin==pIec103->gs_nof_eng.gin) && (dp->is_uapc_debug==0) && (pIec103->group_header_fix_chinese==2))	// 不是PCS_PC则固定上送nof英文描述
            {
                memcpy(temp_buf+buf_size,pIec103->gs_nof_eng.value,len);
            }
            else
            {
                memcpy(temp_buf+buf_size,pIec103->gs_data_103[i].value,len);
            }
            // 如果是实际值,则需要重新赋值
            if(pIec103->gs_data_103[i].kod == 0x01) 
            {
                if(valueToGsData(dp,pIec103->gs_data_103[i].gin,i)==0) 
                    memcpy(temp_buf+buf_size,dp->gs_data_value,len);
            }
            buf_size += len;

            length += sizeof(ASDU10_B);
            length += len;
            num_gin++;
            ngd++;
            break;
        }
        local_step++;
        
        if(length>=220)
        {
            local_asdu10_a.ngd = ngd;
            if(local_step<asdu->nog )
                local_asdu10_a.ngd |= 0x80;
            local_asdu10_a.ngd |= dp->ngd_count;
            dp->ngd_count ^= 0x40;

            memcpy(temp_buf+0,&local_asdu10_a,sizeof(ASDU10_A));
            
            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);

            buf_size = sizeof(ASDU10_A);
            length = sizeof(ASDU10_A);
            ngd = 0;
        }
    } while(local_step<asdu->nog);
    
    // 处理最后一帧
    if(ngd)
    {
        local_asdu10_a.ngd = ngd;
        local_asdu10_a.ngd |= dp->ngd_count;
        dp->ngd_count ^= 0x40;

        memcpy(temp_buf+0,&local_asdu10_a,sizeof(ASDU10_A));
        
        addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
    }

    if(num_gin==0) 
    {                                        // COT=43, no required data
        asdu10Cot4x(dp,(asdu->data[local_step].gin_h<<8) | asdu->data[local_step].gin_l,asdu->rii,244,43,0x01,0x02);  // 通用分类回答码：2--不存在所请求的数据
        return -1;
    }
    
    return 0;
}

// 通用分类服务总查询--244
// test ok 2007-10-02
int asdu10Gs(APP103 *dp,Uint8 rii)
{
    Uint8   data[10];
    SEVEN_TIME local_current_time;
    int i,m;
    int buf_size=0,item_cnt;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    REFPARAMETER* refer_table;
    Uint16 *p_gin_value;
    SIGNAL_VALUE **p_signal_val;
    Uint8 *p_ctrl_value;
    IN_VALUE *p_in_value;
    char temp_buf[256];
    DESCRIPTION **pp_signal_desc;
    int local_int_value=0;
    float local_float_value=0;
    double local_double_value=0;
    Uint32 new_time_val_s;
    Uint16 new_time_val_ms;
    struct tm local_tm;
    time_t local_time_t;

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 9;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = 244;
    local_asdu10_a.rii = rii;
    local_asdu10_a.ngd = 0;
    
    local_asdu10_b.kod = 1;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
    {
        local_asdu10_b.gdd_type = 9;                               // 带识标的报文
        local_asdu10_b.gdd_size = 1;
    }
    else
    {
        local_asdu10_b.gdd_type = 18;                               // 带识标的报文
        local_asdu10_b.gdd_size = 6;
    }
    local_asdu10_b.gdd_num = 1;
    
    // 此时直接给出的时间有误差,但由于slave给出的带时标的值只有ms,而线程与任务又不同步
    getCurrentSevenTime(&local_current_time);
    data[1] = local_current_time.ms_l;
    data[2] = local_current_time.ms_h;
    data[3] = local_current_time.minu;
    data[4] = local_current_time.hour;
    data[5] = rii;

    for(m=0;m<4;m++)
    {
        if(m==0)
        {
            refer_table = pIec103->trip_refer_table;
            p_gin_value = pIec103->p_trip_gin_value;
            p_signal_val = pIec103->p_trip_value;
            p_ctrl_value = pIec103->p_trip_ctrl_value;
            pp_signal_desc = pIec103->trip_description;
        }
        else if(m==1)
        {
            refer_table = pIec103->selfsuperv_refer_table;
            p_gin_value = pIec103->p_selfsuperv_gin_value;
            p_signal_val = pIec103->p_selfsuperv_value;
            p_ctrl_value = pIec103->p_selfsuperv_ctrl_value;
            pp_signal_desc = pIec103->selfsuperv_description;
        }
        else if(m==2)               // 遥信和硬压板分组送，仅修改通用分类服务总召的情况，其他情况暂不修改
        {
            refer_table = pIec103->binchg_refer_table;
            p_gin_value = pIec103->p_binchg_gin_value;
            p_signal_val = pIec103->p_binchg_value;
            p_ctrl_value = pIec103->p_binchg_ctrl_value;
            pp_signal_desc = pIec103->binchg_description;
        }
        else
        {
            refer_table = pIec103->binchg_refer_table;
            p_gin_value = pIec103->p_binchg_gin_value;
            p_signal_val = pIec103->p_binchg_value;
            p_ctrl_value = pIec103->p_binchg_ctrl_value;
            pp_signal_desc = pIec103->binchg_description;
        }
        
        // 浙江103或华东103规约 总召唤 不上送动作元件
        if( (dp->special_103_type & (PT103_ZJ | PT103_HD)) && (m==0) )
            continue;

        item_cnt = 0;

        memcpy(temp_buf,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size = sizeof(ASDU10_A);

        for(i=0;i<refer_table->num;i++)
        {
            if(p_ctrl_value[i]==0) continue;
            if ((m==2) && (pIec103->p_binchg_bi_ctrl_value[i]==0))
            {
                continue;
            }
            if ((m==3) && (pIec103->p_binchg_yx_ctrl_value[i]==0))
            {
                continue;
            }

            local_asdu10_b.gin_l = LSB(p_gin_value[i]);
            local_asdu10_b.gin_h = MSB(p_gin_value[i]);
            p_in_value = getInVarVal(p_signal_val[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GS getInVarVal NULL");
                return -1;
            }
            
            if(    (pp_signal_desc[i])
                && (pp_signal_desc[i]->is_dps)
                && ((m==2) || (m==3)))
            {
                data[0] = (p_in_value->c_value>>6)&0x03;
            }
            else
            {
                data[0] = (p_in_value->c_value&0x01) + 1;
            }
            
//            local_asdu10_a.ngd = 0x01|dp->ngd_count;
//            dp->ngd_count ^= 0x40;          // 一位计数器翻转
//            local_asdu10_a.ngd |= 0x80;   // 后续状态位(靠GiEnd清0)
            
            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);
            
            if(dp->special_103_type & (PT103_ZJ | PT103_HD))
            {
                memcpy(temp_buf+buf_size,data,1);
                buf_size += 1;
            }
            else
            {
                memcpy(temp_buf+buf_size,data,6);
                buf_size += 6;
            }
            
            item_cnt++;
            if(item_cnt >= 16)          // 单帧最多上送16个信息点
            {
                temp_buf[7] = 0x80 | dp->ngd_count | item_cnt;      // NGD更新,后续状态位靠GiEnd清0
                dp->ngd_count ^= 0x40;          // 一位计数器翻转           
                
                addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
                item_cnt = 0;
                buf_size = sizeof(ASDU10_A);
            }
        }
        
        if(item_cnt > 0)
        {
            temp_buf[7] = 0x80 | dp->ngd_count | item_cnt;      // NGD更新,后续状态位靠GiEnd清0
            dp->ngd_count ^= 0x40;          // 一位计数器翻转
            
            addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
        }
    }

    // add by houxd, 2015-06-25, 档位信息与RCS测控保持一致，放置在遥信的后面上送
    if (pIec103->telestep_valid_num)
    {
        refer_table = pIec103->telestep_refer_table;
        p_gin_value = pIec103->p_telestep_gin_value;
        p_signal_val = pIec103->p_telestep_value;
        p_ctrl_value = pIec103->p_telestep_ctrl_value;
        pp_signal_desc = pIec103->telestep_description;

        item_cnt = 0;
        memcpy(temp_buf,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size = sizeof(ASDU10_A);

        local_asdu10_b.kod = 1;
        local_asdu10_b.gdd_type = 202;
        local_asdu10_b.gdd_size = 8;
        local_asdu10_b.gdd_num = 1;

        data[3] = 0;
        new_time_val_s  = local_s;
        new_time_val_ms = local_ms;
        local_time_t = new_time_val_s;
        localtime_r(&local_time_t, &local_tm);
        data[4] = LSB(local_tm.tm_sec*1000+new_time_val_ms);
        data[5] = MSB(local_tm.tm_sec*1000+new_time_val_ms);
        data[6] = local_tm.tm_min;
        data[7] = local_tm.tm_hour;

        for (i=0;i<refer_table->num;i++)
        {
            if(p_ctrl_value[i]==0) continue;
            local_asdu10_b.gin_l = LSB(p_gin_value[i]);
            local_asdu10_b.gin_h = MSB(p_gin_value[i]);
            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);

            p_in_value = getInVarVal(p_signal_val[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GS getInVarVal NULL");
                return -1;
            }
            else
            {
                if(pp_signal_desc[i]->type == FLOAT_TYPE)
                    local_float_value = p_in_value->f_value;
                else if(pp_signal_desc[i]->type == BITS_TYPE)
                    local_int_value = ((Uint8)p_in_value->c_value)&0x01;
                else if(pp_signal_desc[i]->type == INT8_TYPE)
                {
                    if( pp_signal_desc[i]->is_unsigned
                        || strchr(pp_signal_desc[i]->format,'u')
                        || strchr(pp_signal_desc[i]->format,'x')
                        || strchr(pp_signal_desc[i]->format,'X')
                        || strchr(pp_signal_desc[i]->format,'o') )
                        local_int_value = (Uint8)p_in_value->c_value;
                    else
                        local_int_value = (char)p_in_value->c_value;
                }
                else if(pp_signal_desc[i]->type == INT16_TYPE)
                {
                    if( pp_signal_desc[i]->is_unsigned
                        || strchr(pp_signal_desc[i]->format,'u')
                        || strchr(pp_signal_desc[i]->format,'x')
                        || strchr(pp_signal_desc[i]->format,'X')
                        || strchr(pp_signal_desc[i]->format,'o') )
                        local_int_value = (Uint16)p_in_value->i_value;
                    else
                        local_int_value = (int16)p_in_value->i_value;
                }
                else if(pp_signal_desc[i]->type == INT32_TYPE)
                {
                    if( pp_signal_desc[i]->is_unsigned
                        || strchr(pp_signal_desc[i]->format,'u')
                        || strchr(pp_signal_desc[i]->format,'x')
                        || strchr(pp_signal_desc[i]->format,'X')
                        || strchr(pp_signal_desc[i]->format,'o') )
                        local_int_value = (Uint32)p_in_value->l_value;
                    else
                        local_int_value = (int32)p_in_value->l_value;
                }
                else 
                    local_int_value = 0;

                if (pp_signal_desc[i]->type == FLOAT_TYPE)
                {
                    local_double_value = local_float_value;
                } 
                else
                {
                    local_double_value = local_int_value;
                }

                if (pp_signal_desc[i]->config.d_float.norm && pp_signal_desc[i]->config.d_float.prm) 
                {
                    local_double_value = local_double_value * pp_signal_desc[i]->config.d_float.norm / pp_signal_desc[i]->config.d_float.prm;
                }

                // 目前仅考虑档位，此数应该为整数，特殊处理
                local_int_value = rint(local_double_value);
                local_float_value = local_int_value;
                HEX_TO_BCD_FLOAT(local_float_value,data,4,2);
               
                memcpy(temp_buf+buf_size,data,8);
                buf_size += 8;

                item_cnt++;
                if(item_cnt >= 16)                                      // 6+8+(6+8)*16+2 < 256
                {
                    temp_buf[7] = 0x80 | dp->ngd_count | item_cnt;      // NGD更新,后续状态位靠GiEnd清0
                    dp->ngd_count ^= 0x40;                              // 一位计数器翻转           

                    addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
                    item_cnt = 0;
                    buf_size = sizeof(ASDU10_A);
                }
            }
        }

        if(item_cnt > 0)
        {
            temp_buf[7] = 0x80 | dp->ngd_count | item_cnt;      // NGD更新,后续状态位靠GiEnd清0
            dp->ngd_count ^= 0x40;          // 一位计数器翻转

            addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);
        }
    }

    return 0;
}

// 通用分类数据的总查询结束 ---245
// test ok 2007-10-02
void gsGiEnd(APP103 *dp,Uint8 rii)
{
    int buf_size=0;
    ASDU10_A local_asdu10_a;
    char temp_buf[256];

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 10;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = 245;
    local_asdu10_a.rii = rii;
    local_asdu10_a.ngd = 0;

    buf_size = 0;
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);

    addL1ListBufWithCheck(dp,temp_buf,FUNGI,buf_size);

    return;
}

// ASDU10通用分类数据 with COT=41,40,43 to Generic service buffer
// test ok 2007-09-30
void asdu10Cot4x(APP103 *dp,Uint16 gin,Uint8 rii,Uint8 inf,Uint8 cot,Uint8 ngd,Uint8 answer)
{
    int buf_size=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = cot;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = inf;
    local_asdu10_a.rii = rii;
    local_asdu10_a.ngd = ngd;

    buf_size = 0;
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);

    if(ngd) 
    {
        local_asdu10_b.gin_l = LSB(gin);
        local_asdu10_b.gin_h = MSB(gin);
        local_asdu10_b.kod = 0;                             // No kod specified
        local_asdu10_b.gdd_type = 0x16;
        local_asdu10_b.gdd_size = 1;
        local_asdu10_b.gdd_num = 1;

        memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
        buf_size += sizeof(ASDU10_B);

        memcpy(temp_buf+buf_size,&answer,1);
        buf_size += 1;
    }
    
    addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);

    return;
}

//--------------------------------------------------------------------------------
//   Function: genericWrite
//      Input: 
//     Output: 
//     Return: 
//Description: 通用分类数据写
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-06 23:00    增加远方修改定值、远方控制压板、远方切区控制字
//  YanDengxue      2010-08-26 15:00    修改远方触发录波条目可能会影响遥调的bug
//  YanDengxue      2010-08-27 15:00    修正本函数中解析有符号数时未做符号扩展的bug
//  LiDewen         2010-09-21 11:00    遥控出错后，遥控选择一直无法成功,出错原因是可能本次recv_gid[0].c_value异常,
//                                      但write_num[0]已经为1，此时没有置遥控超时，以后再次选择导致write_num[0]为2,
//                                      对于遥控执行250，可由超时判断，则不需清除数据结构
//  LiDewen         2011-02-22 22:00    增加遥控软压板功能，和遥控开关点一样，目前仅支持单点遥控软压板（数据类型911）
//--------------------------------------------------------------------------------
int genericWrite(APP103 *dp,ASDU10 *asdu)
{
    Uint8   inf,ngd,rii,gin_l,gin_h,inf_index=0;
    Uint16  gin;
    Uint32 index=0,i,j,m,len,k,start,end,sum_index,error_gin_index=0,app_length,and_value;
    int local_value,tmp_value,error_flag=0,set_modified=0,local_index,set_int_value,setcopy_error_flag;
    float local_float_value,set_float_value;
    VALUE* p_local_setting_value;
    DESCRIPTION *p_signal_desc;
    int buf_size=0;
    LIST_ITEM *p_list_item=NULL;
    char temp_buf[APP103_FIFO_DATA_LENGTH],tele_flag=0;
    COMM2LOGIC comm2logic;
    Uint8 local_cmd,local_int8_value;
    TELE_CHECK_STR *p_tele_check;
    double *p_local_double_value;
    //char *p_char_value=NULL; // 消除cgel not used告警
    VALUE *p_set_value,*p_set_value2;
    UNION_4BYTE_VALUE union_4byte_value;
    struct timespec lv_elapse_time;
    Uint8 tele_virtual_flag=0;//tele_virtual_group=0xFF; // 消除cgel not used告警
    int net_type_val[4];

    if( asdu->vsq!=0x81 ) return -1;
    if( asdu->cot!=40 ) return -1;
    if( asdu->fun!=0xfe) return -1;

    inf = asdu->inf;
    rii = asdu->rii;
    ngd = asdu->ngd&0x3F;                // 通用分类数据集数目

    if( pIec103->mon_block_state
        && (dp->is_uapc_debug==0) )
    {
        illValToGsBuf(dp,0,rii,inf,0);
        return -1;
    }
    
    if( (ngd==0) && (inf!=250) && (inf!=251) ) return -1;
    
    dp->gs_wrt_err = 0;
    for(i=0;i<ngd;i++) 
    {
        dp->store_gs_wrt[i].gin = (asdu->data[1+index]<<8) | asdu->data[index];
        index += 2;
        gin = dp->store_gs_wrt[i].gin;
        gin_l = LSB(gin);
        gin_h = MSB(gin);
        
        if( gin_h==0 ) 
        {                           // 组标题不可写
            dp->gs_wrt_err |= 0x01;
            error_gin_index = i;
            break;
        }
        dp->store_gs_wrt[i].kod = asdu->data[index++];
        if(dp->store_gs_wrt[i].kod != 0x01) 
        {             // 不是实际值属性不可写
            dp->gs_wrt_err |= 0x02;
            error_gin_index = i;
            break;
        }

        if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
         || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
         || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI)
         || (pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP)
         || (pIec103->gs_group_info[gin_l].type == GSDT_EXTENDED_OUTPUT)
         || (pIec103->gs_group_info[gin_l].type == GSDT_EXPORT)
         || (pIec103->gs_group_info[gin_l].type == GSDT_TELECTRL)
         || (pIec103->gs_group_info[gin_l].type == GSDT_TELEREGULATE)
         || (pIec103->gs_group_info[gin_l].type == GSDT_TEST_OP) )
        {
            start = pIec103->gs_group_info[gin_l].gs_start_index;                       // 该组条目的起始号
            end = pIec103->gs_group_info[gin_l].gs_end_index;                           // 该组条目的结束号
        }
        else
        {
            dp->gs_wrt_err |= 0x40;
            error_gin_index = i;
            break;
        }
        
        for(k=start;k<end;k++) 
        {
            if(pIec103->gs_data_103[k].gin != dp->store_gs_wrt[i].gin) continue;
            //只有为定值、参数、软压板或定值区号时判断kod
			if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
             || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
             || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI)
             || (pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP) )
            {
                if(pIec103->gs_data_103[k].kod != dp->store_gs_wrt[i].kod) continue;
            }
            break;
        }
        
        //加上判断，解决遥控不存在的条目、修改不存在的定值组时会修改到该组第一个条目的问题
        if(k==end)
        {
            dp->gs_wrt_err |= 0x40000;
            error_gin_index = i;
            break;
        }
        
        dp->store_gs_wrt[i].gdd_type = asdu->data[index++];
        dp->store_gs_wrt[i].gdd_size = asdu->data[index++];
        dp->store_gs_wrt[i].gdd_num = asdu->data[index++]&0x7F;  // 屏蔽掉最高位cont
        
        if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
         || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
         || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI)
         || (pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP) )
        {
            // 判断是否遥控软压板
            if (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI)
            {
                if( (dp->store_gs_wrt[i].gdd_type==0x09)     // 双点信息
                 && (dp->store_gs_wrt[i].gdd_size==0x01)
                 && (dp->store_gs_wrt[i].gdd_num==0x01) )
                {
                    tele_virtual_flag = 1;                 // 遥控识别标志
                    //tele_virtual_group = LSB(gin);         // 记住该点所属遥控软压板组 // 消除cgel not used告警
                }
            }
            else if((dp->store_gs_wrt[i].gdd_type == pIec103->gs_data_103[k].type)
            && (dp->store_gs_wrt[i].gdd_num == pIec103->gs_data_103[k].num))
            {
                if(pIec103->gs_data_103[k].type==0x01) // 字符串类型不匹配size域
                    dp->store_gs_wrt[i].string_gsdata_index = k;     // 准备修改库中的size,暂时记下偏移位置,待修改成功后修改库
                else if(pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP) // 定值区号支持gdd_size为1或者2
                {
                    if( (dp->store_gs_wrt[i].gdd_size == 0x01)
                     || (dp->store_gs_wrt[i].gdd_size == 0x02) )
                    {
                        ;
                    }
                    else
                    {
                        dp->gs_wrt_err |= 0x04;                          // 实际值参数不对不可写
                        error_gin_index = i;
                        break;
                    }
                }
                else
                {
                    if(dp->store_gs_wrt[i].gdd_size != pIec103->gs_data_103[k].size)
                    {
                        dp->gs_wrt_err |= 0x04;                          // 实际值参数不对不可写
                        error_gin_index = i;
                        break;
                    }
                }
            }
            else
            {
                dp->gs_wrt_err |= 0x08;                          // 实际值参数不对不可写
                error_gin_index = i;
                break;
            }
        }
        
        if(dp->store_gs_wrt[i].gdd_type==0x02) // 成组8位串
            len = (dp->store_gs_wrt[i].gdd_size+7)/8*dp->store_gs_wrt[i].gdd_num;
        else
            len = dp->store_gs_wrt[i].gdd_size*dp->store_gs_wrt[i].gdd_num;
        if(len>31)
        {
            dp->gs_wrt_err |= 0x10;                          // 数据长度太大属性不可写
            error_gin_index = i;
            break;
        }
        
        for(j=0;j<len;j++) 
            dp->store_gs_wrt[i].gid[j] = asdu->data[index++];

        if (0 == dp->is_uapc_debug)
        {
            if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
             || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
             || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI)
             || ( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP)
                &&(gin_h == 1)) )
            {
                if( (   (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
                     || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER)
                     || (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI))
                 && ((pIec103->sys_to_app.p_settinggrps->group[pIec103->gs_group_info[gin_l].group_index].multi_set&SETGROUP_REMOTE_MODIFY)==0))
                {
                    dp->gs_wrt_err |= 0x4000;                       // 后台不可修的定值组
                    error_gin_index = i;
                    break;
                }
                
                // 远控投入有信号连接并且输入为0时不允许远方切区、远方修改定值、远方投退软压板
                if(pIec103->p_remote_control_input != (Uint8 *)null_value)
                {
                    getInVarVal((void *)pIec103->p_remote_control_input);
                    if (*pIec103->p_remote_control_input == 0)
                    {
                        dp->gs_wrt_err |= 0x20;
                        PRINT_ERR_IEC103("remote_control_input is 0");
                        error_gin_index = i;
                        break;
                    }
                }
            }
            
            // 定值区号组,且远方切区允许标识为0则置错误标识
            // 远方切换定值区允许为0时不允许切换运行定值区，可以切换编辑定值区号
            if (pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP)
            {
                if ( (0 == pIec103->remote_control_setno)
                  && (gin_h == 1) )
                {
                    dp->gs_wrt_err |= 0x20;
                    PRINT_ERR_IEC103("remote_control_setno is 0");
                    error_gin_index = i;
                    break;
                }
            }
            // 软压板组,且远方修改软压板允许标识为0则置错误标识
            else if (pIec103->gs_group_info[gin_l].type == GSDT_ENABLE_VBI)
            {
                if (0 == pIec103->remote_control_vlink)
                {
                    PRINT_ERR_IEC103("remote_control_vlink is 0");
                    dp->gs_wrt_err |= 0x20;
                    error_gin_index = i;
                    break;
                }
            }
            // 不是软压板组则是其他定值组，检测是否允许修改定值,若不允许远方修改,则置错误标识
            else if( (pIec103->gs_group_info[gin_l].type == GSDT_SETTING)
                 || (pIec103->gs_group_info[gin_l].type == GSDT_PARAMETER))
            {
//                // 如果是广州规约，所有客户端均不允许修改运行区定值。
//                if((dp->special_103_type & PT103_GD) && (dp->edit_set_section==pIec103->sys_to_app.p_settinggrps->current_section) )
//                {
//                    PRINT_ERR_IEC103("forbid guangdong_103 client modifying run_setings");
//                    dp->gs_wrt_err |= 0x20;
//                    error_gin_index = i;
//                    break;
//                }
                
                if (0 == pIec103->remote_modify_set)
                {
                    PRINT_ERR_IEC103("remote_modify_set is 0");
                    dp->gs_wrt_err |= 0x20;
                    error_gin_index = i;
                    break;
                }
            }

            // 远方切区控制不允许被修改
            if (gin == pIec103->remote_control_setno_gin)
            {
                dp->gs_wrt_err |= 0x80;
                error_gin_index = i;
                break;
            }
            // 远方压板控制不允许被修改
            else if (gin == pIec103->remote_control_vlink_gin)
            {
                dp->gs_wrt_err |= 0x80;
                error_gin_index = i;
                break;
            }
            // 远方修改定值不允许被修改
            else if (gin == pIec103->remote_modify_set_gin)
            {
                dp->gs_wrt_err |= 0x80;
                error_gin_index = i;
                break;
            }
            // 若修改的定值为定值区号则判该区号是否允许被修改
            else if (gin == pIec103->setting_setno_gin)
            {
                if (    (0 == pIec103->remote_control_setno)
                     || (0 == pIec103->remote_modify_set))
                {
                    dp->gs_wrt_err |= 0x80;
                    error_gin_index = i;
                    break;
                }
            }
        }

        for(k=start;k<end;k++) 
        {
            // 只读属性不可写（DEBUG例外）
            if(pIec103->gs_data_103[k].gin != dp->store_gs_wrt[i].gin) continue;
            if( (pIec103->gs_data_103[k].kod==13) && (dp->is_uapc_debug==0) ) 
            {
                dp->gs_wrt_err |= 0x400;
                error_gin_index = i;
                break;
            }
        }
    }

    // 遥控方式修改软压板：数据都是软压板组，遥控点数据类型均为(9,1,1)；且inf=250时，认为远方带值遥控，本地带值回校。目前PCS仅支持单点遥控
    if( dp->gs_wrt_err==0 )
    {
        // 判断是否均为911数据类型软压板。注：下面说的修改定值分支、遥控软压板分支指5737行 if( dp->gs_wrt_err==0 ){}
        // 如果inf=248、249时有不是的，则认为此时一定是修改定值方式修改软压板，后续走修改定值分支；
        // 否则可能是911单点遥控、单点修改定值、多点遥控、多点修改定值
        // inf=249时，911单点遥控、单点修改定值后续走遥控软压板分支，911多点遥控、多点修改定值后续走修改定值分支
        // 如果inf=250、251时有不是的（ngd不为0，此时一定是遥控方式），则认为出错
        // inf=250时，911单点遥控后续走遥控软压板分支，911单点修改定值、多点遥控、多点修改定值后续走修改定值分支
        if(tele_virtual_flag)
        {
            for(i=0;i<ngd;i++)
            {
                gin = dp->store_gs_wrt[i].gin;
                // 判断是否有不在软压板组
                if( (pIec103->gs_group_info[LSB(gin)].type != GSDT_ENABLE_VBI)
                 || (dp->store_gs_wrt[i].gdd_type!=0x09)
                 || (dp->store_gs_wrt[i].gdd_size!=0x01)
                 || (dp->store_gs_wrt[i].gdd_num!=0x01) )
                {
                    if( (inf==250)||(inf==251) )
                    {
                        dp->gs_wrt_err |= 0x2000;
                        error_gin_index = i;
                        break;
                    }
                    else
                    {
                        tele_virtual_flag = 0;
                    }
                }
            }
        }
        
        // 如果是多点遥控、多点修改定值方式修改软压板，则认为是修改定值方式，后续走修改定值分支
        // 因为后续程序限制单点遥控，则必须加入本判断。如果以后PCS支持多点遥控，本判断就不需要，即多点911修改软压板后续也走遥控分支
        if( tele_virtual_flag&&(ngd>1) )
        {
            tele_virtual_flag = 0;
        }
    }

    if( dp->gs_wrt_err==0 )
    {
        for(i=0;i<ngd;i++) 
        {
            gin = dp->store_gs_wrt[i].gin;
            if(dp->store_gs_wrt[i].gdd_type==0x02) // 成组8位串
                len = (dp->store_gs_wrt[i].gdd_size+7)/8*dp->store_gs_wrt[i].gdd_num;
            else
                len = dp->store_gs_wrt[i].gdd_size*dp->store_gs_wrt[i].gdd_num;
            
            gin_l = LSB(gin);
            gin_h = MSB(gin);
            
            if( (pIec103->gs_group_info[gin_l].type == GSDT_TELECTRL)
             || (pIec103->gs_group_info[gin_l].type == GSDT_TELEREGULATE)
             || (pIec103->gs_group_info[gin_l].type == GSDT_TEST_OP)
             || tele_virtual_flag )      // inf=249时，911单点遥控、单点修改定值方式修改软压板才走遥控程序，inf=250时，911单点遥控方式修改软压板才走遥控程序
            {
                if( (pIec103->gs_group_info[gin_l].type == GSDT_TELECTRL)
                  || tele_virtual_flag )
                    p_tele_check = &(dp->telectrl_check);
                else if(pIec103->gs_group_info[gin_l].type == GSDT_TEST_OP)
                    p_tele_check = &(dp->telectrl_zpg_check);
                else
                    p_tele_check = &(dp->teleregulate_check);
                
                if( ( (p_tele_check->in_progress==0) && ((inf==248)||(inf==249)) )
                 || ( (p_tele_check->in_progress==1) && ((inf==250)||(inf==251)) )  )
                {
                    if(inf==248) dp->gs_wrt_err |= 0x100;
                    else if(inf==249) inf_index = 0;
                    else inf_index = 1; 
                    
                    if(dp->gs_wrt_err==0)
                    {
                        switch(dp->store_gs_wrt[i].gdd_type) 
                        {
                            case 0x09:                              // 双点信息
                            case 206:                               // 控制命令
                                p_tele_check->recv_gid[inf_index].c_value = dp->store_gs_wrt[i].gid[0];
                                break;
                            case 0x03:                              // 无符号整数
                                local_value = 0;
                                for(j=0;j<len;j++)
                                    local_value |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                                p_tele_check->recv_gid[inf_index].f_value = local_value;
                                break;
                            case 0x04:                              // 有符号整数
                                local_value = 0;
                                for (j = 0; j < len; j++)
                                {
                                    local_value |= dp->store_gs_wrt[i].gid[j] << (j * 8);
                                }

                                // 符号扩展
                                if ((len > 0) && (0 != (dp->store_gs_wrt[i].gid[len - 1] & 0x80)))
                                {
                                    for (; j < sizeof(local_value); j++)
                                    {
                                        local_value |= 0xff << (j * 8);
                                    }
                                }
                                p_tele_check->recv_gid[inf_index].f_value = local_value;
                                break;
                            case 0x06:                              // 浮点数
                                break;
                            case 0x07:                              // R32.23短实数
                                union_4byte_value.i = 0;
                                for(j=0;j<len;j++)
                                    union_4byte_value.i |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                                p_tele_check->recv_gid[inf_index].f_value = union_4byte_value.f;
                                break;
                            default:
                                break;
                        } 
                        p_tele_check->write_type[inf_index] = dp->store_gs_wrt[i].gdd_type;
//                      p_tele_check->write_gin[inf_index] = gin;
                        p_tele_check->write_node[inf_index] = dp->node_addr;
                        if(dp->special_103_type & (PT103_ZJ | PT103_HD))
                            p_tele_check->write_addr[inf_index] = 1;
                        else
                            p_tele_check->write_addr[inf_index] = dp->addr;
                        p_tele_check->write_num[inf_index]++;
                        
                        // 911单点遥控、单点修改定值方式修改软压板
                        if(tele_virtual_flag)
                        {
                            sum_index = 0;
                            for(j=1;j<pIec103->gs_group_info[gin_l].group_index;j++)
                            {
                                sum_index += pIec103->p_setting_content_num[j];
                            }
                            
                            m = 0;
                            for(j=0;j<pIec103->p_setting_content_num[pIec103->gs_group_info[gin_l].group_index];j++)
                            {
                                if (pIec103->p_setting_ctrl_value[sum_index+j] == 0) continue;
                                
                                if (pIec103->p_setting_gin_value[sum_index+j] == gin) 
                                {
                                    m = j;
                                    break;
                                }
                            }
                            
                            //加上判断，解决遥控不存在的条目、修改不存在的定值组时会修改到该组第一个条目的问题
                            if(j==pIec103->p_setting_content_num[pIec103->gs_group_info[gin_l].group_index])
                            {
                                dp->gs_wrt_err |= 0x40000;
                                break;
                            }
                            
                            dp->set_write_str[dp->set_write_num].set_write_group =  pIec103->gs_group_info[gin_l].group_index;
                            dp->set_write_str[dp->set_write_num].set_write_index =  m;
                            if(pIec103->sys_to_app.p_settinggrps->group[dp->set_write_str[dp->set_write_num].set_write_group].section_num > 1)
                            {
                                if(dp->edit_set_section==31)
                                    dp->set_write_str[dp->set_write_num].set_write_section =  pIec103->multiset_group_max_value;
                                else
                                    dp->set_write_str[dp->set_write_num].set_write_section =  dp->edit_set_section;
                            }
                            else 
                                dp->set_write_str[dp->set_write_num].set_write_section =  1;
                            p_signal_desc = pIec103->setting_description[sum_index+m]; // sum_index+m = pIec103->gs_data_attr[gin].index
                            if(p_signal_desc==NULL) return -1;
                            dp->set_write_str[dp->set_write_num].set_write_info = *p_signal_desc;  // 获取某个定值整个描述信息
                            
                            dp->set_write_str[dp->set_write_num].set_write_value.type = p_signal_desc->type;
                            dp->set_write_str[dp->set_write_num].string_gsdata_index = 0; // 暂时赋为无效值
                            dp->set_write_str[dp->set_write_num].string_gsdata_size = 0; // 暂时赋为无效值
                            
                            dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = dp->store_gs_wrt[i].gid[0] - 1;// 双命令
                            if((inf==249)&&((dp->set_write_num+1)<GS_WRITE_NUM_MAX)) dp->set_write_num++; // 防止一个软压板写两次
                        }
                        // 找到遥控、遥调gin号在引用表里的索引
                        else
                        {
                            p_tele_check->write_index[inf_index] = pIec103->gs_data_attr[gin].index;
                        }
                    }
                }
                else 
                    dp->gs_wrt_err |= 0x200;
                    
                tele_flag = 1;
            }
            else if(pIec103->gs_group_info[gin_l].type == GSDT_EXPORT)
            {
                switch(dp->store_gs_wrt[i].gdd_type) 
                {
                    case 0x03:                              // 无符号整数
                        local_value = 0;
                        for(j=0;j<len;j++)
                            local_value |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                        pIec103->export_index = pIec103->gs_data_attr[gin].index;
                        pIec103->export_control_value = local_value;
                        break;
                    default:
                        break;
                } 

                pIec103->export_flag = 1;
                dp->extended_output_write_num = 0;
                dp->write_set_section_flag = 0;
                dp->set_write_num = 0;   // 避免出现和定值可能出现冲突
            }
            else if(pIec103->gs_group_info[gin_l].type == GSDT_EXTENDED_OUTPUT)
            {
                switch(dp->store_gs_wrt[i].gdd_type) 
                {
                    case 0x03:                              // 无符号整数
                        local_value = 0;
                        for(j=0;j<len;j++)
                            local_value |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                        dp->set_write_str[dp->extended_output_write_num].set_write_index =  pIec103->gs_data_attr[gin].index;
                        dp->set_write_str[dp->extended_output_write_num].set_write_value.value.f_value = (Uint32)local_value;
                        if((dp->extended_output_write_num+1)<GS_WRITE_NUM_MAX) dp->extended_output_write_num++;
                        break;
                    default:
                        break;
                }
                
                pIec103->export_flag = 0;
                dp->write_set_section_flag = 0;
                dp->set_write_num = 0;   // 避免出现和定值可能出现冲突
            }
            else if(pIec103->gs_group_info[gin_l].type == GSDT_SETTING_GROUP)
            {
                local_value = 0;
                for(j=0;j<len;j++)
                    local_value |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                dp->write_set_section_value = local_value;
                dp->write_set_section_flag = 1;
                dp->write_set_section_gin_h = gin_h;
                
                // 运行和编辑定值区号不允许超范围；广州规约最大区已经作为31区在线区应用，不允许修改
                if(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)
                {
                    if((dp->write_set_section_value >= pIec103->multiset_group_max_value) || (dp->write_set_section_value==0))
                    {
                        if(dp->write_set_section_value!=31) 
                        {
                            dp->gs_wrt_err |= 0x8000;
                            dp->write_set_section_flag = 0;
                        }
                    }
                }
                else if((dp->write_set_section_value > pIec103->multiset_group_max_value) || (dp->write_set_section_value==0))
                {
                    dp->gs_wrt_err |= 0x8000;
                    dp->write_set_section_flag = 0;
                }
                
                pIec103->export_flag = 0;            // 避免冲突
                dp->extended_output_write_num = 0;
            }
            else
            {
                sum_index = 0;
                for(j=1;j<pIec103->gs_group_info[gin_l].group_index;j++)
                {
                    sum_index += pIec103->p_setting_content_num[j];
                }
                
                m = 0;
                for(j=0;j<pIec103->p_setting_content_num[pIec103->gs_group_info[gin_l].group_index];j++)
                {
                    if (pIec103->p_setting_ctrl_value[sum_index+j] == 0) continue;
                    if (pIec103->p_setting_gin_value[sum_index+j] == gin) 
                    {
                        m = j;
                        break;
                    }
                }
                
                //加上判断，解决遥控不存在的条目、修改不存在的定值组时会修改到该组第一个条目的问题
                if(j==pIec103->p_setting_content_num[pIec103->gs_group_info[gin_l].group_index])
                {
                    dp->gs_wrt_err |= 0x40000;
                    break;
                }
                
                dp->set_write_str[dp->set_write_num].set_write_group =  pIec103->gs_group_info[gin_l].group_index;
                dp->set_write_str[dp->set_write_num].set_write_index =  m;
                if(pIec103->sys_to_app.p_settinggrps->group[dp->set_write_str[dp->set_write_num].set_write_group].section_num > 1)
                {
                    if(dp->edit_set_section==31)
                        dp->set_write_str[dp->set_write_num].set_write_section =  pIec103->multiset_group_max_value;
                    else
                        dp->set_write_str[dp->set_write_num].set_write_section =  dp->edit_set_section;
                }
                else 
                    dp->set_write_str[dp->set_write_num].set_write_section =  1;
                p_signal_desc = pIec103->setting_description[sum_index+m]; // sum_index+m = pIec103->gs_data_attr[gin].index
                if(p_signal_desc==NULL) return -1;
                dp->set_write_str[dp->set_write_num].set_write_info = *p_signal_desc;  // 获取某个定值整个描述信息

                if(dp->edit_set_section==31)
                    p_local_double_value = getSpecificSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,pIec103->multiset_group_max_value,sum_index+m,pIec103->p_set_buf[sum_index+m]);
                else
                    p_local_double_value = getSpecificSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,dp->edit_set_section,sum_index+m,pIec103->p_set_buf[sum_index+m]);
                if((p_signal_desc->list_num > 0) && ((int)(*p_local_double_value) < p_signal_desc->list_num))
                {
                    p_list_item = getDeviceSettingList(p_signal_desc->list_no);
                    //if(p_list_item!=NULL) // 消除cgel not used告警
                    //    p_char_value = p_list_item[(int)(*p_local_double_value)].str_list_value[pIec103->language_type];
                    //else
                    //    p_char_value = (char *)p_local_double_value;
                }
                else
                {
                    //p_char_value = (char *)p_local_double_value; // 消除cgel not used告警
                }

                dp->set_write_str[dp->set_write_num].set_write_value.type = p_signal_desc->type;
                dp->set_write_str[dp->set_write_num].string_gsdata_index = 0; // 暂时赋为无效值
                dp->set_write_str[dp->set_write_num].string_gsdata_size = 0; // 暂时赋为无效值
                
                switch(dp->store_gs_wrt[i].gdd_type) 
                {
                    case 0x01:                              // ASCII
                        if (p_signal_desc->type == NET_ADDR_TYPE)  //网络地址，将字符型转为整型
                        {
                            dp->store_gs_wrt[i].gid[len] = '\0';
                            if(sscanf((char *)(dp->store_gs_wrt[i].gid),"%u.%u.%u.%u",&net_type_val[3],&net_type_val[2],&net_type_val[1],&net_type_val[0])==4)
                            {
                                local_value = 0;
                                for (j=0;j<4;j++)  //判断ip地址的各段在指定的范围内
                                {
                                    if(((net_type_val[j]>=0)&&(net_type_val[j]<=255))==0)
                                        break;
                                    local_value <<= 8;
                                    local_value |= (net_type_val[3-j]&0xff);
                                }
                                if(j!=4)
                                {
                                    dp->gs_wrt_err |= 0x20000;
                                    PRINT_ERR_IEC103("wrong ip:%s",dp->store_gs_wrt[i].gid);
                                    break;
                                }
                                dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = (Uint32)local_value;
                            }
                            else
                            {
                                dp->gs_wrt_err |= 0x20000;
                                PRINT_ERR_IEC103("wrong ip:%s",dp->store_gs_wrt[i].gid);
                                break;
                            }
                        }
                        else
                        {
                            for(j=0;j<len;j++)
                                dp->set_write_str[dp->set_write_num].set_write_value.value.s_value[j] 
                            = dp->store_gs_wrt[i].gid[j];  
                            dp->set_write_str[dp->set_write_num].set_write_value.value.s_value[j] = '\0';
                            dp->set_write_str[dp->set_write_num].string_gsdata_index = dp->store_gs_wrt[i].string_gsdata_index;
                            dp->set_write_str[dp->set_write_num].string_gsdata_size = dp->store_gs_wrt[i].gdd_size;     
                        }                       
                        if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                        break;
                    case 0x02:                              // BSI8
                        local_value = 0;
                        for(j=0;j<len;j++)
                            local_value |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                        
                        if(strchr(p_signal_desc->format,'b'))   // 若为只处理部分低bit的定值,原来的高bit需要保留
                        {
                            tmp_value = *p_local_double_value;
                            and_value = (Uint32)pow(2,getFormatbValue(p_signal_desc))-1;
                            dp->set_write_str[dp->set_write_num].set_write_value.value.f_value 
                               = (tmp_value&(~and_value)) | ((local_value&and_value));
                        }
                        else
                            dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = (Uint32)local_value;
                        if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                        break;
                    case 0x03:                              // 无符号整数
                    case 0x04:                              // 有符号整数
                        local_value = 0;
                        for(j=0;j<len;j++)
                            local_value |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                        // 有符号数 需要符号扩展
                        if(dp->store_gs_wrt[i].gdd_type==4)
                        {
                            local_value <<= (4-len)*8;
                            local_value >>= (4-len)*8;
                        }
                        
                        if(p_signal_desc->type == INT32_LIST_TYPE)
                        {
                            if(p_list_item==NULL)
                            {
                                dp->gs_wrt_err |= 0x800;
                                error_gin_index = i;
                                PRINT_ERR_IEC103("p_list_item==NULL, index = %ld",i);
                                break;
                            }
                            for(j=0;j<p_signal_desc->list_num;j++)
                            {
                                sscanf(p_list_item[j].str_list_value[pIec103->language_type],"%d",&set_int_value);
                                if(set_int_value == local_value) break;
                            }
                            
                            // 找到了列表中有的数据
                            if(j<p_signal_desc->list_num)
                            {
                                dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = j;
                                if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                            }
                            else
                            {
                                dp->gs_wrt_err |= 0x800;
                                error_gin_index = i;
                            }
                        }
                        else if( (p_signal_desc->type == STRING_LIST_TYPE)
                              || (p_signal_desc->type == BIT_LIST_TYPE) )
                        {
                            for(j=0;j<p_signal_desc->list_num;j++)
                                if(j == local_value) break;
                            
                            // 找到了列表中有的数据
                            if(j<p_signal_desc->list_num)
                            {
                                dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = j;
                                if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                            }
                            else
                            {
                                dp->gs_wrt_err |= 0x800;
                                error_gin_index = i;
                            }
                        }
                        else
                        {
                            if(dp->store_gs_wrt[i].gdd_type==0x03)
                                dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = (Uint32)local_value;
                            else
                                dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = local_value;
                            if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                        }
                        break;
                    case 0x07:                              // R32.23短实数
                        union_4byte_value.i = 0;
                        for(j=0;j<len;j++)
                            union_4byte_value.i |= dp->store_gs_wrt[i].gid[j]<<(j*8);
                        local_float_value = union_4byte_value.f;
                
                        if(p_signal_desc->type == FLOAT_LIST_TYPE)
                        {
                            if(p_list_item==NULL)
                            {
                                dp->gs_wrt_err |= 0x1000;
                                error_gin_index = i;
                                PRINT_ERR_IEC103("p_list_item==NULL, index = %ld",i);
                                break;
                            }
                            
                            for(j=0;j<p_signal_desc->list_num;j++)
                            {
                                sscanf(p_list_item[j].str_list_value[pIec103->language_type],"%f",&set_float_value);
                                if(set_float_value == local_float_value) break;
                            }
                            
                            // 找到了列表中有的数据
                            if(j<p_signal_desc->list_num)
                            {
                                dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = j;
                                if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                            }
                            else
                            {
                                dp->gs_wrt_err |= 0x1000;
                                error_gin_index = i;
                            } 
                        }
                        else
                        {
                            dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = (double)local_float_value;
                            if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                        }
                        break;
                    case 0x09:                              // 双点信息
                        dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = dp->store_gs_wrt[i].gid[0] - 1;
                        if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                        break;
                    case 0x0a:                              // 单点信息
                        dp->set_write_str[dp->set_write_num].set_write_value.value.f_value = dp->store_gs_wrt[i].gid[0]&0x01;
                        if((dp->set_write_num+1)<GS_WRITE_NUM_MAX) dp->set_write_num++;
                        break;
                    default:
                        break;
                }
                
                pIec103->export_flag = 0;            // 避免冲突
                dp->extended_output_write_num = 0;
            }
        }
        
        // 定值区号和定值不得同时写入
        if(dp->write_set_section_flag&&(dp->set_write_num!=0))
        {
            dp->write_set_section_flag = 0;
            dp->set_write_num = 0;
            dp->gs_wrt_err |= 0x10000;
        }
    }
    
    switch(inf) 
    {
        case 248:                                           // 写单个条目的值
            if(dp->gs_wrt_err) 
            {
                PRINT_ERR_IEC103("248 dp->gs_wrt_err=0x%lX",dp->gs_wrt_err);
                illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                dp->set_write_num = 0;
                dp->extended_output_write_num = 0;
                dp->modify_set_ing = 0;
            }
            else
            {
                if(dp->set_write_num || dp->extended_output_write_num)
                    dp->modify_set_ing = 1;               // 需修改定值
            }
            break;
        case 249:                                           // 带确认的写条目
            if(dp->gs_wrt_err)
                PRINT_ERR_IEC103("249 dp->gs_wrt_err=0x%lX",dp->gs_wrt_err);
            // 遥控、遥调（含911单点遥控、单点修改定值方式修改软压板）
            if( tele_flag )
            {
                if( (dp->telectrl_check.write_num[0]&&(dp->telectrl_check.in_progress==0))
                 || (dp->teleregulate_check.write_num[0]&&(dp->teleregulate_check.in_progress==0)) 
                 || (dp->telectrl_zpg_check.write_num[0]&&(dp->telectrl_zpg_check.in_progress==0)) )
                {
                    if(dp->telectrl_check.write_num[0]&&(dp->telectrl_check.in_progress==0))
                        p_tele_check = &(dp->telectrl_check);
                    else if(dp->telectrl_zpg_check.write_num[0]&&(dp->telectrl_zpg_check.in_progress==0))
                        p_tele_check = &(dp->telectrl_zpg_check);
                    else
                        p_tele_check = &(dp->teleregulate_check);
                    
                    // 遥控、遥调每次只支持写一个
                    if( ( (p_tele_check==&(dp->telectrl_check)) && (p_tele_check->write_type[0]==206) && ((p_tele_check->recv_gid[0].c_value&0xc0)!=0x80) ) 
                     || (p_tele_check->write_num[0]>1) 
                     || dp->gs_wrt_err )
                    {
                        illValToGsBuf(dp,dp->store_gs_wrt[0].gin,rii,inf,0);
                        //清空遥控数据结构，避免出错后，遥控选择一直无法成功
                        //出错原因可能是本次recv_gid[0].c_value异常，但是write_num[0]已经为1，此时没有置遥控超时，以后再次选择导致write_num[0]为2
                        //对于遥控执行250，可由超时判断，则不需清除数据结构
                        dp->telectrl_check.write_num[0] = 0;
                        dp->telectrl_check.write_num[1] = 0;
                        dp->telectrl_check.in_progress = 0;
                        PRINT_ERR_IEC103("249 error");
                    }
                    else
                    {
                        p_tele_check->overtime_cnt = TELECTRL_OVERTIME_NUM;  // 在遥控选择阶段超时计数器开始计数
                        p_tele_check->in_progress = 1;

                        // 911单点遥控、单点修改定值方式修改软压板，直接准备成功帧，不需要走后面的程序
                        if(tele_virtual_flag)
                        {
                            asdu->cot = 44;                                  // COT
                            app_length =  index+sizeof(ASDU10_A);
                            buf_size = 0;
                            memcpy(temp_buf+buf_size,asdu,app_length);
                            buf_size += app_length;
                            
                            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                            
                            //结束inf=249；不再执行后面的程序
                            break;
                        }
                        
                        if ((p_tele_check==&(dp->telectrl_check)) && ( pIec103->telectrl_wave_trigger_index==p_tele_check->write_index[0] ))
                        {
                            asdu->cot = 44;                                  // COT
                            app_length =  index+sizeof(ASDU10_A);
                            memcpy(temp_buf,asdu,app_length);
                            buf_size += app_length;
                            
                            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                        }
                        else
                        {
                            // 遥控选择通知DSP
                            if(p_tele_check==&(dp->telectrl_check))
                            {
//                              local_index = LSB(p_tele_check->write_gin[0])-pIec103->group103_telectrl_start;
//                              local_index = local_index*254 + MSB(p_tele_check->write_gin[0])-1;
                                if( p_tele_check->write_type[0]==206 )
                                {
                                    local_int8_value = p_tele_check->recv_gid[0].c_value&0x07;
                                    if(local_int8_value==1)      // 选择同期工作方式
                                        local_cmd = CHECK_SYNC<<4;
                                    else if(local_int8_value==2) // 选择检无压工作方式
                                        local_cmd = CHECK_NOVOLT<<4;
                                    else if(local_int8_value==3) // 选择不检工作方式
                                        local_cmd = CHECK_NONE<<4;
                                    else if(local_int8_value==4) // 选择合环工作方式
                                        local_cmd = CHECK_LOOP<<4;
                                    else
                                        local_cmd = CHECK_NONE<<4;
                                    local_cmd |= (p_tele_check->recv_gid[0].c_value>>3)&0x03; // 双命令
                                }
                                else
                                {
                                    local_cmd = CHECK_AUTO<<4;	// 选择一般遥控工作方式
                                    local_cmd |= p_tele_check->recv_gid[0].c_value&0x03; // 双命令
                                }
                            }
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                            {
                                local_cmd = CHECK_LINE<<4;	// 选择一般遥控工作方式
                                local_cmd |= p_tele_check->recv_gid[0].c_value&0x03; // 双命令
                            }
                            else
                            {
//                              local_index = LSB(p_tele_check->write_gin[0])-pIec103->group103_teleregulate_start;
//                              local_index = local_index*254 + MSB(p_tele_check->write_gin[0])-1;
                                local_cmd = 0x04;     // 定档
                            }
                            local_index = p_tele_check->write_index[0];
                            if(p_tele_check==&(dp->telectrl_check))
                                comm2logic.link_addr = (Uint32)(dp->p_telectrl_logic2comm+local_index);
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                                comm2logic.link_addr = (Uint32)(dp->p_telectrl_zpg_logic2comm+local_index);
                            else
                                comm2logic.link_addr = (Uint32)(dp->p_teleregulate_logic2comm+local_index);
                            comm2logic.console_id = p_tele_check->write_node[0];
                            comm2logic.comm_id = IEC103_COMM_ID;
                            comm2logic.type = SELECT;
                            comm2logic.cmd = local_cmd;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = p_tele_check->recv_gid[0].f_value;
                            if(p_tele_check==&(dp->telectrl_check))
                                sendDigitalOrder(&comm2logic);
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                                sendDigitalOrder(&comm2logic);
                            else
                                sendAnalogOrder(&comm2logic);
                            
                            // 准备遥控反校帧
                            // 准备成功帧
                            asdu->cot = 44;                                  // COT
                            app_length = index+sizeof(ASDU10_A);
                            
                            memcpy(p_tele_check->apply_data_ok,asdu,app_length);
                            p_tele_check->apply_data_ok_length = app_length;
                            
                            // 准备失败帧
                            teleCheckErrorReady(dp,p_tele_check,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                        }
                    }
                }
                else
                    illValToGsBuf(dp,dp->store_gs_wrt[0].gin,rii,inf,0);
            }
            else
            {
                if(dp->gs_wrt_err) 
                {
                    illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                    dp->set_write_num = 0;
                    dp->extended_output_write_num = 0;
                    dp->modify_set_ing = 0;
                }
                else
                {
                    // 定值或出口传动反校
                    asdu->cot = 44;                                  // COT
                    app_length = index+sizeof(ASDU10_A);
                    
                    buf_size = 0;
                    memcpy(temp_buf+buf_size,asdu,app_length);
                    buf_size += app_length;
                    
                    addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                
                    if(dp->set_write_num || dp->extended_output_write_num)
                        dp->modify_set_ing = 1;
                }
            }
            break;
        case 250:                                           // 带执行的写条目
            if(dp->gs_wrt_err)
                PRINT_ERR_IEC103("250 dp->gs_wrt_err=0x%lX",dp->gs_wrt_err);
            if(dp->gs_wrt_err) 
            {                            // 写定值非法
                illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                break;
            }
            if(dp->overtime_gs_wrt) 
            {                       // 写定值超时
                illValToGsBuf(dp,0x0000,rii,inf,1);
                break;
            }

            // 整定所有下发定值
            error_flag = 0;
            
            // 遥控、遥调（tele_flag如果真，则ngd一定不为0。如果有修改软压板则一定是911单点遥控方式，911单点修改定值方式不走该分支）
            if( tele_flag )
            {
                if( (dp->telectrl_check.write_num[1]&&(dp->telectrl_check.in_progress==1))
                 || (dp->teleregulate_check.write_num[1]&&(dp->teleregulate_check.in_progress==1)) 
                 || (dp->telectrl_zpg_check.write_num[1]&&(dp->telectrl_zpg_check.in_progress==1)) )
                {
                    if(dp->telectrl_check.write_num[1]&&(dp->telectrl_check.in_progress==1))
                        p_tele_check = &(dp->telectrl_check);
                    else if(dp->telectrl_zpg_check.write_num[1]&&(dp->telectrl_zpg_check.in_progress==1))
                        p_tele_check = &(dp->telectrl_zpg_check);
                    else
                        p_tele_check = &(dp->teleregulate_check);
                
                    // 249与250下发内容必须一致,且数据内容为遥控执行,否则报错
                    if( (p_tele_check->write_num[1]!=p_tele_check->write_num[0])
                     || (p_tele_check->write_type[1]!=p_tele_check->write_type[0])
                     || (p_tele_check->write_index[1]!=p_tele_check->write_index[0])
                     || (p_tele_check->write_node[1]!=p_tele_check->write_node[0])
                     || (p_tele_check->write_addr[1]!=p_tele_check->write_addr[0])
//                      || ((p_tele_check==&(dp->telectrl_check))&&(p_tele_check->recv_gid[1].c_value!=p_tele_check->recv_gid[0].c_value))
//                      || ((p_tele_check==&(dp->telectrl_zpg_check))&&(p_tele_check->recv_gid[1].c_value!=p_tele_check->recv_gid[0].c_value))
//                      || ((p_tele_check==&(dp->teleregulate_check))&&(p_tele_check->recv_gid[1].f_value!=p_tele_check->recv_gid[0].f_value)) 
                     )
                    {
                        illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                        PRINT_ERR_IEC103("250 error");
                    }
                    else
                    {
                        // 遥控软压板，直接由cpu写定值，并准备回复成功帧，不需要走后面的程序
                        if(tele_virtual_flag)
                        {
                            // 实际上dp->set_write_num=1
                            for(i=0;i<dp->set_write_num;i++)
                            {
                                set_modified = 1;
                                p_local_setting_value = setDeviceSettingValue(dp->set_write_str[i].set_write_group,dp->set_write_str[i].set_write_section
                                                                             ,dp->set_write_str[i].set_write_index,&(dp->set_write_str[i].set_write_value));
                                
                                if(p_local_setting_value == NULL)
                                {
                                    PRINT_ERR_IEC103("write setting setDeviceSettingValue error");
                                    error_flag |= 0x01;
                                    break;
                                }
                                
                                if(dp->set_write_str[i].set_write_value.value.f_value != p_local_setting_value->value.f_value)
                                {
                                    PRINT_ERR_IEC103("virtual link type not equal");
                                    error_flag |= 0x01;
                                    break;
                                }
                            }
                            
                            if(set_modified)
                            {
                                if(error_flag)
                                    // 取消整定,不再判断saveSettingValue返回值
                                    saveSettingValue(0);
                                else
                                    // 确认整定
                                    if(saveSettingValue(1)<0) error_flag |= 0x01;
                            }
                            
                            // 如果远方inf=250时不带值（一般是修改定值方式），则装置直接回成功或者失败，否则带值回校（一般是遥控方式）
                            if(ngd==0) //该分支不会运行
                            {
                                if(error_flag)
                                    asdu10Cot4x(dp,0,rii,250,41,0,0);    // 修改定值失败
                                else
                                {
                                    asdu10Cot4x(dp,0,rii,250,40,0,0);    // 修改定值成功（含911单点修改定值方式修改软压板）
                                }
                            }
                            else
                            {
                                if(error_flag)
                                {
                                    // 遥控软压板失败,准备失败帧
                                    teleCheckErrorReady(dp,p_tele_check,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                                    buf_size = 0;
                                    memcpy(temp_buf,dp->telectrl_check.apply_data_err,dp->telectrl_check.apply_data_err_length);
                                    buf_size += dp->telectrl_check.apply_data_err_length;
                                    
                                }
                                else
                                {
                                    // 遥控软压板成功（含911单点遥控方式修改软压板）
                                    asdu->cot = 40;                                  // COT
                                    app_length =  index+sizeof(ASDU10_A);
                                    buf_size = 0;
                                    memcpy(temp_buf+buf_size,asdu,app_length);
                                    buf_size += app_length;
                                }
                                addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                            }
                            // 清空遥控数据结构体，结束inf=250；不再执行后面的程序
                            memset(&(dp->telectrl_check),0,sizeof(TELE_CHECK_STR));
                            break;
                        }
                        
                        if ((p_tele_check==&(dp->telectrl_check)) && ( pIec103->telectrl_wave_trigger_index==p_tele_check->write_index[1] ))
                        {
                            p_tele_check->in_progress = 0;
                            p_tele_check->write_num[0] = 0;
                            p_tele_check->write_num[1] = 0;

                            asdu->cot = 40;                                  // COT
                            app_length =  index+sizeof(ASDU10_A);
                            memcpy(temp_buf,asdu,app_length);
                            buf_size += app_length;
                            
                            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                            
                            // 远方触发录波
                            pIec103->telectrl_wave_trigger = 1;
                            writeOutVarVal(&(pIec103->telectrl_wave_trigger));

                            lv_elapse_time.tv_sec  = 0;
                            lv_elapse_time.tv_nsec = 200000000;
                            nanosleep(&lv_elapse_time, NULL);

                            pIec103->telectrl_wave_trigger = 0;
                            writeOutVarVal(&(pIec103->telectrl_wave_trigger));
                        }
                        else
                        {
                            // 遥控、遥调执行通知DSP
                            if(p_tele_check==&(dp->telectrl_check))
                            {
//                              local_index = LSB(p_tele_check->write_gin[1])-pIec103->group103_telectrl_start;
//                              local_index = local_index*254 + MSB(p_tele_check->write_gin[1])-1;
                                if( p_tele_check->write_type[0]==206 )
                                {
                                    local_int8_value = p_tele_check->recv_gid[1].c_value&0x07;
                                    if(local_int8_value==1)      // 选择同期工作方式
                                        local_cmd = CHECK_SYNC<<4;
                                    else if(local_int8_value==2) // 选择检无压工作方式
                                        local_cmd = CHECK_NOVOLT<<4;
                                    else if(local_int8_value==3) // 选择不检工作方式
                                        local_cmd = CHECK_NONE<<4;
                                    else if(local_int8_value==4) // 选择合环工作方式
                                        local_cmd = CHECK_LOOP<<4;
                                    else
                                        local_cmd = CHECK_NONE<<4;
                                    local_cmd |= (p_tele_check->recv_gid[1].c_value>>3)&0x03; // 双命令
                                }
                                else
                                {
                                    local_cmd = CHECK_AUTO<<4;
                                    local_cmd |= p_tele_check->recv_gid[1].c_value;  // 双命令
                                }
                            }
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                            {
                                local_cmd = CHECK_LINE<<4;	// 选择一般遥控工作方式
                                local_cmd |= p_tele_check->recv_gid[0].c_value&0x03; // 双命令
                            }
                            else
                            {
//                              local_index = LSB(p_tele_check->write_gin[1])-pIec103->group103_teleregulate_start;
//                              local_index = local_index*254 + MSB(p_tele_check->write_gin[1])-1;
                                local_cmd = 0x04;     // 定档
                            }
                            local_index = p_tele_check->write_index[1];
                            if(p_tele_check==&(dp->telectrl_check))
                                comm2logic.link_addr = (Uint32)(dp->p_telectrl_logic2comm+local_index);
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                                comm2logic.link_addr = (Uint32)(dp->p_telectrl_zpg_logic2comm+local_index);
                            else
                                comm2logic.link_addr = (Uint32)(dp->p_teleregulate_logic2comm+local_index);
                            comm2logic.console_id = p_tele_check->write_node[1];
                            comm2logic.comm_id = IEC103_COMM_ID;
                            comm2logic.type = OPERATE;
                            comm2logic.cmd = local_cmd;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = p_tele_check->recv_gid[1].f_value;
                            if(p_tele_check==&(dp->telectrl_check))
                                sendDigitalOrder(&comm2logic);
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                                sendDigitalOrder(&comm2logic);
                            else
                                sendAnalogOrder(&comm2logic);

                            // 准备成功帧
                            asdu->cot = 40;
                            app_length = index+sizeof(ASDU10_A);
                            
                            memcpy(p_tele_check->apply_data_ok,asdu,app_length);
                            p_tele_check->apply_data_ok_length = app_length;
                            
                            // 准备失败帧
                            teleCheckErrorReady(dp,p_tele_check,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                            // 在线程中等待DSP给出执行结果
                        }
                    }
                }
                else
                    illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                    
                break;
            }
            if(pIec103->export_flag)
            {
                if(pIec103->export_control_value==1)
                {
                    pIec103->export_to_dsp_value = pIec103->export_index;
                    pIec103->export_overtime_cnt = EXPORT_OVERTIME_NUM;
                }
                else
                    pIec103->export_to_dsp_value = 0xFFFF;

                writeOutVarVal(&pIec103->export_to_dsp_value);
                pIec103->export_flag = 0;
                    
                break;
            }
            
            if(dp->extended_output_write_num)
            {
                for (i = 0; i < dp->extended_output_write_num; i++)
                {
                    if((Uint32)dp->set_write_str[i].set_write_value.value.f_value)
                    {
                        pIec103->extern_cmd[dp->set_write_str[i].set_write_index] = 1;
                        writeOutVarVal(&(pIec103->extern_cmd[dp->set_write_str[i].set_write_index]));
                        lv_elapse_time.tv_sec  = 0;
                        lv_elapse_time.tv_nsec = 500000000;     // 2015-11-25 输出时间从200ms改为500ms
                        nanosleep(&lv_elapse_time, NULL);
                    }
                    
                    pIec103->extern_cmd[dp->set_write_str[i].set_write_index] = 0;
                    writeOutVarVal(&(pIec103->extern_cmd[dp->set_write_str[i].set_write_index]));
                }
                
                asdu10Cot4x(dp,0,rii,250,40,0,0);    // 扩展输出成功
                break;
            }
//            if(dp->write_set_section_flag)
//            {
//                dp->write_set_section_flag = 0;
//                if(setDeviceSectionNo(0,dp->write_set_section_value)<0)
//                {
//                    PRINT_ERR_IEC103("comm change set section no failed");
//                    error_flag |= 0x01;
////                    return -1;
//                }
//            }

            if(dp->write_set_section_flag)
            {
                dp->write_set_section_flag = 0;
               
                if(error_flag == 0)
                {
                    // 运行定值区
                    if(dp->write_set_section_gin_h==1)
                    {
                        // 广州在线修改定值
                        if((ethernet_protocol==ETHERNET_PROTOCOL_GD_103) && (dp->write_set_section_value==31) )
                        {
                            setcopy_error_flag = 0;
                            // 将在线定值区定值 拷贝 到 运行定值区
                            for(i=1; i<pIec103->sys_to_app.p_settinggrps->group_num; i++)
                            {
                                if(pIec103->sys_to_app.p_settinggrps->group[i].section_num <= 1) continue;
                                for(j=0; j<pIec103->sys_to_app.p_settinggrps->group[i].group_item_num; j++)
                                {
                                    p_set_value = getDeviceSettingValue(i,pIec103->sys_to_app.p_settinggrps->group[i].section_num,j);
                                    if(p_set_value != NULL)
                                    {
                                        p_set_value2 = setDeviceSettingValue(i,pIec103->sys_to_app.p_settinggrps->current_section,j,p_set_value);
                                        if(p_set_value2 == NULL)
                                        {
                                            setcopy_error_flag = 1;
                                            break;
                                        }
                                    }
                                }
                                if(setcopy_error_flag)
                                {
                                    error_flag |= 0x01;
                                    PRINT_ERR_IEC103("IEC103 copy setting failed");
                                    break;
                                }
                            }
                            if(setcopy_error_flag==0)
                                saveSettingValue(1);
                        }
                        else
                        {
                            if(setDeviceSectionNo(0,dp->write_set_section_value)<0)
                            {
                                PRINT_ERR_IEC103("comm change set section no failed");
                                error_flag |= 0x01;
//                                return -1;
                            }
                        }
                    }
                    // 编辑定值区
                    else
                    {
                        dp->edit_set_section = dp->write_set_section_value;
                        dp->edit_set_section_modified = 1;
                    }
                }
            }

            if(error_flag == 0)
            {            
                for (i = 0; i < dp->set_write_num; i++)
                {
                    set_modified = 1;
                    if(strcmp(dp->set_write_str[i].set_write_info.unit,mS_str)==0)
                        dp->set_write_str[i].set_write_value.value.f_value *= 1000.0;   // s转化为ms
                    
                    p_local_setting_value = setDeviceSettingValue(dp->set_write_str[i].set_write_group,dp->set_write_str[i].set_write_section
                                                                 ,dp->set_write_str[i].set_write_index,&(dp->set_write_str[i].set_write_value));
                    if(p_local_setting_value == NULL)
                    {
                        PRINT_ERR_IEC103("write setting setDeviceSettingValue error");
                        error_flag |= 0x01;
                        break;
                    }

                    if(dp->set_write_str[i].set_write_info.type == STRING_TYPE)
                    {
                        if(strcmp(dp->set_write_str[i].set_write_value.value.s_value, p_local_setting_value->value.s_value))
                        {
                            PRINT_ERR_IEC103("string type not equal");
                            error_flag |= 0x01;
                            break;
                        }
                    }
                    else
                    {
                        if(dp->set_write_str[i].set_write_value.value.f_value != p_local_setting_value->value.f_value)
                        {
                            PRINT_ERR_IEC103("other type not equal");
                            error_flag |= 0x01;
                            break;
                        }
                    }
                }
            
                if(set_modified)
                {
                    if(error_flag)
                        // 取消整定,不再判断saveSettingValue返回值
                        saveSettingValue(0);
                    else
                        // 确认整定
                        if(saveSettingValue(1)<0) error_flag |= 0x01;
                }
            }
            
            if(error_flag)
                asdu10Cot4x(dp,0,rii,250,41,0,0);    // 修改定值失败
            else
            {
                asdu10Cot4x(dp,0,rii,250,40,0,0);    // 修改定值成功（含911单点、多点修改定值方式修改软压板和其他混合修改软压板）
                for(i=0;i<dp->set_write_num;i++)
                {
                    // 若修改了有字符串类型,则修改定值成功后同时修改库中字符串的长度(size)
                    if( (dp->set_write_str[i].set_write_info.type == STRING_TYPE) 
                     && (dp->set_write_str[i].string_gsdata_index) )
                        pIec103->gs_data_103[dp->set_write_str[i].string_gsdata_index].size = dp->set_write_str[i].string_gsdata_size;
                }
            }
            
            // 911单点修改定值方式修改软压板时，249判断是遥控软压板方式，250判为修改定值方式。执行后需清除缓存，防止下一次249不成功
            memset(&(dp->telectrl_check),0,sizeof(TELE_CHECK_STR));
            break;
        case 251:                                           // 写条目终止
            if( tele_flag )
            {
                if( (dp->telectrl_check.write_num[1]&&(dp->telectrl_check.in_progress==1))
                 || (dp->teleregulate_check.write_num[1]&&(dp->teleregulate_check.in_progress==1)) 
                 || (dp->telectrl_zpg_check.write_num[1]&&(dp->telectrl_zpg_check.in_progress==1)) )
                {
                    if(dp->telectrl_check.write_num[1]&&(dp->telectrl_check.in_progress==1))
                        p_tele_check = &(dp->telectrl_check);
                    else if(dp->telectrl_zpg_check.write_num[1]&&(dp->telectrl_zpg_check.in_progress==1))
                        p_tele_check = &(dp->telectrl_zpg_check);
                    else
                        p_tele_check = &(dp->teleregulate_check);
                
                    // 249与251下发内容必须一致,且数据内容为遥控取消,否则报错
                    if( (p_tele_check->write_num[1]!=p_tele_check->write_num[0])
                     || (p_tele_check->write_type[1]!=p_tele_check->write_type[0])
                     || (p_tele_check->write_index[1]!=p_tele_check->write_index[0])
                     || (p_tele_check->write_node[1]!=p_tele_check->write_node[0])
                     || (p_tele_check->write_addr[1]!=p_tele_check->write_addr[0])
//                      || ((p_tele_check==&(dp->telectrl_check))&&(p_tele_check->recv_gid[1].c_value!=p_tele_check->recv_gid[0].c_value))
//                      || ((p_tele_check==&(dp->telectrl_zpg_check))&&(p_tele_check->recv_gid[1].c_value!=p_tele_check->recv_gid[0].c_value))
//                      || ((p_tele_check==&(dp->teleregulate_check))&&(p_tele_check->recv_gid[1].f_value!=p_tele_check->recv_gid[0].f_value)) 
                     )
                    {
                        illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                        PRINT_ERR_IEC103("251 error");
                    }
                    else
                    {
                        // 遥控软压板取消,直接回复成功帧，不需要走后面的程序
                        if(tele_virtual_flag)
                        {
                            if(ngd==0)
                            {
                                asdu10Cot4x(dp,0,rii,250,40,0,0);    // 修改定值软压板取消成功
                            }
                            else
                            {
                                // 遥控软压板取消成功
                                asdu->cot = 40;                                  // COT
                                app_length =  index+sizeof(ASDU10_A);
                                buf_size = 0;
                                memcpy(temp_buf+buf_size,asdu,app_length);
                                buf_size += app_length;
                                addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                            }
                            
                            // 清空遥控数据结构体，结束inf=251；不再执行后面的程序
                            memset(&(dp->telectrl_check),0,sizeof(TELE_CHECK_STR));
                            break;
                        }
                        
                        if ((p_tele_check==&(dp->telectrl_check)) && ( pIec103->telectrl_wave_trigger_index==p_tele_check->write_index[1] ))
                        {
                            p_tele_check->in_progress = 0;
                            p_tele_check->write_num[0] = 0;
                            p_tele_check->write_num[1] = 0;

                            asdu->cot = 40;                                  // COT
                            app_length =  index+sizeof(ASDU10_A);
                            memcpy(temp_buf,asdu,app_length);
                            buf_size += app_length;
                            
                            addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
                        }
                        else
                        {
                            if(p_tele_check==&(dp->telectrl_check))
                            {
//                              local_index = LSB(p_tele_check->write_gin[1])-pIec103->group103_telectrl_start;
//                              local_index = local_index*254 + MSB(p_tele_check->write_gin[1])-1;
                                if( p_tele_check->write_type[0]==206 )
                                {
                                    local_int8_value = p_tele_check->recv_gid[1].c_value&0x07;
                                    if(local_int8_value==1)      // 选择同期工作方式
                                        local_cmd = CHECK_SYNC<<4;
                                    else if(local_int8_value==2) // 选择检无压工作方式
                                        local_cmd = CHECK_NOVOLT<<4;
                                    else if(local_int8_value==3) // 选择不检工作方式
                                        local_cmd = CHECK_NONE<<4;
                                    else if(local_int8_value==4) // 选择合环工作方式
                                        local_cmd = CHECK_LOOP<<4;
                                    else
                                        local_cmd = CHECK_NONE<<4;
                                    local_cmd |= (p_tele_check->recv_gid[1].c_value>>3)&0x03; // 双命令
                                }
                                else
                                {
                                    local_cmd = CHECK_AUTO<<4;
                                    local_cmd |= p_tele_check->recv_gid[1].c_value;  // 双命令
                                }
                            }
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                            {
                                local_cmd = CHECK_LINE<<4;	// 选择一般遥控工作方式
                                local_cmd |= p_tele_check->recv_gid[0].c_value&0x03; // 双命令
                            }
                            else
                            {
//                              local_index = LSB(p_tele_check->write_gin[1])-pIec103->group103_teleregulate_start;
//                              local_index = local_index*254 + MSB(p_tele_check->write_gin[1])-1;
                                local_cmd = 0x04;     // 定档
                            }
                            local_index = p_tele_check->write_index[1];
                            if(p_tele_check==&(dp->telectrl_check))
                                comm2logic.link_addr = (Uint32)(dp->p_telectrl_logic2comm+local_index);
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                                comm2logic.link_addr = (Uint32)(dp->p_telectrl_zpg_logic2comm+local_index);
                            else
                                comm2logic.link_addr = (Uint32)(dp->p_teleregulate_logic2comm+local_index);
                            comm2logic.console_id = p_tele_check->write_node[0];
                            comm2logic.comm_id = IEC103_COMM_ID;
                            comm2logic.type = CANCEL;
                            comm2logic.cmd = local_cmd;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = p_tele_check->recv_gid[1].f_value;
                            if(p_tele_check==&(dp->telectrl_check))
                                sendDigitalOrder(&comm2logic);
                            else if(p_tele_check==&(dp->telectrl_zpg_check))
                                sendDigitalOrder(&comm2logic);
                            else
                                sendAnalogOrder(&comm2logic);

                            // 准备成功帧
                            asdu->cot = 40;
                            app_length = index+sizeof(ASDU10_A);
                            
                            memcpy(p_tele_check->apply_data_ok,asdu,app_length);
                            p_tele_check->apply_data_ok_length = app_length;
                            
                            // 准备失败帧
                            teleCheckErrorReady(dp,p_tele_check,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                            // 在线程中等待DSP给出取消结果
                        }
                    }
                }
                else
                    illValToGsBuf(dp,dp->store_gs_wrt[error_gin_index].gin,rii,inf,0);
                    
                break;
            }
            else
            {
                asdu10Cot4x(dp,0,rii,251,40,0,0);    // 成功应答
            }

            if(pIec103->export_flag)
            {
                pIec103->export_to_dsp_value = 0xFFFF;
                writeOutVarVal(&pIec103->export_to_dsp_value);
                
                pIec103->export_flag = 0;
                    
                break;
            }
            break;
        default:
            dp->modify_set_ing = 0;
            break;
    }
    
    if( (inf==250)||(inf==251) )
    {
        dp->set_write_num = 0;
        dp->extended_output_write_num = 0;
        dp->modify_set_ing = 0;
        dp->overtime_gs_wrt = 0;
        dp->write_set_section_flag = 0;
    }
    
    return 0;    
}


//************************************
// Method:    asdu64RemoteControl
// FullName:  asdu64RemoteControl
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: APP103 * dp
// Parameter: ASDU64 * asdu
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  HouXiandong      2011-10-25 23:00    增加ASDU64方式遥控，单点遥控，仅支持低压开关和软压板
//************************************
int asdu64RemoteControl(APP103 *dp,ASDU64 *asdu)
{
    char cmd=0,name[NAME_STRING_LEN],temp_buf[256],lv_char_buffer[NAME_STRING_LEN];
    Uint8 fun,inf,dcc,rii,dcs,se,local_cmd=0;//,qu // 消除cgel not used告警
    Uint32 err_flag=0;
    int i,swich_flag=0,VEBI_flag=0,index=0,grp_temp=0,inf_temp=0,section_temp=0;
    COMM2LOGIC comm2logic;
    struct timespec lv_elapse_time;
    ASDU64 local_asdu;
    SETTING * p_setting;
    SETTING const *lv_p_setting;
    VALUE* p_local_setting_value;
    VALUE  set_write_value;
    SEVEN_TIME local_current_time;
    ASDU1 local_asdu1;
    
    if(asdu->type != 0x40) err_flag |= 0x01;
    if((asdu->vsq&0x7f) != 0x01) err_flag |= 0x02;
    if(asdu->cot != 0x0c) err_flag |= 0x04;
    //    if(asdu->fun != 0x01) return;
    fun = asdu->fun;
    inf = asdu->inf;
    dcc = asdu->dcc;
    rii = asdu->rii;
    
    dcs = dcc & 0x03;       //  [1,2]
    //qu  = dcc & 0x3c;       //  [3,4,5,6] // 消除cgel not used告警
    se  = dcc & 0xc0;       //  [7,8]
    
    for(i=0;i<pIec103->telectrl_refer_table->num;i++)                               // 遥控开关
    {
        if(pIec103->p_telectrl_ctrl_value[i] == 0) continue;
        if((fun == pIec103->p_telectrl_fun_value[i]) && (inf == pIec103->p_telectrl_inf_value[i]) && (fun != 0) && (inf != 0))
        {
            index=i;
            swich_flag=1;
            break;
        }
    }
    if(!swich_flag)
    {
        for(i=0;i<pIec103->telectrl_virtual_link_refer_table->num;i++)              // 软压板
        {
            if(pIec103->p_telectrl_virtual_link_ctrl_value[i] == 0) continue;
            if((fun == pIec103->p_telectrl_virtual_link_fun_value[i]) && (inf == pIec103->p_telectrl_virtual_link_inf_value[i]) && (fun != 0) && (inf != 0))
            {
                index=i+pIec103->telectrl_refer_table->num;
                VEBI_flag=1;
                break;
            }
        }
    }
    if((VEBI_flag) && (pIec103->p_remote_control_input != (Uint8 *)null_value))     // 软压板遥控经过"远控投入"硬压板
    {
        getInVarVal((void *)pIec103->p_remote_control_input);
        if (*pIec103->p_remote_control_input == 0)
        {
            err_flag |= 0x08;
        }
    }
    if((0 == pIec103->remote_control_vlink) && (VEBI_flag))                         // “远方控制软压板”
    {
        err_flag |= 0x10;
    }
    if((pIec103->mon_block_state) && (dp->is_uapc_debug == 0))               // “监视方向闭锁”
    {
        err_flag |= 0x40000;
    }
    if((swich_flag||VEBI_flag) && (0 == err_flag))
    {
        // DCS处理
        switch(dcs)
        {
        case 1:
        case 2:
            local_cmd = dcs;
            break;
        default:
            err_flag |= 0x20;
            break;
        }
        // QU 暂不处理，未来可以扩展功能
        // S/E处理
        switch(se)
        {
        case 0x00:
            if(dp->asdu64_check.in_progress)
            {
                cmd = OPERATE;
                dp->asdu64_check.recv_gid[1].c_value = dcs;
                dp->asdu64_check.write_type[1] = 0x40;
                dp->asdu64_check.write_index[1] = index;
                dp->asdu64_check.write_node[1] = inf | (fun<<8);
                dp->asdu64_check.write_addr[1] = dp->addr;
                dp->asdu64_check.write_num[1] = 1;
                if(dp->asdu64_check.recv_gid[1].c_value   != dp->asdu64_check.recv_gid[0].c_value)      err_flag |= 0x0100;
                if(dp->asdu64_check.write_type[1] != dp->asdu64_check.write_type[0])    err_flag |= 0x0200;
                if(dp->asdu64_check.write_index[1]!= dp->asdu64_check.write_index[0])   err_flag |= 0x0400;
                if(dp->asdu64_check.write_node[1] != dp->asdu64_check.write_node[0])    err_flag |= 0x0800;
                if(dp->asdu64_check.write_addr[1] != dp->asdu64_check.write_addr[0])    err_flag |= 0x1000;
            }
            else
            {
                err_flag |= 0x2000;
            }
            break;
        case 0x80:
            cmd = SELECT;
            dp->asdu64_check.in_progress = 1;
            dp->asdu64_check.overtime_cnt = TELECTRL_OVERTIME_NUM;
            dp->asdu64_check.recv_gid[0].c_value = dcs;
            dp->asdu64_check.write_type[0] = 0x40;
            dp->asdu64_check.write_index[0] = index;
            dp->asdu64_check.write_node[0] = inf | (fun<<8);
            dp->asdu64_check.write_addr[0] = dp->addr;
            dp->asdu64_check.write_num[0] = 1;
            break;
        case 0xc0:
            if(dp->asdu64_check.in_progress)
            {
                cmd = CANCEL;
                dp->asdu64_check.recv_gid[1].c_value = dcs;
                dp->asdu64_check.write_type[1] = 0x40;
                dp->asdu64_check.write_index[1] = index;
                dp->asdu64_check.write_node[1] = inf | (fun<<8);
                dp->asdu64_check.write_addr[1] = dp->addr;
                dp->asdu64_check.write_num[1] = 1;
                if(dp->asdu64_check.recv_gid[1].c_value   != dp->asdu64_check.recv_gid[0].c_value)      err_flag |= 0x0100;
                if(dp->asdu64_check.write_type[1] != dp->asdu64_check.write_type[0])    err_flag |= 0x0200;
                if(dp->asdu64_check.write_index[1]!= dp->asdu64_check.write_index[0])   err_flag |= 0x0400;
                if(dp->asdu64_check.write_node[1] != dp->asdu64_check.write_node[0])    err_flag |= 0x0800;
                if(dp->asdu64_check.write_addr[1] != dp->asdu64_check.write_addr[0])    err_flag |= 0x1000;
            }
            else
            {
                err_flag |= 0x2000;
            }
            break;
        default:
            err_flag |= 0x40;
            break;
        }
    }
    else
    {
        err_flag |= 0x80;
    }
    memcpy(&local_asdu,asdu,sizeof(ASDU64));
    
    // 准备失败帧，失败时用ASDU1回复
    local_asdu1.type = 0x01;
    local_asdu1.vsq = IEC103_VSQ;
    local_asdu1.cot = 0x15;         // 命令的否定认可
    local_asdu1.com_addr = dp->addr;
    local_asdu1.fun = asdu->fun;
    local_asdu1.inf = asdu->inf;
    local_asdu1.dpi = dcc & 0x03;
    getCurrentSevenTime(&local_current_time);
    local_asdu1.f_time.ms_l = local_current_time.ms_l;
    local_asdu1.f_time.ms_h = local_current_time.ms_h;
    local_asdu1.f_time.minu = local_current_time.minu;
    local_asdu1.f_time.hour = local_current_time.hour;
    local_asdu1.sin = rii;
    
    if(err_flag)                                                        // 失败时用ASDU1回复
    {
        memcpy(temp_buf,&local_asdu1,sizeof(ASDU1));
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,sizeof(ASDU1));
        
        memset(&(dp->asdu64_check),0,sizeof(TELE_CHECK_STR));
        printf("IEC103:ASDU64 err_flag = 0x%lx\n",err_flag);
    }
    else
    {
        if(index == pIec103->telectrl_asdu64_wave_trigger_index)
        {
            memcpy(temp_buf,&local_asdu,sizeof(ASDU64));
            addL1ListBufWithCheck(dp,temp_buf,FUNSOE,sizeof(ASDU64));
            if(OPERATE == cmd)
            {
                // 远方触发录波
                pIec103->telectrl_wave_trigger = 1;
                writeOutVarVal(&(pIec103->telectrl_wave_trigger));
                
                lv_elapse_time.tv_sec  = 0;
                lv_elapse_time.tv_nsec = 200000000;
                nanosleep(&lv_elapse_time, NULL);
                
                pIec103->telectrl_wave_trigger = 0;
                writeOutVarVal(&(pIec103->telectrl_wave_trigger));
            }
        }
        else if(VEBI_flag)
        {
            if(OPERATE == cmd)
            {
                set_write_value.value.f_value = dp->asdu64_check.recv_gid[1].c_value-1;
                if(getSignalName(pIec103->telectrl_virtual_link_refer_table->item[index-pIec103->telectrl_refer_table->num],name)<0)
                {
                    printf("IEC103:ASDU64 getSignalName error\n");
                    err_flag |= 0x40000;
                }
                else
                {
                    p_setting = getSettingInfoByName(name);
                    if(p_setting != NULL)
                    {
                        grp_temp = p_setting->grp;
                        inf_temp = p_setting->inf;
                        section_temp = p_setting->section;
                        // 禁止远方修改“远方修改定值”软压板
                        snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.Iec103.remote_modify_set", mcpu_address);
                        lv_p_setting = getSettingInfoByName(lv_char_buffer);
                        if(lv_p_setting != NULL)
                        {
                            if((lv_p_setting->grp == grp_temp) && (lv_p_setting->inf == inf_temp))    err_flag |= 0x20000;
                        }
                        // 禁止远方修改“远方修改软压板”软压板
                        snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.Iec103.remote_control_goose", mcpu_address);
                        lv_p_setting = getSettingInfoByName(lv_char_buffer);
                        if(lv_p_setting != NULL)
                        {
                            if((lv_p_setting->grp == grp_temp) && (lv_p_setting->inf == inf_temp))    err_flag |= 0x20000;
                        }
                        // 禁止远方修改“远方修改定值区号”软压板
                        snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.Iec103.remote_control_setno", mcpu_address);
                        lv_p_setting = getSettingInfoByName(lv_char_buffer);
                        if(lv_p_setting != NULL)
                        {
                            if((lv_p_setting->grp == grp_temp) && (lv_p_setting->inf == inf_temp))    err_flag |= 0x20000;
                        }
                    }
                    else
                    {
                        printf("IEC103:ASDU64 getSettingInfoByName error\n");
                        err_flag |= 0x40000;
                    }
                }
                
                if(0 == err_flag)
                {
                    p_local_setting_value = setDeviceSettingValue(grp_temp,section_temp,inf_temp,&set_write_value);
                    if(p_local_setting_value == NULL)
                    {
                        printf("IEC103:ASDU64 write setting setDeviceSettingValue error\n");
                        err_flag |= 0x4000;
                    }
                    if(0 == err_flag)
                    {
                        if(set_write_value.value.f_value != p_local_setting_value->value.f_value)
                        {
                            printf("virtual link type not equal\n");
                            err_flag |= 0x8000;
                        }
                    }
                }
                if(err_flag)
                    saveSettingValue(0);                                // 取消整定,不再判断saveSettingValue返回值
                else
                    if(saveSettingValue(1)<0) err_flag |= 0x10000;      // 确认整定
            }
            if(err_flag)
            {
                memcpy(temp_buf,&local_asdu1,sizeof(ASDU1));
                addL1ListBufWithCheck(dp,temp_buf,FUNSOE,sizeof(ASDU1));
                printf("IEC103:ASDU64 err_flag = 0x%lx\n",err_flag);
            }
            else
            {
                memcpy(temp_buf,&local_asdu,sizeof(ASDU64));
                addL1ListBufWithCheck(dp,temp_buf,FUNSOE,sizeof(ASDU64));
            }
        }
        else
        {
            // 成功帧
            memcpy(dp->asdu64_check.apply_data_ok,&local_asdu,sizeof(ASDU64));
            dp->asdu64_check.apply_data_ok_length = sizeof(ASDU64);
            // 失败帧
            memcpy(dp->asdu64_check.apply_data_err,&local_asdu1,sizeof(ASDU1));
            dp->asdu64_check.apply_data_err_length = sizeof(ASDU1);
            // 通讯模块
            local_cmd |= CHECK_AUTO<<4;	// 选择一般遥控工作方式
            comm2logic.link_addr = (Uint32)(dp->p_asdu64_logic2comm+index);
            comm2logic.console_id = 0;      // 串口不支持设置为0，目前只有网口有
            comm2logic.comm_id = IEC103_COMM_ID;
            comm2logic.type = cmd;
            comm2logic.cmd = local_cmd;
            comm2logic.control_location = GWS_LOC;
            comm2logic.control_value = 0;   // 遥调设置为0，此处只考虑遥控
            sendDigitalOrder(&comm2logic);
        }
    }

    return 0;
}

//************************************
// Method:    asdu67RemoteControl
// FullName:  asdu67RemoteControl
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: APP103 * dp
// Parameter: ASDU67 * asdu
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  HouXiandong      2011-11-01 23:00    增加ASDU67方式遥控，单点遥控，仅支持低压接地试跳
//************************************
int asdu67RemoteControl(APP103 *dp,ASDU67 *asdu)
{
    Uint8 fun,inf,ccc,rii,ccs,se,local_cmd=0;//,qu  // 消除cgel not used告警
    int i,index=0,flag=0;
    Uint16 err_flag=0;
    COMM2LOGIC comm2logic;
    char cmd=0;
    char temp_buf[256];
    ASDU67 local_asdu;
    SEVEN_TIME local_current_time;
    ASDU1 local_asdu1;

    if(asdu->type != 0x43) err_flag |= 0x01;;
    if((asdu->vsq&0x7f) != 0x01) err_flag |= 0x02;;
    if(asdu->cot != 0x0c) err_flag |= 0x04;;
//    if(asdu->fun != 0x01) return;
    fun = asdu->fun;
    inf = asdu->inf;
    ccc = asdu->ccc;
    rii = asdu->rii;

    ccs = ccc & 0x07;       //  [1,2,3]
    //qu  = ccc & 0x38;       //  [4,5,6]  // 消除cgel not used告警
    se  = ccc & 0xc0;       //  [7,8]

    for(i=0;i<pIec103->test_op_zpg_refer_table->num;i++)
    {
        if(pIec103->p_test_op_zpg_ctrl_value[i] == 0) continue;
        if((fun == pIec103->p_test_op_zpg_fun_value[i]) && (inf == pIec103->p_test_op_zpg_inf_value[i]) && (fun != 0) && (inf != 0))
        {
            index=i;
            flag=1;
            break;
        }
    }
    if((pIec103->mon_block_state) && (dp->is_uapc_debug == 0)) // “监视方向闭锁”
    {
        err_flag |= 0x08;
    }
//  if(ccs != 0x01)                                                 // 只支持跳闸，合闸为自动重合
//  {
//       err_flag |=0x4000;
//  }                                                               // 放给DSP进行判断，这样可以保证和通用分类服务遥控在LCD看起来是一样的
    if((1 == flag) && (0 == err_flag))
    {
        // CCS 暂不处理
//      local_cmd = 0x01;                       // 强制置为跳闸，接地试跳只支持跳闸，合闸为1S后自动重合
//      ccs = 0x01;
        // QU 暂不处理，未来可以扩展功能
        // S/E处理
        local_cmd = 0x01;                                               // RCS9611A型和C型两者的处理不一致，为兼容，不再根据CCS值判断，直接强制置为跳闸，接地试跳只支持跳闸，合闸为1S后自动重合，带来的问题可能是后台遥合的情况也会试跳
        switch(se)
        {
        case 0x00:
            cmd = OPERATE;
            if(dp->asdu67_check.in_progress)
            {
                dp->asdu67_check.recv_gid[1].c_value = ccs;
                dp->asdu67_check.write_type[1] = 0x43;
                dp->asdu67_check.write_index[1] = index;
                dp->asdu67_check.write_node[1] = inf | (fun<<8);
                dp->asdu67_check.write_addr[1] = dp->addr;
                dp->asdu67_check.write_num[1] = 1;
                if(dp->asdu67_check.recv_gid[1].c_value   != dp->asdu67_check.recv_gid[0].c_value)      err_flag |= 0x0100;
                if(dp->asdu67_check.write_type[1] != dp->asdu67_check.write_type[0])    err_flag |= 0x0200;
                if(dp->asdu67_check.write_index[1]!= dp->asdu67_check.write_index[0])   err_flag |= 0x0400;
                if(dp->asdu67_check.write_node[1] != dp->asdu67_check.write_node[0])    err_flag |= 0x0800;
                if(dp->asdu67_check.write_addr[1] != dp->asdu67_check.write_addr[0])    err_flag |= 0x1000;
            }
            else
            {
                err_flag |= 0x2000;
            }
            break;
        case 0x80:
            cmd = SELECT;
            dp->asdu67_check.in_progress = 1;
            dp->asdu67_check.overtime_cnt = TELECTRL_OVERTIME_NUM;
            dp->asdu67_check.recv_gid[0].c_value = ccs;
            dp->asdu67_check.write_type[0] = 0x43;
            dp->asdu67_check.write_index[0] = index;
            dp->asdu67_check.write_node[0] = inf | (fun<<8);
            dp->asdu67_check.write_addr[0] = dp->addr;
            dp->asdu67_check.write_num[0] = 1;
            break;
        case 0xc0:
            cmd = CANCEL;
            if(dp->asdu67_check.in_progress)
            {
                dp->asdu67_check.recv_gid[1].c_value = ccs;
                dp->asdu67_check.write_type[1] = 0x43;
                dp->asdu67_check.write_index[1] = index;
                dp->asdu67_check.write_node[1] = inf | (fun<<8);
                dp->asdu67_check.write_addr[1] = dp->addr;
                dp->asdu67_check.write_num[1] = 1;
                if(dp->asdu67_check.recv_gid[1].c_value   != dp->asdu67_check.recv_gid[0].c_value)      err_flag |= 0x0100;
                if(dp->asdu67_check.write_type[1] != dp->asdu67_check.write_type[0])    err_flag |= 0x0200;
                if(dp->asdu67_check.write_index[1]!= dp->asdu67_check.write_index[0])   err_flag |= 0x0400;
                if(dp->asdu67_check.write_node[1] != dp->asdu67_check.write_node[0])    err_flag |= 0x0800;
                if(dp->asdu67_check.write_addr[1] != dp->asdu67_check.write_addr[0])    err_flag |= 0x1000;
            }
            else
            {
                err_flag |= 0x2000;
            }
            break;
        default:
            err_flag |= 0x40;
            break;
        }
    }
    else
    {
        err_flag |= 0x80;
    }
    memcpy(&local_asdu,asdu,sizeof(ASDU67));
    
    // 准备失败帧，失败时用ASDU1回复
    local_asdu1.type = 0x01;
    local_asdu1.vsq = IEC103_VSQ;
    local_asdu1.cot = 0x15;         // 命令的否定认可
    local_asdu1.com_addr = dp->addr;
    local_asdu1.fun = asdu->fun;
    local_asdu1.inf = asdu->inf;
    local_asdu1.dpi = 0x01;
    getCurrentSevenTime(&local_current_time);
    local_asdu1.f_time.ms_l = local_current_time.ms_l;
    local_asdu1.f_time.ms_h = local_current_time.ms_h;
    local_asdu1.f_time.minu = local_current_time.minu;
    local_asdu1.f_time.hour = local_current_time.hour;
    local_asdu1.sin = rii;
    
    if(err_flag)                                                        // 拒绝原因为21
    {
        memcpy(temp_buf,&local_asdu1,sizeof(ASDU1));
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,sizeof(ASDU1));
        
        memset(&(dp->asdu67_check),0,sizeof(TELE_CHECK_STR));
        printf("IEC103:ASDU67 err_flag = 0x%x\n",err_flag);
    }
    else
    {
        // 成功帧
        memcpy(dp->asdu67_check.apply_data_ok,&local_asdu,sizeof(ASDU67));
        dp->asdu67_check.apply_data_err_length = sizeof(ASDU67);
        // 错误帧
        memcpy(dp->asdu67_check.apply_data_err,&local_asdu1,sizeof(ASDU1));
        dp->asdu67_check.apply_data_ok_length = sizeof(ASDU1);
        // 通讯模块
        local_cmd |= CHECK_LINE<<4;	// 选择接地试跳工作方式
        comm2logic.link_addr = (Uint32)(dp->p_asdu67_logic2comm+index);
        comm2logic.console_id = 0;      // 串口不支持设置为0，目前只有网口有
        comm2logic.comm_id = IEC103_COMM_ID;
        comm2logic.type = cmd;
        comm2logic.cmd = local_cmd;
        comm2logic.control_location = GWS_LOC;
        comm2logic.control_value = 0;   // 遥调设置为0，此处只考虑遥控
        sendDigitalOrder(&comm2logic);
    }

    return 0;
}

//************************************
// Method:    asdu88Teleplus
// FullName:  asdu88Teleplus
// Access:    public 
// Returns:   int
// Qualifier:
// Parameter: APP103 * dp
// Parameter: ASDU88 * asdu
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  HouXiandong      2011-11-01 23:00    增加ASDU88方式遥脉上送
//************************************
int asdu88Teleplus(APP103 *dp,ASDU88 *asdu)
{
    if(pIec103->telepulse_valid_num == 0)   // 如果遥脉有效个数为0则直接返回
    {
        return 0;
    }
    
    int buf_size=0,i,j,frame_flag=0,fun_flag=0;
    ASDU88 local_asdu88;
    ASDU36_A local_asdu36_a;
    ASDU36_B local_asdu36_b;
    char temp_buf[256];
    DESCRIPTION *p_signal_desc;
    int local_int_value=0;
    IN_VALUE *p_in_value;
    Uint32 const *lv_p_data;
    Uint32 item_cnt=0,item_count=0;
    SEVEN_TIME local_current_time;
    ASDU1 local_asdu1;
    float local_float_value=0;
    double local_double_value;

//    if(asdu->vsq!=0x01) return -1;
//    if(asdu->cot!=0x02) return -1;
//    if(asdu->fun!=0x01) return -1;
//    if(asdu->inf!=0x00) return -1;

    // 电能量上送
    switch(asdu->qcc & 0x3f)
    {
    case 0x05:                              // 规约中规定是<5>是电能脉冲计量的总请求，由于现在使用的情况是大都直接上送所有值，默认不处理脉冲量请求通道
    default:
        if ((pIec103->mon_block_state) && (dp->is_uapc_debug == 0))       // “监视方向闭锁”
        {
            local_asdu1.type = 0x01;
            local_asdu1.vsq = IEC103_VSQ;
            local_asdu1.cot = 0x15;         // 命令的否定认可
            local_asdu1.com_addr = dp->addr;
            local_asdu1.fun = asdu->fun;
            local_asdu1.inf = asdu->inf;
            local_asdu1.dpi = 0x00;
            getCurrentSevenTime(&local_current_time);
            local_asdu1.f_time.ms_l = local_current_time.ms_l;
            local_asdu1.f_time.ms_h = local_current_time.ms_h;
            local_asdu1.f_time.minu = local_current_time.minu;
            local_asdu1.f_time.hour = local_current_time.hour;
            local_asdu1.sin = asdu->rii;

            buf_size = 0;
            memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
            buf_size += sizeof(ASDU1);
            addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
            return 0;
        }

        local_asdu88.type = 0x58;
        local_asdu88.vsq  = asdu->vsq;
        local_asdu88.cot  = asdu->cot;
        local_asdu88.com_addr = dp->addr;
        local_asdu88.fun  = asdu->fun;
        local_asdu88.inf  = asdu->inf;
        local_asdu88.qcc  = asdu->qcc;
        local_asdu88.rii  = asdu->rii;
        buf_size = 0;
        memcpy(temp_buf+buf_size,&local_asdu88,sizeof(ASDU88));
        buf_size += sizeof(ASDU88);
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);

        local_asdu36_a.type = 0x24;
        local_asdu36_a.vsq  = pIec103->telepulse_refer_table->num;
        local_asdu36_a.cot  = 0x02;
        local_asdu36_a.com_addr = dp->addr;

        buf_size = 0;
        frame_flag = 0;
        for (i=0;i<pIec103->telepulse_refer_table->num;i++)                  // 遍历看是否需要使用默认点号，此处的策略是只识别第一个有效条目的点号，不考虑其他情况
        {
            if(pIec103->p_telepulse_ctrl_value[i] == 0) continue;
            if(pIec103->p_telepulse_fun_value[i])
            {
                fun_flag = 1;
            } 
            else
            {
                fun_flag = 0;
            }
            break;
        }
        //memcpy(temp_buf+buf_size,&local_asdu36_a,sizeof(ASDU36_A));
        buf_size += sizeof(ASDU36_A);
        for(i=0;i<pIec103->telepulse_refer_table->num;i++)
        {
            if(pIec103->p_telepulse_ctrl_value[i]==0) continue;
            if(frame_flag == 0)                                 // 考虑分帧情况，fun和inf号要变化，但是使用每组的第一个
            {
                if(fun_flag)                                   // 此处有可能出现第一个（以有效条目为准）条目没有配置，但是后面的条目配置的情况，此情况不予考虑。应用人员应保证配置情况情况一致
                {
                    local_asdu36_a.fun  = pIec103->p_telepulse_fun_value[i];
                    local_asdu36_a.inf  = pIec103->p_telepulse_inf_value[i];
                } 
                else
                {
                    local_asdu36_a.fun  = (0x01+(item_count+6)/256) & 0xff;
                    local_asdu36_a.inf  = (0x06+item_count) & 0xff;
                }
                frame_flag = 1;
            }
            p_signal_desc = pIec103->telepulse_description[i];
            if(p_signal_desc==NULL) return -1;
            
            p_in_value = getInVarVal(pIec103->p_telepulse_value[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("p_telepulse_value getInVarVal NULL");
                return -1;
            }
            if(p_signal_desc->type == FLOAT_TYPE)
                local_float_value = p_in_value->f_value;
            else if(p_signal_desc->type == BITS_TYPE)
                local_int_value = ((Uint8)p_in_value->c_value)&0x01;
            else if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }
            else if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            else if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                    || strchr(p_signal_desc->format,'u')
                    || strchr(p_signal_desc->format,'x')
                    || strchr(p_signal_desc->format,'X')
                    || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            else 
                local_int_value = 0;

            if (p_signal_desc->type == FLOAT_TYPE)
            {
                local_double_value = local_float_value;
            } 
            else
            {
                local_double_value = local_int_value;
            }

            if (p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                local_double_value = local_double_value * p_signal_desc->config.d_float.norm / p_signal_desc->config.d_float.prm;
            }

            local_int_value = local_double_value;

            lv_p_data = (Uint32 const *)(&local_int_value);
            for(j=0;j<4;j++)
            {
                local_asdu36_b.cr[j] = ((*lv_p_data) >> (j * 8)) & 0xff;
            }
            local_asdu36_b.cp8 = 0x00;
            memcpy(temp_buf+buf_size,&local_asdu36_b,sizeof(ASDU36_B));
            buf_size += sizeof(ASDU36_B);
            item_cnt++;
            item_count++;
            if(item_cnt>=48)     // 串口支持上送(255-6-7-2)/5=48  
            {
                local_asdu36_a.vsq  = item_cnt;
                memcpy(temp_buf+0,&local_asdu36_a,sizeof(ASDU36_A));
                temp_buf[buf_size++] = asdu->rii;
                addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
                // 为下帧数据做准备
                item_cnt = 0;
                buf_size = sizeof(ASDU36_A);
                frame_flag = 0;
            }
        }
        if(item_cnt)
        {
            local_asdu36_a.vsq  = item_cnt;
            memcpy(temp_buf+0,&local_asdu36_a,sizeof(ASDU36_A));
            temp_buf[buf_size++] = asdu->rii;
            addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
        }
        break;
    }
    // 电能量命令
    switch(asdu->qcc & 0xC0)
    {
    case 0x00:                              // 无冻结或复位
    case 0x01:                              // 冻结不复位
    case 0x02:                              // 冻结带复位
    case 0x03:                              // 脉冲量复位
    default:
        break;
    }
    
    return 0;
}

// 通用分类数据写出错信息 ASDU10 with COT=41 to Generic service buffer
void illValToGsBuf(APP103 *dp,Uint16 gin,Uint8 rii,Uint8 inf,Uint8 type)
{
    char   write_err_inf[]={0x16,0x01,0x01,0x0b,0x01,0x0a,0x01};
//  char   *write_err_inf0[] ={"写定值非法","Setting Write Illegal","Setting    Write   Overtime"};
//  char   *write_err_inf1[] ={"写定值超时","Setting Write Overtime","Setting    Write   Overtime"};
//  char   *write_err_inf2[] ={"写定值出错","Setting Write Error","Setting    Write   Overtime"};
//  char   *write_err_inf3[] ={"写组别出错","Setting Group Write Error","Setting    Write   Overtime"};
    int buf_size=0;
    int str_length0=0,str_length1=0,str_length2=0,str_length3=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];
    
	//适应中英文描述字符
	str_length0 = strlen(write_err_inf0->desc[pIec103->language_type]);
	str_length1 = strlen(write_err_inf1->desc[pIec103->language_type]);
	str_length2 = strlen(write_err_inf2->desc[pIec103->language_type]);
	str_length3 = strlen(write_err_inf3->desc[pIec103->language_type]);

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 41;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = inf;
    local_asdu10_a.rii = rii;
    local_asdu10_a.ngd = 1;
    
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);

    local_asdu10_b.gin_l = LSB(gin);
    local_asdu10_b.gin_h = MSB(gin);
    local_asdu10_b.kod = 0;                                 // No kod specified
    local_asdu10_b.gdd_type = 0x17;
//    local_asdu10_b.gdd_size = 17;
    local_asdu10_b.gdd_num = 1;

//    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
//    buf_size += sizeof(ASDU10_B);

//    memcpy(temp_buf+buf_size,write_err_inf,7);
//    buf_size += 7;

    if(type==0)
    {
    	//根据出错信息类型调整长度
    	write_err_inf[5] = str_length0;
    	local_asdu10_b.gdd_size = str_length0+7;
    	
    	memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    	buf_size += sizeof(ASDU10_B);
    	memcpy(temp_buf+buf_size,write_err_inf,7);
    	buf_size += 7;
    	
        memcpy(temp_buf+buf_size,write_err_inf0->desc[pIec103->language_type], str_length0);
        buf_size +=  str_length0;
    }
    if(type==1)
    {
    	//根据出错信息类型调整长度
    	write_err_inf[5] = str_length1;
    	local_asdu10_b.gdd_size = str_length1+7;
    	
    	memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    	buf_size += sizeof(ASDU10_B);
    	memcpy(temp_buf+buf_size,write_err_inf,7);
    	buf_size += 7;
    	
        memcpy(temp_buf+buf_size,write_err_inf1->desc[pIec103->language_type], str_length1);
        buf_size +=  str_length1;
    }
    if(type==2)
    {
    	//根据出错信息类型调整长度
    	write_err_inf[5] = str_length2;
    	local_asdu10_b.gdd_size = str_length2+7;
    	
    	memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    	buf_size += sizeof(ASDU10_B);
    	memcpy(temp_buf+buf_size,write_err_inf,7);
    	buf_size += 7;
    	
        memcpy(temp_buf+buf_size,write_err_inf2->desc[pIec103->language_type], str_length2);
        buf_size +=  str_length2;
    }
    if(type==3)
    {
    	//根据出错信息类型调整长度
    	write_err_inf[5] = str_length3;
    	local_asdu10_b.gdd_size = str_length3+7;
    	
    	memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    	buf_size += sizeof(ASDU10_B);
    	memcpy(temp_buf+buf_size,write_err_inf,7);
    	buf_size += 7;
    	
        memcpy(temp_buf+buf_size,write_err_inf3->desc[pIec103->language_type], str_length3);
        buf_size +=  str_length3;
    }
    
    addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
    
    return;
}

// 遥控、遥调失败帧 ASDU10 with COT=41 to Generic service buffer
void teleCheckErrorReady(APP103 *dp,TELE_CHECK_STR *p_tele_check,Uint16 gin,Uint8 rii,Uint8 inf,Uint8 type)
{
    char   write_err_inf[]={0x16,0x01,0x01,0x0b,0x01,0x0a,0x01};
//  char  *write_err_inf4[] ={"写遥控出错","Telectrl Write Error"};
//  char  *write_err_inf5[] ={"写遥调出错","Telegulate Write Error"};
//  char  *write_err_inf6[] ={"写试跳出错","Zpg Write Error"};
    int buf_size=0;
    int str_length=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    LANGUAGE_NODE *lv_write_err_inf;

	//适应中英文描述字符
    if(p_tele_check==&(dp->telectrl_check))
        lv_write_err_inf = write_err_inf4;
    else if(p_tele_check==&(dp->teleregulate_check))
        lv_write_err_inf = write_err_inf5;
    else
        lv_write_err_inf = write_err_inf6;

	str_length = strlen(lv_write_err_inf->desc[pIec103->language_type]);
	write_err_inf[5] = str_length;

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 41;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = inf;
    local_asdu10_a.rii = rii;
    local_asdu10_a.ngd = 1;
    
    memcpy(p_tele_check->apply_data_err+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);

    local_asdu10_b.gin_l = LSB(gin);
    local_asdu10_b.gin_h = MSB(gin);
    local_asdu10_b.kod = 0;                                 // No kod specified
    local_asdu10_b.gdd_type = 0x17;
    local_asdu10_b.gdd_size = str_length+7;
    local_asdu10_b.gdd_num = 1;
    
    memcpy(p_tele_check->apply_data_err+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    buf_size += sizeof(ASDU10_B);

    memcpy(p_tele_check->apply_data_err+buf_size,write_err_inf,7);
    buf_size += 7;

    memcpy(p_tele_check->apply_data_err+buf_size,lv_write_err_inf->desc[pIec103->language_type],str_length);
    buf_size += str_length;

    p_tele_check->apply_data_err_length = buf_size;

    return;
}

// 每个有效客户端连接发送一份遥测报文
// 根据客户端类型不同，发送的报文可能不同，因此准备两个缓存(带品质描述的被测值和浮点型)
void sendTelmeter(Uint8 check_threshold)
{
    Uint32 i,j,item_cnt=0,ngd_count=0,local_count=0;
    int local_int_value=0;
    float local_float_value=0.0,telemeter_diff;
    double local_double_value;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    DESCRIPTION *p_signal_desc;
    Uint8 local_ov_bit,local_er_bit,send_value[8];
    int buf_size=0,buf_size2=0;
    IN_VALUE *p_in_value;
    char temp_buf[256],temp_buf2[256];
    Uint32 const *lv_p_data;

    if (pIec103->telemeter_valid_num == 0)
    {
        return;
    }
    
    buf_size = sizeof(ASDU10_A);
    buf_size2 = buf_size;
    
    for(i=0;i<pIec103->telemeter_refer_table->num;i++)
    {
        if (pIec103->p_telemeter_ctrl_value[i]==0) continue;
        
        item_cnt++;
        local_asdu10_b.gin_l = LSB(pIec103->p_telemeter_gin_value[i]);
        local_asdu10_b.gin_h = MSB(pIec103->p_telemeter_gin_value[i]);
        local_asdu10_b.kod = 0x01;
        
        local_asdu10_b.gdd_type = 12;   // 带品质描述的被测值
        local_asdu10_b.gdd_size = 0x02;
        local_asdu10_b.gdd_num = 0x01;
        memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
        buf_size += sizeof(ASDU10_B);
        
        local_asdu10_b.gdd_type = 7;   // R32.23
        local_asdu10_b.gdd_size = 0x04;
        local_asdu10_b.gdd_num = 0x01;
        memcpy(temp_buf2+buf_size2,&local_asdu10_b,sizeof(ASDU10_B));
        buf_size2 += sizeof(ASDU10_B);
        
        p_signal_desc = pIec103->telemeter_description[i];
        if(p_signal_desc==NULL) continue;

        p_in_value = getInVarVal(pIec103->p_telemeter_value[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("p_telemeter_value getInVarVal NULL");
            continue;
        }
        
        local_double_value = 0;
        
        if( (p_signal_desc->type == INT32_TYPE) 
         || (p_signal_desc->type == INT16_TYPE)
         || (p_signal_desc->type == INT8_TYPE) )
        {
            if(p_signal_desc->type == INT32_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint32)p_in_value->l_value;
                else
                    local_int_value = (int32)p_in_value->l_value;
            }
            if(p_signal_desc->type == INT16_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint16)p_in_value->i_value;
                else
                    local_int_value = (int16)p_in_value->i_value;
            }
            if(p_signal_desc->type == INT8_TYPE)
            {
                if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u')
                 || strchr(p_signal_desc->format,'x')
                 || strchr(p_signal_desc->format,'X')
                 || strchr(p_signal_desc->format,'o') )
                    local_int_value = (Uint8)p_in_value->c_value;
                else
                    local_int_value = (char)p_in_value->c_value;
            }
            
            local_double_value = local_int_value;

            // 遥测置数，NR1000平台浮点数已经转为定点，正常时CPU收到值为整型原始值。遥测置数送来的是浮点有名值
            if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[i] )
            {
                if(strchr(p_signal_desc->format,'f'))
                {
                    local_double_value = pIec103->p_test_telemeter_value[i];
                }
                else
                {
                    local_int_value = pIec103->p_test_telemeter_value[i];
                    local_double_value = local_int_value;
                }
            }
            else if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) // 非遥测置数,得到的是原始值，转换成有名值;
            {
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
        }
        else if(p_signal_desc->type == FLOAT_TYPE)
        {
            local_double_value = p_in_value->f_value;
            // 遥测置数
            if( *(pIec103->p_comm_test_enable) && pIec103->p_test_telemeter_valid[i] )
            {
                local_double_value = pIec103->p_test_telemeter_value[i];
            }
            else if(p_signal_desc->config.d_float.norm && p_signal_desc->config.d_float.prm) 
            {
                local_double_value = local_double_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            }
        }
        else
        {
            buf_size -= sizeof(ASDU10_B);
            buf_size2 -= sizeof(ASDU10_B);
            
            item_cnt--;
            local_count++;
            if(local_count<pIec103->telemeter_valid_num)
                continue;
        }
        
        local_float_value = local_double_value;
        local_ov_bit = 0;
        local_er_bit = 0;
        
        if( check_threshold )
        {
            telemeter_diff = fabs(local_float_value-pIec103->p_telemeter_value_old[i].f_value);
//            PRINT_ERR_IEC103("valid_index=%ld,total_index=%ld,cur=%f,old=%f,diff=%f,thred=%f"
//            ,item_cnt,value_index,local_float_value,pIec103->p_telemeter_value_old[value_index].f_value,telemeter_diff,pIec103->p_telemeter_threshold[value_index]);
            // 额定值可能用到变量，需刷新p_telemeter_threshold
            pIec103->p_telemeter_threshold[i] = p_signal_desc->config.d_float.norm;
            if ((pIec103->p_telemeter_threshold[i]>=(-0.001))&&(pIec103->p_telemeter_threshold[i]<=0.001))
            {
                pIec103->p_telemeter_threshold[i] = 1; // 如果norm为0，则默认按照1处理变化上送
            }
            // 未超过阈值,则不上送；
            if (telemeter_diff*100<=pIec103->telemeter_threshold*pIec103->p_telemeter_threshold[i])
            {
                buf_size -= sizeof(ASDU10_B);
                buf_size2 -= sizeof(ASDU10_B);
                
                item_cnt--;
                local_count++;
                if(local_count<pIec103->telemeter_valid_num)
                    continue;
            }
//          else
//          {
//              PRINT_ERR_IEC103("------valid_index=%ld,total_index=%ld,cur=%f,old=%f,diff=%f,thred=%f"
//                       ,item_cnt,value_index,local_float_value,pIec103->p_telemeter_value_old[value_index].f_value,telemeter_diff,pIec103->p_telemeter_threshold[value_index]);
//              pIec103->p_telemeter_value_old[i].f_value = local_float_value;
//          }
        }

        if(local_count<pIec103->telemeter_valid_num)
        {
            // 带品质描述的被测值类型缓存处理
            // 有名值，转化为AD值
            if (((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)>=(-0.001))
                && ((p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min)<=0.001))
            {
                local_int_value = 0;
                local_er_bit = 1;
            }
            else
            {
                // 注：经过《南瑞继保遥测通信规范》评审，规定应用人员在配置max和min时，按照规范中内容配置：
                // max对应码值为4095，min对应码值为0,2*min-max对应-4095，ov位按照x<2*min-max 和 x>max 判定
                if((local_double_value > p_signal_desc->config.d_float.max))
                {
                    local_double_value = p_signal_desc->config.d_float.max;
                    local_ov_bit = 1;
                }

                if(local_double_value < (2 * p_signal_desc->config.d_float.min - p_signal_desc->config.d_float.max))
                {
                    local_double_value = p_signal_desc->config.d_float.min;
                    local_ov_bit = 1;
                }
                
                local_double_value = (local_double_value-p_signal_desc->config.d_float.min)
                                    *4095/(p_signal_desc->config.d_float.max-p_signal_desc->config.d_float.min);
                local_int_value = local_double_value;
            }
            
            send_value[0] = (local_int_value<<3)&0xF8;
            send_value[1] = (local_int_value>>5)&0xFF;
            
            // 如果超过范围，则置溢出位bit0
            if(local_ov_bit==1)
            {
                send_value[0] |= 0x01;
            }
            
            // 如果最大值、最小值配为0，则置被测值无效位bit1
            if(local_er_bit==1)
            {
                send_value[0] |= 0x02;
            }
            
            memcpy(temp_buf+buf_size,send_value,2);
            buf_size += 2;
            
            // 浮点型缓存处理
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++)
            {
                send_value[j] = ((*lv_p_data) >> (j * 8)) & 0xff;//*((char*)(&local_float_value)+local_asdu10_b.gdd_size*local_asdu10_b.gdd_num-1-j);
            }
            memcpy(temp_buf2+buf_size2,send_value,4);
            buf_size2 += 4;
            
            local_count++;
            pIec103->p_telemeter_value_old[i].f_value = local_float_value;
        }
        
        if( (item_cnt>=16) || ((local_count>=pIec103->telemeter_valid_num)&&item_cnt) )     // UDP每帧发送数据最大16个
        {
            local_asdu10_a.type = 0x0a;
            local_asdu10_a.vsq = IEC103_VSQ;
            if(check_threshold==0)
                local_asdu10_a.cot = 2;
            else
                local_asdu10_a.cot = 1;
            
            local_asdu10_a.fun = 0xfe;
            local_asdu10_a.inf = 241;
            local_asdu10_a.rii = 0;
            
            local_asdu10_a.ngd = item_cnt;
            local_asdu10_a.ngd |= ngd_count;
            // 非尾帧
            if(local_count<pIec103->telemeter_valid_num)
                local_asdu10_a.ngd |= 0x80;    // 有后续帧
            ngd_count ^= 0x40;
            
            for (j=COMM_PORT_NUM-1;j<COMM_CONNECT_MAX;j++)
            {
                if ((app103[j].active) && ((pIec103->mon_block_state==0) || (app103[j].is_uapc_debug==1)))
                {
                    if (app103[j].special_103_type & (PT103_ZJ | PT103_HD))
                    {
                        local_asdu10_a.com_addr = 1;
                    }
                    else
                    {
                        local_asdu10_a.com_addr = app103[j].addr;
                    }
                    
                    if ((pIec103->telemeter_format == 0) && (app103[j].is_uapc_debug == 0))
                    {
                        memcpy(temp_buf+0,&local_asdu10_a,sizeof(ASDU10_A));
                        addL2ListBufWithCheck(&app103[j],temp_buf,buf_size);
                    }
                    else
                    {
                        memcpy(temp_buf2+0,&local_asdu10_a,sizeof(ASDU10_A));
                        addL2ListBufWithCheck(&app103[j],temp_buf2,buf_size2);
                    }
                }
            }
            
            // 为下帧数据做准备
            item_cnt = 0;
            buf_size = sizeof(ASDU10_A);
            buf_size2 = buf_size;
        }
    }
    
    return;
}

// 根据字符串型实际值获得小数位数，最多10位小数，如50.023可得到3位小数
Uint8 getDigitFromStrValue(char *str_value,char *p_n)
{
    char str_buf[16],*p_str;

    if(str_value==NULL) return 0;
    
    p_str = strchr(str_value,'.');
    if(p_str)
    {
        strcpy(str_buf,p_str+1);
        *p_n = strlen(str_buf);
        if(*p_n>10)
            *p_n = 10;
    }
    else
        return 0;
    
    return 1;
}

Uint8 chgEnumTypeTo103Type(DESCRIPTION *p_signal_desc)
{
    switch(p_signal_desc->type)
    {
        case BITS_TYPE:
            return 3;    // 无符号整数
        case INT8_TYPE:
        case INT16_TYPE:
        case INT32_TYPE:
            if(strchr(p_signal_desc->format,'f'))
                return 7;// R32.23
            else
            {
                if( strchr(p_signal_desc->format,'t')					// 扩展的显示格式(时间类型)
                 || strchr(p_signal_desc->format,'b')  					// 扩展的显示格式(纵联码类型)
                 || strchr(p_signal_desc->format,'c') )					// 扩展的显示格式(通道号类型)
                    return 1; // 字符串
                else if( strchr(p_signal_desc->format,'x') 
                 || strchr(p_signal_desc->format,'X') )
                // || strchr(p_signal_desc->format,'b') )
                    return 2; // 成组8位串
                else if( p_signal_desc->is_unsigned
                 || strchr(p_signal_desc->format,'u') 
                 || strchr(p_signal_desc->format,'o') )
                    return 3; // 无符号整数
                else
                    return 4; // 有符号整数
            }
        case FLOAT_TYPE:
            return 7;    // R32.23
        case STRING_TYPE:
            return 1;    // ASCII码
        case INT32_LIST_TYPE:
            return 4;    // 有符号整数
        case FLOAT_LIST_TYPE:
            return 7;    // R32.23
        case STRING_LIST_TYPE:
        case BIT_LIST_TYPE:
            return 3;    // 无符号整数
        case NET_ADDR_TYPE:
            return 1;    // ASCII码
        default:
            return 0;    // 无数据
    }
}

// 获得成组8位串的宽度
Uint8 getStr8Size(DESCRIPTION *p_signal_desc)
{
    char str_buf[32],*p_str;
    int str8_size=0,sscanf_ret;

    p_str = strchr(p_signal_desc->format,'-');
    if(p_str==NULL)
        p_str = strchr(p_signal_desc->format,'%');
    if(p_str==NULL)
    {
        PRINT_ERR_IEC103("var %s has no %%",p_signal_desc->name);
        return 0;
    }
    strcpy(str_buf,p_str+1);
    p_str = strchr(str_buf,'x');
    if(p_str) *p_str = '\0';
    p_str = strchr(str_buf,'X');
    if(p_str) *p_str = '\0';
    p_str = strchr(str_buf,'b');
    if(p_str) *p_str = '\0';

    sscanf_ret = sscanf(str_buf,"%d\n",&str8_size);
    if(sscanf_ret==0) 
        str8_size = 0;

    if(strchr(p_signal_desc->format,'x') || strchr(p_signal_desc->format,'X')) str8_size *= 4;

    return str8_size; // 成组8位串
}

Uint8 getEnumTypeSize(DESCRIPTION *p_signal_desc)
{
    Uint8 str8_size;
    
    switch(p_signal_desc->type)
    {
        case BITS_TYPE:
            return 1;    // 无符号整数 1字节
        case INT8_TYPE:
            if(strchr(p_signal_desc->format,'f'))
                return 4;// R32.23 4字节
            else
            {
                if( strchr(p_signal_desc->format,'x') 
                 || strchr(p_signal_desc->format,'X') 
                 || strchr(p_signal_desc->format,'b') )
                {
                    str8_size = getStr8Size(p_signal_desc);
                    if(str8_size==0)
                    {
                        if( (strchr(p_signal_desc->format,'x'))
                         || (strchr(p_signal_desc->format,'X')) )
                           return 8;
                        else 
                           return 1;
                    }
                    else
                        return str8_size;
                }
                else
                    return 1;// 有(无)符号整数 1字节
            }
        case INT16_TYPE:
            if(strchr(p_signal_desc->format,'f'))
                return 4;// R32.23 4字节
            else
            {
                if( strchr(p_signal_desc->format,'x') 
                 || strchr(p_signal_desc->format,'X') 
                 || strchr(p_signal_desc->format,'b') )
                {
                    str8_size = getStr8Size(p_signal_desc);
                    if(str8_size==0)
                    {
                        if( (strchr(p_signal_desc->format,'x'))
                         || (strchr(p_signal_desc->format,'X')) )
                           return 16;
                        else 
                           return 1;
                    }
                    else
                        return str8_size;
                }
                else
                    return 2;// 有(无)符号整数 2字节
            }
        case INT32_TYPE:
            if(strchr(p_signal_desc->format,'f'))
                return 4;// R32.23 4字节
            else
            {
                if( strchr(p_signal_desc->format,'x') 
                 || strchr(p_signal_desc->format,'X') 
                 || strchr(p_signal_desc->format,'b') )
                {
                    str8_size = getStr8Size(p_signal_desc);
                    if(str8_size==0)
                    {
                        if( (strchr(p_signal_desc->format,'x'))
                         || (strchr(p_signal_desc->format,'X')) )
                           return 32;
                        else 
                           return 1;
                    }
                    else
                        return str8_size;
                }
                else
                    return 4;// 有(无)符号整数 4字节
            }
        case FLOAT_TYPE:
            return 4;    // R32.23 4字节
        case STRING_TYPE:
                         // ASCII码 多字节(字符串长度由缺省值确定)
            return strlen(p_signal_desc->config.d_string.value);     // 若为字符串类型，则长度其后由实际值决定
        case INT32_LIST_TYPE:
            return 4;    // 有符号整数 4字节
        case FLOAT_LIST_TYPE:
            return 4;    // R32.23 4字节
        case STRING_LIST_TYPE:
        case BIT_LIST_TYPE:
            return 1;    // 无符号整数 1字节
        case NET_ADDR_TYPE:
            return 15;    // xxx.xxx.xxx.xxx
        default:
            return 0;    // 无数据
    }
}

// test ok 2007-09-26
int newApp103(Component *dp)
{
    int i,fifo_flag;
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        app103[i].port = i;
        
        if (i < COMM_PORT_NUM-1)
        {
            app103[i].l1_list_buf = createListBuf(PRIORITY,LIST_BUF_FRAME_NUM_MAX);
        } 
        else
        {
            app103[i].l1_list_buf = createListBuf(APPEND,LIST_BUF_FRAME_NUM_MAX);
        }
        if(app103[i].l1_list_buf==NULL)
        {
            PRINT_ERR_IEC103("createListBuf l1_list_buf error!");
            return -1;
        }
        pthread_mutex_init(&(app103[i].l1_mutex),NULL);

        app103[i].l2_list_buf = createListBuf(APPEND,LIST_BUF_FRAME_NUM_MAX);
        if(app103[i].l2_list_buf==NULL)
        {
            PRINT_ERR_IEC103("createListBuf l2_list_buf error!");
            return -1;
        }
        pthread_mutex_init(&(app103[i].l2_mutex),NULL);
        
        pthread_mutex_init(&(app103[i].msg_send_mutex),NULL);
    }

    // 创建链路层写给应用层的FIFO
    unlink(APP103_FIFO);
    umask(0);
    fifo_flag = mkfifo(APP103_FIFO,S_IFIFO|0x777);
    if(fifo_flag<0) 
        perror("IEC103 SYS: mkfifo UART_FIFO error!\n");
        

    return 0;
}

// test ok 2007-09-26
int initApp103(Component *dp)
{
    int i,j;
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        app103[i].p_sram_103_trip_addr = sram_103_trip_addr+i;
        app103[i].p_sram_103_selfsuperv_addr = sram_103_selfsuperv_addr+i;
        app103[i].p_sram_103_binchg_addr = sram_103_binchg_addr+i;
        app103[i].p_sram_103_ewd_addr = sram_103_ewd_addr+i;
        app103[i].p_sram_103_nof_addr = sram_103_nof_addr+i;
        app103[i].p_sram_103_run_addr = sram_103_run_addr+i;
        app103[i].last_wave_addr = 0x10000;
        app103[i].wave_buffer = NULL;
        for(j=0;j<FUN_MAX;j++)
        {
            app103[i].prio_pos[j].start = NULL;
            app103[i].prio_pos[j].end = NULL;
            app103[i].prio_pos[j].num = 0;
        }
    }

    // 同步清报告指针
    pIec103->event_rpt_cleared_old = *(pIec103->p_event_rpt_cleared);

    pIec103->app103_fifo_fd = open(APP103_FIFO,O_RDWR);
    if(pIec103->app103_fifo_fd < 0) perror("IEC103 SYS: open fifo failed\n");
        
    fdt_app.fd = pIec103->app103_fifo_fd;
    fdt_app.read = (void*)app103Process;
    fdt_app.arg = NULL;
//    fdt_app.last_active_time = time(0);
    fdt_app.rd_cursor = 0;
    fdt_app.active = ACTIVE_NOW;

//    if(pIec103->app103_fifo_fd>0)
//        addFdNode(pIec103->app103_fifo_fd,(void*)app103Process,NULL,ACTIVE_NOW);

    return 0;
}

int hasAsdu1(APP103 *app103)
{
    return app103->l1_list_buf->buf_num;
}

int hasAsdu2(APP103 *app103)
{
    return app103->l2_list_buf->buf_num;
}

int getAsdu1(APP103 *dp,char *asdu)
{
    int size=0;
    
    pthread_mutex_lock(&(dp->l1_mutex));
    
    // 本句必须放入互斥保护中，否则fd103任务和fd任务可能同时访问
    // (在应用收发程序放入到fd103后，由于checkMsgToSend在fd和fd103都可能调用)
    // 实际在不放入互斥保护时，2个任务同时判断buf_num为1，一个先执行后调用delListBuf，结果app103->l1_list_buf->head为NULL
    // 第2个任务再访问时出现HTM RELEASE
    if(dp->l1_list_buf->buf_num)
    {
        size = dp->l1_list_buf->head->size;
        
        // 考虑串口应用字符长度应小于等于255-2个
        if( (size > 253)
         && ((dp == &app103[RS485A]) || (dp == &app103[RS485B]) || (dp == &app103[RSDBG])))
        {
            size = -1;
        }
        else
        {
            memcpy(asdu,dp->l1_list_buf->head->data,size);
        }
        delListBuf(dp, dp->l1_list_buf);
    }
    pthread_mutex_unlock(&(dp->l1_mutex));

    return size;
}


int getAsdu2(APP103 *dp,char *asdu)
{
    int size=0;
    
    pthread_mutex_lock(&(dp->l2_mutex));
    if(dp->l2_list_buf->buf_num)
    {
        size = dp->l2_list_buf->head->size;
        
        // 考虑串口应用字符长度应小于等于255-2个
        if( (size > 253)
         && ((dp == &app103[RS485A]) || (dp == &app103[RS485B]) || (dp == &app103[RSDBG])))
        {
            size = -1;
        }
        else
        {
            memcpy(asdu,dp->l2_list_buf->head->data,size);
        }
        
        delListBuf(dp, dp->l2_list_buf);
    }
    pthread_mutex_unlock(&(dp->l2_mutex));

    return size;
}

int addL1ListBufWithCheck(APP103 *dp,char* buf,int prio,int size)
{
    if(dp->active)
    {
        pthread_mutex_lock(&(dp->l1_mutex));
        addListBuf(dp,dp->l1_list_buf,buf,prio,size);
        pthread_mutex_unlock(&(dp->l1_mutex));
    }
	checkMsgToSend();
    return 0;
}

int addL2ListBufWithCheck(APP103 *dp,char* buf,int size)
{
    if(dp->active)
    {
        pthread_mutex_lock(&(dp->l2_mutex));
        addListBuf(dp,dp->l2_list_buf,buf,0,size);
        pthread_mutex_unlock(&(dp->l2_mutex));
    }

    return 0;
}

int delL1ListBufbykey(APP103 *dp,int prio)
{
    if(dp->active)
    {
        pthread_mutex_lock(&(dp->l1_mutex));
        delNodebyKey(dp, dp->l1_list_buf,prio);
        pthread_mutex_unlock(&(dp->l1_mutex));
    }
    return 0;
}


int fillAndCheckUartFifo(APP103_RX_FIFO *app_rx_fifo,char* app_msg,int length,int port)
{    
    if(length>APP103_FIFO_DATA_LENGTH) 
    {
        PRINT_ERR_IEC103("app frame length=%d > APP103_FIFO_DATA_LENGTH(=%d)", length, APP103_FIFO_DATA_LENGTH);
        return -1;
    }
    
    app_rx_fifo->data.port = port;
    app_rx_fifo->data.start_flag = APP103_FIFO_START_FLAG;
    app_rx_fifo->data.data_length_low = length&0xff;
    app_rx_fifo->data.data_length_high = (length>>8)&0xff;
    memcpy(app_rx_fifo->data.app_buf,app_msg,length);
    if(length==APP103_FIFO_DATA_LENGTH)
        app_rx_fifo->data.reserved_end_flag = APP103_FIFO_END_FLAG;
    else
        app_rx_fifo->data.app_buf[length] = APP103_FIFO_END_FLAG;
    
    return 0;
}

void sendToAppFifo(char* buf,int length,int port)
{
    if(fillAndCheckUartFifo(&(pIec103->app_rx_fifo),buf,length,port)<0) return;

    if(pIec103->app103_fifo_fd > 0)
    {
        write(pIec103->app103_fifo_fd, pIec103->app_rx_fifo.buf, (length + 5));
    }
    else
    {
        PRINT_ERR_IEC103("app103_fifo_fd <= 0");
    }
    
//  write(pIec103->app103_fifo_fd, pIec103->app_rx_fifo.buf, sizeof(APP103_RX_FIFO));
    
    return;
}


// ----------------------------------------------------------------------------
//      仅DEBUG部分处理
// ----------------------------------------------------------------------------
void sendToFifoPrintCmd(APP103 *dp)
{
//    int remain_len,sended_len;
//    
//    if(dp->print_fifo_fd<0) return;   // 此时可能由于打印元件不存在,在Init阶段该描述符返回值<0
//    
//    fillAndCheckPrintFifo(&(dp->print_fifo_cmd));
//
//    remain_len = sizeof(PRINT_FIFO_CMD);
//    while(remain_len>0)
//    {
//        sended_len = write(dp->print_fifo_fd, &(dp->print_fifo_cmd.buf[sizeof(PRINT_FIFO_CMD)-remain_len]), remain_len);
//
//        if(sended_len==remain_len) return;
//        else if(sended_len<0) return;
//        else if(sended_len>0) remain_len -= sended_len;
//        else return;
//    }

}

void appDebugProcess(APP103 *dp,ASDU160 *asdu)
{
//    int i;
    struct timespec lv_elapse_time;
    
    if( (dp->is_uapc_debug==0) && (dp->is_pmu_console==0)  && (dp->is_intime_pmu_console==0)  && (dp->is_recorder_console==0) ) return;
    
    if( (asdu->vsq!=0x81)
      ||(asdu->cot!=0x80) ) return;

    switch(asdu->cmd)
    {
        case DBG_RSTBOARD:                                  // 复位插件
            break;
        case DBG_RDCPUTYP:                                  // 读取CPU类型
            break;
        case DBG_CLRREPORT:                                 // 清报告
            pIec103->clear_rpt_cmd = 1;
            writeOutVarVal(&(pIec103->clear_rpt_cmd));

            lv_elapse_time.tv_sec  = 0;
            lv_elapse_time.tv_nsec = 200000000;
            nanosleep(&lv_elapse_time, NULL);
            
            pIec103->clear_rpt_cmd = 0;
            writeOutVarVal(&(pIec103->clear_rpt_cmd));
            break;
        case DBG_ERSFLASH:                                  // 擦除FLASH
            break;
        case DBG_TRIPMATRIX:                                // 跳闸矩阵说明
//            readTripMatrix(dp,unit,node);
            break;
        case DBG_ACCINF:                                    // 读取所有扰动通道号
//            readAccInf(dp,unit,node);
            break;
        case DBG_LOGICGIN:                                  // 中间变量说明 (UAPC此处不处理,由于内部模拟量与内部开关量是分开的)
            break;
        case DBG_TRIPSETS:                                  // 波形内的定值数值
            // 待加
            break;
        case DBG_PRTWAVEPRAM:                               // 打印波形通道的设定与读取 （UAPC不支持DBG设定,由配置文件配置后固定）
            break;
        case DBG_PRINTCMD:                                  // 打印命令
            switch(asdu->data[0])
            {
//                case 1:                                     // 打印状态查询
//                    break;
//                case 2:                                     // 打印通用分类服务数据
//                    dp->print_rpt_gin_num = dp->link_rcv_msg[unit][12];  // 打印报告或通用分类服务数据总数
//                    dp->print_wave_no = dp->link_rcv_msg[unit][14];      // 如果不是波形，则固定为0xFF
//                    for(i=0;i<dp->link_rcv_msg[unit][13];i++)
//                        // 打印报告的报告序号或通用分类服务数据GIN组号
//                        dp->print_rpt_gin_no[dp->print_rpt_gin_cnt+i] = (dp->link_rcv_msg[unit][15+i*2+1]<<8)
//                                                                       | dp->link_rcv_msg[unit][15+i*2];
//                    dp->print_rpt_gin_cnt += dp->link_rcv_msg[unit][13];
//                    
//                    // 若有多个打印通用分类服务数据命令，只响应一个
//                    for(i=0;i<dp->link_rcv_msg[unit][13];i++)
//                    {
//                        // 打印定值
//                        if( (dp->print_rpt_gin_no[i]>=dp->group103_setting_start) 
//                          &&(dp->print_rpt_gin_no[i]<=dp->group103_setting_end) )
//                        {
//                            strcpy(dp->print_fifo_cmd.data.print_cmd_str,"printSettings");
//                            dp->print_fifo_cmd.data.print_para_num = 0;
//                            sendToFifoPrintCmd(dp);
//                            break;
//                        }
//                        // 打印保护状态
//                        if(  ( (dp->print_rpt_gin_no[i]>=dp->group103_analog_start) 
//                            &&(dp->print_rpt_gin_no[i]<=dp->group103_analog_end) )
//                          || ( (dp->print_rpt_gin_no[i]>=dp->group103_trip_start) 
//                            &&(dp->print_rpt_gin_no[i]<=dp->group103_trip_end) ) 
//                          || ( (dp->print_rpt_gin_no[i]>=dp->group103_selfsuperv_start) 
//                            &&(dp->print_rpt_gin_no[i]<=dp->group103_selfsuperv_end) ) 
//                          || ( (dp->print_rpt_gin_no[i]>=dp->group103_binchg_start) 
//                            &&(dp->print_rpt_gin_no[i]<=dp->group103_binchg_end) ) )
//                        {
//                            strcpy(dp->print_fifo_cmd.data.print_cmd_str,"printPresentValue");
//                            dp->print_fifo_cmd.data.print_para_num = 0;
//                            sendToFifoPrintCmd(dp);
//                            break;
//                        }
//                        // 打印装置描述
//                        if( dp->print_rpt_gin_no[i]==dp->group103_description )
//                        {
//                            strcpy(dp->print_fifo_cmd.data.print_cmd_str,"printIdentityNo");
//                            dp->print_fifo_cmd.data.print_para_num = 0;
//                            sendToFifoPrintCmd(dp);
//                            break;
//                        }
//                    }
//                    break;
                case 3:                                     // 打印动作报告
//                    dp->print_wave_no = dp->link_rcv_msg[unit][14];      // 如果不是波形，则固定为0xFF
//                    if(dp->print_wave_no==0xFF)
//                    {
//                        strcpy(dp->print_fifo_cmd.data.print_cmd_str,"printTripRpt");
//                        dp->print_fifo_cmd.data.print_para_num = 1;
//                        dp->print_fifo_cmd.data.
//                    }
//                    else
//                    {
////                        strcpy(print_command_str,"lcdPrintOscillogram");
////                        // 根据菜单得到打印命令索引值
////                        print_parameter[1] = dp->print_wave_no;
////                        print_parameter_num = 2;
//                    }
//                    // 动作报文序号
//                    print_parameter[0] = (dp->link_rcv_msg[unit][15+1]<<8)
//                                        | dp->link_rcv_msg[unit][15];
//                        
//                    fillAndCheckPrintFifo(&(dp->print_fifo_cmd));
                    break;
                case 4:                                     // 打印自检报告
//                    strcpy(print_command_str,"lcdPrintSelfsupervRpt");
//                    print_parameter_num = 0;
//                    print_command_source = PRINT_COMMAND_SOURCE_COMM;
                    break;
                case 5:                                     // 打印变位报告
//                    strcpy(print_command_str,"lcdPrintBinChgRpt");
//                    print_parameter_num = 0;
//                    print_command_source = PRINT_COMMAND_SOURCE_COMM;
                    break;
                default:
                    break;
            }            
            break;
        case DBG_OUTTIME:                                   // 读出时间
            readoutTime(dp);
            break;
        case DBG_OUTLIGHT:                                  // 读出信号灯状态
//            readoutLight(dp);
            break;
        case DBG_RPTVALID:                                  // 报文有效性查询
            if (asdu->data[0] == RPT_EWD)
            {
                readEwdRptValid(dp,asdu->data[0]);
            } 
            else
            {
                readRptValid(dp,asdu->data[0]);   // dp->link_rcv_msg[unit][11]为报文类型
            }
            break;
        case DBG_RPTCALL:                                   // 报告召唤和发送
            if ((asdu->data[0] == RPT_TRIP) || (asdu->data[0] == RPT_ADVTRIP))                   // [11]-类型,[13][12]-报文序号
            {
                if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) )
                {
                    genrtTripRptSpon(dp, asdu->data[0], (asdu->data[2]<<8)|asdu->data[1], 0);
//                  genrtFaultInfoSpon(dp, (asdu->data[2]<<8)|asdu->data[1]);
                }
                else
                {
                    genrtTripRptSpon(dp, asdu->data[0], (asdu->data[2]<<8)|asdu->data[1], 1);
                }
            }
            else if (asdu->data[0] == RPT_EWD)
            {
                genrtEwdRptSpon(dp, asdu->data[0], (asdu->data[2]<<8)|asdu->data[1]);
            }
            else
            {
                genrtNonTripRptSpon(dp, asdu->data[0], (asdu->data[2]<<8)|asdu->data[1]);
            }
            break;
        case DBG_NOF_FAN:                                   // 读取某次动作报文NOF所包含的FAN
            readRptNofFan(dp,(asdu->data[1]<<8)|asdu->data[0]);
            break;
//        case  DBG_COMTRADE_FILE_LIST:                       // 召唤标准COMTRADE(暂态录波)文件列表
//            readComtradeFileList(dp);
//            break;
        case  DBG_DYNAREC_FILE_LIST:                          // 召唤动态长录波文件区间列表
            readDynaRecFileList(dp,asdu->data);
            break;
        case  DBG_PMU_EVENT_ID:                              // 召唤PMU事件
            readPmuEventID(dp,asdu->data);
            break;
        case  DBG_PMU_COMTRADE_DIR:                          // 召唤标准COMTRADE(暂态录波)文件列表区间
            readPmuComtradeDir(dp,asdu->data);
            break;
        case  DBG_PMU_COMTRADE_FILE:                         // 召唤标准COMTRADE(暂态录波)文件内容区间
            readPmuComtradeFile(dp,asdu->data);
            break;
        case  DBG_PMU_TRIGGER_WAVE:                          // 触发录波
            // 远方触发录波
            pIec103->telectrl_wave_trigger = 1;
            writeOutVarVal(&pIec103->telectrl_wave_trigger);

            lv_elapse_time.tv_sec  = 0;
            lv_elapse_time.tv_nsec = 200000000;
            nanosleep(&lv_elapse_time, NULL);

            pIec103->telectrl_wave_trigger = 0;
            writeOutVarVal(&pIec103->telectrl_wave_trigger);
            break;
        case  DBG_CURRENT_RPTNO:                            // 召唤最新报文编号
            readCurrentRptNo(dp, 0);
            break;
        case  DBG_REC_FAULT_BRIEFING:                       // 召唤历史故障简报
            genrtFaultyAnalysisRpt(dp, (asdu->data[1]<<8)|asdu->data[0]);
            break;
        default:
            break;
    }
}

void setDbgFrameHead(APP103 *dp,Uint8 dbg_cmd,char *buf)
{
    ASDU160_A local_asdu160;
    
    local_asdu160.type = TYP_DBG;
    local_asdu160.vsq = IEC103_VSQ;
    local_asdu160.cot = COT_DBG;
    local_asdu160.com_addr = dp->addr;
    local_asdu160.cmd = dbg_cmd;

    memcpy(buf,&local_asdu160,sizeof(ASDU160_A));
    
    return;
}

// 读出时间
void readoutTime(APP103 *dp)
{
    SEVEN_TIME local_current_time;
    int buf_size=0;
    char temp_buf[256];

    setDbgFrameHead(dp,DBG_OUTTIME,temp_buf);
    buf_size += 5;

    getCurrentSevenTime(&local_current_time);
    memcpy(temp_buf+buf_size,&local_current_time,sizeof(SEVEN_TIME));
    buf_size += sizeof(SEVEN_TIME);
    
    addL1ListBufWithCheck(dp,temp_buf,FUNINIT,buf_size);

    return;
}

//// 读出信号灯状态
//void readoutLight(APP103 *dp)
//{
//    return;    
//}
//
// 报文有效性查询命令
int readRptValid(APP103 *dp,Uint8 type)
{
    EVENT_FILE *sram_event_file=0;
    Uint8 ngd,rpt_no_l,rpt_no_h;
    Uint16 sram_rpt_num=0,max_item_num=0,rpt_addr=0,start_addr,*rpt_no_ary,nof_no_rpt_num=0;
    Uint32 frame_num,last_frame_item_num,i,j;
    int buf_size=0;
    char temp_buf[256];
    Uint8 *p_ctrl_value;
    
    if((type!=RPT_TRIP) && (type!=RPT_SELFSUPERV) && (type!=RPT_BINCHG) && (type!=RPT_RUN)) return -1;

    if(type==RPT_TRIP)
    {
        if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) )     // 报文不是按条，而是按次（保护应用），则从FLASH中取故障报告
        {
            sram_rpt_num = pIec103->sram_wave_file->header.wave_num + pIec103->sram_wave_lock_file->header.wave_num;
        }
        else
        {
            sram_event_file = pIec103->sram_trip_file;
            sram_rpt_num = pIec103->sram_trip_file->header.rpt_num;
        }
        max_item_num = pIec103->trip_refer_table->num;
        p_ctrl_value = pIec103->p_trip_ctrl_value;
    }
    else if(type==RPT_SELFSUPERV)
    {
        sram_event_file = pIec103->sram_selfsuperv_file;
        sram_rpt_num = pIec103->sram_selfsuperv_file->header.rpt_num;
        max_item_num = pIec103->selfsuperv_refer_table->num;
        p_ctrl_value = pIec103->p_selfsuperv_ctrl_value;
    }
    else if(type==RPT_BINCHG)
    {
        sram_event_file = pIec103->sram_binchg_file;
        sram_rpt_num = pIec103->sram_binchg_file->header.rpt_num;
        max_item_num = pIec103->binchg_refer_table->num;
        p_ctrl_value = pIec103->p_binchg_ctrl_value;
    }
    else // (type==RPT_RUN)
    {
        sram_event_file = pIec103->sram_run_file;
        sram_rpt_num = pIec103->sram_run_file->header.rpt_num;
        max_item_num = pIec103->run_refer_table->num;
        p_ctrl_value = pIec103->p_run_ctrl_value;
    }
    
    rpt_no_ary = (Uint16*)calloc(sram_rpt_num,sizeof(Uint16));
    if(rpt_no_ary==NULL) 
    {
        PRINT_ERR_IEC103("readRptValid rpt_no_ary calloc failed");
        return -1;
    }
    
    if(type==RPT_TRIP)
    {
        if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) ) // 非通讯传动下的动作报文按照nof上送
        {
            if(pIec103->sram_wave_lock_file->header.wave_gate==pIec103->sram_wave_lock_file->header.wave_num)
                start_addr = pIec103->sram_wave_lock_file->header.wave_addr;
            else
                start_addr = (pIec103->sram_wave_lock_file->header.wave_addr-pIec103->sram_wave_lock_file->header.wave_gate)
                            &(pIec103->sram_wave_lock_file->header.wave_num-1);
            // 报文不是按条，而是按次（保护应用），则其个数与波形个数相同
            for(i=0;i<pIec103->sram_wave_lock_file->header.wave_gate;i++)
            {
                rpt_addr = (start_addr+i)&(pIec103->sram_wave_lock_file->header.wave_num-1);
                if (pIec103->sram_wave_lock_file->content[rpt_addr].history_rpt_flag)
                {
                    continue;// 历史报告不上送，采用其他方式获取列表
                }
                rpt_no_ary[nof_no_rpt_num] = pIec103->sram_wave_lock_file->content[rpt_addr].fault_rpt_no;
                nof_no_rpt_num++;
            }
            if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
                start_addr = pIec103->sram_wave_file->header.wave_addr;
            else
                start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                            &(pIec103->sram_wave_file->header.wave_num-1);
            // 报文不是按条，而是按次（保护应用），则其个数与波形个数相同
            for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
            {
                rpt_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
                if (pIec103->sram_wave_file->content[rpt_addr].history_rpt_flag)
                {
                    continue;// 历史报告不上送，采用其他方式获取列表
                }
                rpt_no_ary[nof_no_rpt_num] = pIec103->sram_wave_file->content[rpt_addr].fault_rpt_no;
                nof_no_rpt_num++;
            }
        }
        else // 通讯传动下的动作报文按照条目上送
        {
            if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
                start_addr = sram_event_file->header.rpt_addr;
            else
                start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
                            &(sram_event_file->header.rpt_num-1);
            for(i=0;i<sram_event_file->header.rpt_gate;i++)
            {
                rpt_addr = (start_addr+i)&(sram_rpt_num-1);
                if (sram_event_file->content[rpt_addr].item_index >= max_item_num) continue;        // 防错处理
                if (p_ctrl_value[sram_event_file->content[rpt_addr].item_index]==0) continue;
                rpt_no_ary[nof_no_rpt_num] = sram_event_file->content[rpt_addr].rpt_item_no;
                nof_no_rpt_num++;
            }
        }
    }
    else // 自检变位等报文不再按照条目上送，改为按照nof上送（无论是否通讯传动）。在调试工具上显示内容和LCD一致
    {
        if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
            start_addr = sram_event_file->header.rpt_addr;
        else
            start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
                        &(sram_event_file->header.rpt_num-1);
        for(i=0;i<sram_event_file->header.rpt_gate;i++)
        {
            rpt_addr = (start_addr+i)&(sram_rpt_num-1);
            if (sram_event_file->content[rpt_addr].item_index >= max_item_num) continue;        // 防错处理
            if (p_ctrl_value[sram_event_file->content[rpt_addr].item_index]==0) continue;
            rpt_no_ary[nof_no_rpt_num] = sram_event_file->content[rpt_addr].rpt_nof_no;
            
//            PRINT_ERR_IEC103("rpt_addr=%d,rpt_no=%d",(int)rpt_addr,(int)rpt_no_ary[nof_no_rpt_num]);
            if(nof_no_rpt_num==0)
            {
                nof_no_rpt_num++;
            }
            else
            {
                if(rpt_no_ary[nof_no_rpt_num]!=rpt_no_ary[nof_no_rpt_num-1])
                    nof_no_rpt_num++;
            }
        }
//        PRINT_ERR_IEC103("------nof_no_rpt_num=%d",nof_no_rpt_num);
    }

    frame_num = (nof_no_rpt_num+DBG_RPT_VALID_MAX-1)/DBG_RPT_VALID_MAX;
    last_frame_item_num = nof_no_rpt_num%DBG_RPT_VALID_MAX;
    
    for(i=0;i<frame_num;i++)
    {
        buf_size = 0;
        setDbgFrameHead(dp,DBG_RPTVALID,temp_buf);
        buf_size += 5;

        memcpy(temp_buf+buf_size,&type,1);
        buf_size += 1;
        
        if(i!=(frame_num-1))
            ngd = DBG_RPT_VALID_MAX;
        else
        {
            if(last_frame_item_num)
                ngd = last_frame_item_num;
            else
                ngd = DBG_RPT_VALID_MAX;
        }

        memcpy(temp_buf+buf_size,&ngd,sizeof(ngd));
        buf_size += sizeof(ngd);

        for(j=0;j<ngd;j++)
        {
            rpt_no_l = LSB(rpt_no_ary[i*DBG_RPT_VALID_MAX+j]);
            rpt_no_h = MSB(rpt_no_ary[i*DBG_RPT_VALID_MAX+j]);
            
            memcpy(temp_buf+buf_size,&rpt_no_l,sizeof(rpt_no_l));
            buf_size += sizeof(rpt_no_l);
            memcpy(temp_buf+buf_size,&rpt_no_h,sizeof(rpt_no_h));
            buf_size += sizeof(rpt_no_h);
        }
        
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }
    
    free(rpt_no_ary);
    rpt_no_ary = NULL;
        
    return 0;
}

// 报文有效性查询命令
int readEwdRptValid(APP103 *dp,Uint8 type)
{
    EVENT_WITH_DATA_FILE *sram_event_file=0;
    Uint8 ngd,rpt_no_l,rpt_no_h;
    Uint16 sram_rpt_num=0,max_item_num=0,rpt_addr=0,start_addr,*rpt_no_ary,nof_no_rpt_num=0;
    Uint32 frame_num,last_frame_item_num,i,j;
    int buf_size=0;
    char temp_buf[256];
    Uint8 *p_ctrl_value;

    if(type!=RPT_EWD) return -1;

    if ((pIec103->ewd_refer_table==NULL) || (pIec103->ewd_refer_table->num==0)) return -1;

    // 带值报文直接从SRAM中读取
    sram_event_file = pIec103->sram_ewd_file;
    sram_rpt_num = pIec103->sram_ewd_file->header.rpt_num;
    max_item_num = pIec103->ewd_refer_table->num;
    p_ctrl_value = pIec103->p_ewd_ctrl_value;

    rpt_no_ary = (Uint16*)calloc(sram_rpt_num,sizeof(Uint16));
    if(rpt_no_ary==NULL) 
    {
        PRINT_ERR_IEC103("readEwdRptValid rpt_no_ary calloc failed");
        return -1;
    }

    if(sram_event_file->header.rpt_gate==sram_event_file->header.rpt_num)
        start_addr = sram_event_file->header.rpt_addr;
    else
        start_addr = (sram_event_file->header.rpt_addr-sram_event_file->header.rpt_gate)
        &(sram_event_file->header.rpt_num-1);
    for(i=0;i<sram_event_file->header.rpt_gate;i++)
    {
        rpt_addr = (start_addr+i)&(sram_rpt_num-1);
        if (sram_event_file->content[rpt_addr].item_index >= max_item_num) continue;        // 防错处理
        if (p_ctrl_value[sram_event_file->content[rpt_addr].item_index]==0) continue;
        rpt_no_ary[nof_no_rpt_num] = sram_event_file->content[rpt_addr].rpt_nof_no;

        //            PRINT_ERR_IEC103("rpt_addr=%d,rpt_no=%d",(int)rpt_addr,(int)rpt_no_ary[nof_no_rpt_num]);
        if(nof_no_rpt_num==0)
        {
            nof_no_rpt_num++;
        }
        else
        {
            if(rpt_no_ary[nof_no_rpt_num]!=rpt_no_ary[nof_no_rpt_num-1])
                nof_no_rpt_num++;
        }
    }

    frame_num = (nof_no_rpt_num+DBG_RPT_VALID_MAX-1)/DBG_RPT_VALID_MAX;
    last_frame_item_num = nof_no_rpt_num%DBG_RPT_VALID_MAX;

    for(i=0;i<frame_num;i++)
    {
        buf_size = 0;
        setDbgFrameHead(dp,DBG_RPTVALID,temp_buf);
        buf_size += 5;

        memcpy(temp_buf+buf_size,&type,1);
        buf_size += 1;

        if(i!=(frame_num-1))
            ngd = DBG_RPT_VALID_MAX;
        else
        {
            if(last_frame_item_num)
                ngd = last_frame_item_num;
            else
                ngd = DBG_RPT_VALID_MAX;
        }

        memcpy(temp_buf+buf_size,&ngd,sizeof(ngd));
        buf_size += sizeof(ngd);

        for(j=0;j<ngd;j++)
        {
            rpt_no_l = LSB(rpt_no_ary[i*DBG_RPT_VALID_MAX+j]);
            rpt_no_h = MSB(rpt_no_ary[i*DBG_RPT_VALID_MAX+j]);

            memcpy(temp_buf+buf_size,&rpt_no_l,sizeof(rpt_no_l));
            buf_size += sizeof(rpt_no_l);
            memcpy(temp_buf+buf_size,&rpt_no_h,sizeof(rpt_no_h));
            buf_size += sizeof(rpt_no_h);
        }

        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }

    free(rpt_no_ary);
    rpt_no_ary = NULL;

    return 0;
}

int readRptNofFan(APP103 *dp,Uint16 rpt_no)
{
    Uint16 wave_addr=0,start_addr;
    int buf_size=0,i;
    char temp_buf[256];
    WAVE_FILE *p_wave_file;

    if(rpt_no < 5000)                               // 搜索原始存储区域
    {
        p_wave_file = pIec103->sram_wave_file;
    }
    else                                            // 搜索历史锁存区域
    {
        p_wave_file = pIec103->sram_wave_lock_file; 
    }
    
    if(p_wave_file->header.wave_gate==p_wave_file->header.wave_num)
        start_addr = p_wave_file->header.wave_addr;
    else
        start_addr = (p_wave_file->header.wave_addr-p_wave_file->header.wave_gate)
                    &(p_wave_file->header.wave_num-1);
    for(i=0;i<p_wave_file->header.wave_gate;i++)
    {
        wave_addr = (start_addr+i)&(p_wave_file->header.wave_num-1);
        if(p_wave_file->content[wave_addr].fault_rpt_no==rpt_no) break;
    }
    if(i==p_wave_file->header.wave_gate) return -1;

    buf_size = 0;
    setDbgFrameHead(dp,DBG_NOF_FAN,temp_buf);
    buf_size += 5;
    
    temp_buf[buf_size++] = LSB(rpt_no);
    temp_buf[buf_size++] = MSB(rpt_no);
    
    temp_buf[buf_size++] = LSB(p_wave_file->content[wave_addr].nof);
    temp_buf[buf_size++] = MSB(p_wave_file->content[wave_addr].nof);
    
    temp_buf[buf_size++] = p_wave_file->content[wave_addr].wave_fan_num;
    
    for(i=0;i<p_wave_file->content[wave_addr].wave_fan_num;i++)
    {
        temp_buf[buf_size++] = LSB(p_wave_file->content[wave_addr].wave_fan[i].fan);
        temp_buf[buf_size++] = MSB(p_wave_file->content[wave_addr].wave_fan[i].fan);
    }
    
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return 0;
}
//
//int readComtradeFileList(APP103 *dp)
//{
//    Uint16 wave_addr=0,start_addr;
//    int buf_size=0,i;
//    static char temp_buf[8192];
//    char *p_file_name;
//    
//    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
//        start_addr = pIec103->sram_wave_file->header.wave_addr;
//    else
//        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
//                    &(pIec103->sram_wave_file->header.wave_num-1);
//
//    buf_size = 0;
//    setDbgFrameHead(dp,DBG_COMTRADE_FILE_LIST,temp_buf);
//    buf_size += 5;
//
//    temp_buf[buf_size++] = LSB(pIec103->sram_wave_file->header.wave_gate);
//    temp_buf[buf_size++] = MSB(pIec103->sram_wave_file->header.wave_gate);
//
//    // 由旧到新上送文件名
//    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
//    {
//        wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
//        p_file_name = pIec103->sram_wave_file->content[wave_addr].wave_file_name;
//        strcpy(&temp_buf[buf_size],(const char*)p_file_name);
//        memset(&temp_buf[buf_size+strlen(p_file_name)],0,64-strlen(p_file_name));
//        buf_size += 64;
//    }
//    
//    addL1ListBufWithCheck(dp,temp_buf,buf_size);
//    
//    return 0;
//}


int sponSettingGroupSend(APP103 *dp)
{
    int buf_size=0;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256],local_value;

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 0x01;
    local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 0xfe;
    local_asdu10_a.inf = 244;
    local_asdu10_a.rii = 0;
    local_asdu10_a.ngd = 0x01;

    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);
    
    local_asdu10_b.gin_l = LSB(pIec103->run_setting_group_gin);
    local_asdu10_b.gin_h = MSB(pIec103->run_setting_group_gin);
    local_asdu10_b.kod = 0x01;
    local_asdu10_b.gdd_type = 0x03;
    local_asdu10_b.gdd_size = 1;
    local_asdu10_b.gdd_num = 1;

    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    buf_size += sizeof(ASDU10_B);

    local_value = pIec103->sys_to_app.p_settinggrps->current_section;
    memcpy(temp_buf+buf_size,&local_value,1);
    buf_size++;

    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);

    return 0;
}

int sponSettingGroupThailand(APP103 *dp,Uint8 setting_group_old)
{
    int buf_size=0;
    ASDU1 local_asdu1;
    char temp_buf[256];
    SEVEN_TIME local_current_time;
    int lv_current_set_section_value;

    getCurrentSevenTime(&local_current_time);

    local_asdu1.type = 0x01;
    local_asdu1.vsq = IEC103_VSQ;
    local_asdu1.cot = 0x01;    
    local_asdu1.com_addr = dp->addr;
    local_asdu1.fun = pIec103->main_function_type;
    local_asdu1.f_time.ms_l = local_current_time.ms_l;
    local_asdu1.f_time.ms_h = local_current_time.ms_h;
    local_asdu1.f_time.minu = local_current_time.minu;
    local_asdu1.f_time.hour = local_current_time.hour;
    local_asdu1.sin = 0;

    // 判断切区之前定值区是否在指定范围之内，不在的话，不发突发报文
    if ((setting_group_old>0)&&(setting_group_old<(NUM_SETGRP_INF+1)))
    {    
        buf_size = 0;
        local_asdu1.inf = SETGRP1_INF-1+setting_group_old;
        local_asdu1.dpi = 0x01;

        memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
        buf_size += sizeof(ASDU1);
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }
    
    // 判断当前定值区是否在指定范围之内，不在的话，不发突发报文
    lv_current_set_section_value = pIec103->sys_to_app.p_settinggrps->current_section;
    if ((lv_current_set_section_value>0)&&(lv_current_set_section_value<(NUM_SETGRP_INF+1)))
    {
        buf_size = 0;
        local_asdu1.inf = SETGRP1_INF-1+lv_current_set_section_value;
        local_asdu1.dpi = 0x02;

        memcpy(temp_buf+buf_size,&local_asdu1,sizeof(ASDU1));
        buf_size += sizeof(ASDU1);
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }

    return 0;
}

