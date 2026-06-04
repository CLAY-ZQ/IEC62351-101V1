
#include "app103ZJ.h"

//--------------------------------------------------------------------------------
//   Function: sendVoidEventData
//      Input:
//     Output:
//     Return: int: 函数执行情况
//Description: 发送一帧空报文，表示本次数据发送完毕。浙江和华东网络103应用
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//    LiDewen        2011-04-19 21:30           creat
//--------------------------------------------------------------------------------
int sendVoidEventData(APP103 *dp,Uint8 input_inf,Uint8 input_cot,Uint8 input_rii)
{
    ASDU10_A local_asdu10_a;
    int buf_size=0;
    char temp_buf[256];
    
    // 发送一帧空报文，以通知后续报文数为0
    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = input_cot;
    if(dp->special_103_type & (PT103_ZJ | PT103_HD))
        local_asdu10_a.com_addr = 1;
    else
        local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 254;
    local_asdu10_a.inf = input_inf;
    local_asdu10_a.rii = input_rii;
    local_asdu10_a.ngd = 0;
    
    buf_size = 0;    
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);
    
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);

    return 0;
}
//--------------------------------------------------------------------------------
//   Function: hdSponSendEventFaultInfo
//      Input:
//     Output:
//     Return: int: 函数执行情况
//Description: 华东网络103故障信息（故障量）上送报告
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//    LiDewen        2011-04-18 15:30           creat
//--------------------------------------------------------------------------------
int hdSponSendEventFaultInfo(APP103 *dp,WAVE_CONTENT *p_wave_content,Uint16 rpt_no)
{
    Uint32 rt0_time_val_s = 0;
    Uint16 rt0_time_val_ms = 0;
    struct tm local_tm0;
    time_t local_time_t0;
    int i,j,value_len;
    int32  lv_item_index;
    double local_double_value;
    float local_float_value;
    Uint32 const *lv_p_data;
    Uint16 local_fan;
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    int buf_size=0;
    char temp_buf[256],temp[64],*p_format;
    HDR_FAULTINFO *lv_p_hdr_fault_info=NULL;

    if(pIec103->fault_info_ctrl_num == 0) return 0;            // 未配置故障信息时直接返回

    if(p_wave_content->history_fault_info_flag) return 0;      // houxd add, 2015-06-18 故障信息CRC不通过即不解析

    lv_p_hdr_fault_info = malloc(sizeof(HDR_FAULTINFO) + sizeof(FAULT_ITEM) * (pIec103->fault_info_refer_table->num - 1));
    if (NULL == lv_p_hdr_fault_info)
    {
        PRINT_ERR_IEC103("lv_p_hdr_fault_info calloc failed");
        return -1;
    }
    lv_p_hdr_fault_info->max_num = pIec103->fault_info_refer_table->num;

    if (faultInfoFromHDR(p_wave_content->wave_file_name, NULL, lv_p_hdr_fault_info, NULL, pIec103->fault_info_description, pIec103->language_type, pIec103->device_type_id, FIPF_IEC103)==0)
    {
        if (lv_p_hdr_fault_info != NULL)
        {
            free(lv_p_hdr_fault_info);
            lv_p_hdr_fault_info = NULL;
        }
        return 0;                                              // houxd add, 2015-06-18 故障信息CRC不通过即不解析
    }

    if (0 == lv_p_hdr_fault_info->item_num)
    {
        if (lv_p_hdr_fault_info != NULL)
        {
            free(lv_p_hdr_fault_info);
            lv_p_hdr_fault_info = NULL;
        }
        return 0;
    }

    // 绝对时间
    rt0_time_val_s  = p_wave_content->nof_trig_time_s;
    rt0_time_val_ms = p_wave_content->nof_trig_time_ms;
    
    local_time_t0 = rt0_time_val_s;
    localtime_r(&local_time_t0, &local_tm0);

    for (i = 0; i < lv_p_hdr_fault_info->item_num; i++)
    {
        lv_item_index = lv_p_hdr_fault_info->items[i].ref_index;
        if (lv_item_index >= pIec103->fault_info_refer_table->num) continue;     // 防错处理        
        if(pIec103->p_fault_info_ctrl_value[lv_item_index]==0) continue;

        buf_size = 0;
        
        local_asdu10_a.type = 0x0a;
        local_asdu10_a.vsq = IEC103_VSQ;
        if(rpt_no==0xFFFF)
            local_asdu10_a.cot = 0x01;
        else
            local_asdu10_a.cot = 0x12; // 响应召唤故障历史信息
        local_asdu10_a.com_addr = 1;
        local_asdu10_a.fun = 254;
        local_asdu10_a.inf = 241;
        local_asdu10_a.rii = 0xfd;
        local_asdu10_a.ngd = 1;
        if(i!=(lv_p_hdr_fault_info->item_num-1))
            local_asdu10_a.ngd |= 0x80;
        if(rpt_no!=0xFFFF)
            local_asdu10_a.ngd = 0x81;// 历史召唤固定置后续帧有效，由空报文表示结束
        
        memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
        buf_size += sizeof(ASDU10_A);

        local_asdu10_b.gin_l = LSB(pIec103->p_fault_info_gin_value[lv_item_index]);
        local_asdu10_b.gin_h = MSB(pIec103->p_fault_info_gin_value[lv_item_index]);
        local_asdu10_b.kod = 1;
        
        p_format = pIec103->fault_info_description[lv_item_index]->format;

        // houxd add, 2015-06-18 由于history_fault_info_flag没有涉及单位和格式，所以要特殊处理
        if ((strcmp(lv_p_hdr_fault_info->items[i].format,p_format)!=0) 
         || (strcmp(lv_p_hdr_fault_info->items[i].uint,pIec103->fault_info_description[lv_item_index]->unit)!=0))
        {
            continue;
        }
        
        if(strchr(p_format, 's') != NULL)
        {
            if(pIec103->fault_info_description[lv_item_index]->list_num == 0)            
            {                
                // 故障相别与跳闸相别传输时数据类型以带相对时间七字节时标的整形值(206)传输
                local_asdu10_b.gdd_type = 206;            // 带相对时间七字节时标的整形值
                local_asdu10_b.gdd_size = 15;
                local_asdu10_b.gdd_num = 1;
    
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                temp[0] = 0;              // FPT
                temp[1] = 0;              // JPT
                temp[2] = 0;
                temp[3] = 0;
                if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'L'))
                {
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, '1'))
                    {
                        temp[0] |= 0x01;
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, '2'))
                    {
                        temp[0] |= 0x02;
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, '3'))
                    {
                        temp[0] |= 0x04;
                    }
                }
                else
                {
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'A'))
                    {
                        temp[0] |= 0x01;
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'B'))
                    {
                        temp[0] |= 0x02;
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'C'))
                    {
                        temp[0] |= 0x04;
                    }
                }
                if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'N'))
                {
                    temp[0] |= 0x08;
                }
                
                if(temp[0])
                     temp[0] |= 0x80;
    
                // 相对时间
                temp[4] = 0;
                temp[5] = 0;
                // 故障序号
                local_fan = p_wave_content->nof;
    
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
            else
            {                
                // 枚举字符串传输时数据类型以带相对时间七字节时标的字符值(207)传输
                local_asdu10_b.gdd_type = 207;            // 带相对时间七字节时标的字符值
                local_asdu10_b.gdd_size = 51;
                local_asdu10_b.gdd_num = 1;
    
                memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
                buf_size += sizeof(ASDU10_B);
                
                value_len = strlen(lv_p_hdr_fault_info->items[i].value);
                if(value_len > 39) value_len = 39;
                strncpy(temp, lv_p_hdr_fault_info->items[i].value, value_len);                
                for(j=value_len; j<40; j++) temp[j] = '\0';
    
                // 相对时间
                temp[40] = 0;
                temp[41] = 0;
                // 故障序号
                local_fan = p_wave_content->nof;
    
                temp[42] = LSB(local_fan);
                temp[43] = MSB(local_fan);
                // 绝对时间
                temp[44] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                temp[45] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
                temp[46] = local_tm0.tm_min;
                temp[47] = local_tm0.tm_hour;
                temp[48] = local_tm0.tm_mday;
                temp[49] = local_tm0.tm_mon+1;
                if(local_tm0.tm_year >= 100)
                {
                    temp[50] = local_tm0.tm_year-100;
                }
                else
                {
                    temp[50] = local_tm0.tm_year;
                }
                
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
                local_double_value = atof(lv_p_hdr_fault_info->items[i].value);
            }
            // 非float数需转换成整形
            else
            {
                local_double_value = atol(lv_p_hdr_fault_info->items[i].value);
            }

            local_float_value = local_double_value;
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++)
                temp[j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float_value)+4-1-j);

            // 相对时间
            temp[4] = 0;
            temp[5] = 0;
            // 故障序号
            local_fan = p_wave_content->nof;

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
            local_asdu10_b.gdd_type = 207;            // 带相对时间七字节时标的字符值
            local_asdu10_b.gdd_size = 51;
            local_asdu10_b.gdd_num = 1;
            
            memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
            buf_size += sizeof(ASDU10_B);
            
            value_len = strlen(lv_p_hdr_fault_info->items[i].value);
            if(value_len > 39) value_len = 39;
            strncpy(temp, lv_p_hdr_fault_info->items[i].value, value_len);                
            for(j=value_len; j<40; j++) temp[j] = '\0';
            
            // 相对时间
            temp[40] = 0;
            temp[41] = 0;
            // 故障序号
            local_fan = p_wave_content->nof;
            
            temp[42] = LSB(local_fan);
            temp[43] = MSB(local_fan);
            // 绝对时间
            temp[44] = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[45] = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
            temp[46] = local_tm0.tm_min;
            temp[47] = local_tm0.tm_hour;
            temp[48] = local_tm0.tm_mday;
            temp[49] = local_tm0.tm_mon+1;
            if(local_tm0.tm_year >= 100)
            {
                temp[50] = local_tm0.tm_year-100;
            }
            else
            {
                temp[50] = local_tm0.tm_year;
            }
            
            memcpy(temp_buf+buf_size,temp,51);
            buf_size += 51;
        }
        
        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    }

    if (lv_p_hdr_fault_info != NULL)
    {
        free(lv_p_hdr_fault_info);
        lv_p_hdr_fault_info = NULL;
    }

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: hdGetOldEventTrip
//      Input:
//     Output:
//     Return: int: 函数执行情况
//Description: 华东网络103上送历史整组动作报文
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//    LiDewen        2011-04-18 21:30           creat
//--------------------------------------------------------------------------------
int hdGetOldEventTrip(APP103 *dp,unsigned long long local_long_start_us,unsigned long long local_long_end_us)
{
    Uint16 start_addr,wave_addr,rpt_addr;
    unsigned long long local_long_rpt_us;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;
    WAVE_CONTENT *p_wave_content;
    int k;

//    PRINT_TIP_IEC103("exec");
    // 报文不按条且不在通讯传动状态,按次（保护）则处理上送
    if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) )
    {
        if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
            start_addr = pIec103->sram_wave_file->header.wave_addr;
        else
            start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                        &(pIec103->sram_wave_file->header.wave_num-1);
        
        // 由旧到新上送文件名
        for(k=0;k<pIec103->sram_wave_file->header.wave_gate;k++)
        {
            wave_addr = (start_addr+k)&(pIec103->sram_wave_file->header.wave_num-1);
            p_wave_content = &pIec103->sram_wave_file->content[wave_addr];
            local_comtrade_time_s = p_wave_content->nof_trig_time_s;
            local_comtrade_time_us = p_wave_content->nof_trig_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

            local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

            if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
            {
                genrtTripRptSpon(dp, RPT_TRIP, p_wave_content->fault_rpt_no, 0);
//              genrtFaultInfoSpon(dp, p_wave_content->fault_rpt_no);
            }
        }
    }
    // 否则，上送条目动作报文
    else
    {
        if(pIec103->sram_trip_file->header.rpt_gate==pIec103->sram_trip_file->header.rpt_num)
            start_addr = pIec103->sram_trip_file->header.rpt_addr;
        else
            start_addr = (pIec103->sram_trip_file->header.rpt_addr-pIec103->sram_trip_file->header.rpt_gate)
                        &(pIec103->sram_trip_file->header.rpt_num-1);

        // 由旧到新上送文件名
        for(k=0;k<pIec103->sram_trip_file->header.rpt_gate;k++)
        {
            rpt_addr = (start_addr+k)&(pIec103->sram_trip_file->header.rpt_num-1);
            local_comtrade_time_s = pIec103->sram_trip_file->content[rpt_addr].rpt_time_s;
            local_comtrade_time_us = pIec103->sram_trip_file->content[rpt_addr].rpt_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

            local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

            if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
            {
                genrtTripRptSpon(dp, RPT_TRIP, pIec103->sram_trip_file->content[rpt_addr].rpt_item_no, 1);
            }
        }
    }

    return 0;
}

// 召唤录波文件--上送录波文件内容
#define ZJ_SEND_FILE_ONE_FRAME_BYTE_NUM   1000
int zjGetComtradeFileContent(APP103 *dp,ZJ_ASDU13 *asdu)
{
    ZJ_ASDU14_A local_zj_asdu14_a;
    Uint16 local_ms=0;
    struct tm local_tm;
    time_t local_time_t;
    int i,f_hdr_size,f_cfg_size,f_dat_size,total_size,buf_size=0,length;
    Uint16 start_addr,wave_addr;
    WAVE_CONTENT *p_wave_content=NULL;
    char local_buf[128],fname_hdr[128],fname_cfg[128],fname_dat[128],*p_temp_buf,rcv_file_name[65];
    static char temp_buf[2048];
    int local_fd_hdr,local_fd_cfg,local_fd_dat;
    int local_file_pos,need_send_size,need_send_frame_num,send_frame_size,send_file_pos;

//    PRINT_TIP_IEC103("exec");
    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        start_addr = pIec103->sram_wave_file->header.wave_addr;
    else
        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                    &(pIec103->sram_wave_file->header.wave_num-1);

    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
    {
        wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
        p_wave_content = &pIec103->sram_wave_file->content[wave_addr];

        local_time_t = p_wave_content->nof_trig_time_s;
        localtime_r(&local_time_t, &local_tm);
        local_ms = local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms;

        // 波形上送格式 YYYYMMDDHHMMSSmmmXX   ,其中XX为CPU号
        sprintf(local_buf,"%04d%02d%02d%02d%02d%02d%03d%02d"
                         ,local_tm.tm_year+1900
                         ,local_tm.tm_mon+1
                         ,local_tm.tm_mday
                         ,local_tm.tm_hour
                         ,local_tm.tm_min
                         ,local_ms/1000
                         ,local_ms%1000
                         ,1); // CPU号

        if(dp->special_103_type & PT103_ZJ)
        {
            if(strlen(local_buf)<40)
                memset(local_buf+strlen(local_buf),0,40-strlen(local_buf));
            local_buf[40] = '\0';
            memcpy(rcv_file_name,asdu->file_name,40);
            rcv_file_name[40] = '\0';
        }
        else if(dp->special_103_type & PT103_HD)
        {
            if(strlen(local_buf)<64)
                memset(local_buf+strlen(local_buf),0,64-strlen(local_buf));
            local_buf[64] = '\0';
            strcpy(rcv_file_name,asdu->file_name);
            if(strlen(rcv_file_name)<64)
                memset(rcv_file_name+strlen(rcv_file_name),0,64-strlen(rcv_file_name));
            rcv_file_name[64] = '\0';
        }

        // 找到后台要的文件
        if(strcmp(rcv_file_name,local_buf)==0)
            break;
    }
    if(i==pIec103->sram_wave_file->header.wave_gate)
        return -1;

    // HDR
    sprintf(fname_hdr,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"HDR");
    f_hdr_size = getOneFileSize(fname_hdr);
    if(f_hdr_size<0)
    {
        PRINT_ERR_IEC103("HDR getOneFileSize %s <0",fname_hdr);
        return -1;
    }

    // CFG
    sprintf(fname_cfg,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"CFG");
    f_cfg_size = getOneFileSize(fname_cfg);
    if(f_cfg_size<0)
    {
        PRINT_ERR_IEC103("CFG getOneFileSize %s <0",fname_cfg);
        return -1;
    }

    // DAT
    sprintf(fname_dat,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"DAT");
    f_dat_size = getOneFileSize(fname_dat);
    if(f_dat_size<0)
    {
        PRINT_ERR_IEC103("DAT getOneFileSize %s <0",fname_dat);
        return -1;
    }

    local_fd_hdr = open(fname_hdr,O_RDONLY|O_NONBLOCK);
    if(local_fd_hdr<0)
    {
        PRINT_ERR_IEC103("open HDR file %s failed",fname_hdr);
        return -1;
    }
    local_fd_cfg = open(fname_cfg,O_RDONLY|O_NONBLOCK);
    if(local_fd_cfg<0)
    {
        PRINT_ERR_IEC103("open CFG file %s failed",fname_cfg);
        close(local_fd_hdr);
        return -1;
    }
    local_fd_dat = open(fname_dat,O_RDONLY|O_NONBLOCK);
    if(local_fd_dat<0)
    {
        PRINT_ERR_IEC103("open DAT file %s failed",fname_dat);
        close(local_fd_hdr);
        close(local_fd_cfg);
        return -1;
    }

    total_size = f_hdr_size+f_cfg_size+f_dat_size+sizeof(HD_ASDU14_B);
    p_temp_buf = calloc(1,total_size);
    if(p_temp_buf==NULL)
    {
        PRINT_ERR_IEC103("calloc f_all_size failed");
        close(local_fd_hdr);
        close(local_fd_cfg);
        close(local_fd_dat);
        return -1;
    }

    // 形成ZJ_ASDU14_B数据帧
    buf_size = 0;
    
    if(dp->special_103_type & PT103_ZJ)
    {
        memcpy(p_temp_buf+buf_size,rcv_file_name,40);
        buf_size += 40;
    }
    else if(dp->special_103_type & PT103_HD)
    {
        memcpy(p_temp_buf+buf_size,rcv_file_name,64);
        buf_size += 64;
    }

    p_temp_buf[buf_size++] = LSB(local_ms);
    p_temp_buf[buf_size++] = MSB(local_ms);
    p_temp_buf[buf_size++] = local_tm.tm_min;
    p_temp_buf[buf_size++] = local_tm.tm_hour;
    p_temp_buf[buf_size++] = local_tm.tm_mday;
    p_temp_buf[buf_size++] = local_tm.tm_mon+1;
    if(local_tm.tm_year >= 100)
    {
        p_temp_buf[buf_size++] = local_tm.tm_year-100;
    }
    else
    {
        p_temp_buf[buf_size++] = local_tm.tm_year;
    }
    if(dp->special_103_type & PT103_ZJ)
    {
        p_temp_buf[buf_size++] = 1; // hdr_type
    }
    else if(dp->special_103_type & PT103_HD)
    {
        p_temp_buf[buf_size++] = 3;
        p_temp_buf[buf_size++] = 0;

        memset(&p_temp_buf[buf_size], 0, 10);
        memcpy(&p_temp_buf[buf_size], ".HDR", 4);
        buf_size += 10;
    }
    p_temp_buf[buf_size++] = LLSB(f_hdr_size);
    p_temp_buf[buf_size++] = LNLSB(f_hdr_size);
    p_temp_buf[buf_size++] = LNMSB(f_hdr_size);
    p_temp_buf[buf_size++] = LMSB(f_hdr_size);
    length = read(local_fd_hdr,p_temp_buf+buf_size,f_hdr_size);
    if (length < 0)
    {
        PRINT_ERR_IEC103("zjGetComtradeFileContent read file %s failed",fname_hdr);
        close(local_fd_hdr);
        close(local_fd_cfg);
        close(local_fd_dat);
        free(p_temp_buf);
        p_temp_buf = NULL;
        return -1;
    }
    buf_size += f_hdr_size;
    close(local_fd_hdr);

    if(dp->special_103_type & PT103_ZJ)
    {
        p_temp_buf[buf_size++] = 2; // cfg_type
    }
    else if(dp->special_103_type & PT103_HD)
    {
        memset(&p_temp_buf[buf_size], 0, 10);
        memcpy(&p_temp_buf[buf_size], ".CFG", 4);
        buf_size += 10;
    }

    p_temp_buf[buf_size++] = LLSB(f_cfg_size);
    p_temp_buf[buf_size++] = LNLSB(f_cfg_size);
    p_temp_buf[buf_size++] = LNMSB(f_cfg_size);
    p_temp_buf[buf_size++] = LMSB(f_cfg_size);
    length = read(local_fd_cfg,p_temp_buf+buf_size,f_cfg_size);
    if (length < 0)
    {
        PRINT_ERR_IEC103("zjGetComtradeFileContent read file %s failed",fname_cfg);
        close(local_fd_cfg);
        close(local_fd_dat);
        free(p_temp_buf);
        p_temp_buf = NULL;
        return -1;
    }
    buf_size += f_cfg_size;
    close(local_fd_cfg);

    if(dp->special_103_type & PT103_ZJ)
    {
        p_temp_buf[buf_size++] = 3; // dat_type
    }
    else if(dp->special_103_type & PT103_HD)
    {
        memset(&p_temp_buf[buf_size], 0, 10);
        memcpy(&p_temp_buf[buf_size], ".DAT", 4);
        buf_size += 10;
    }

    p_temp_buf[buf_size++] = LLSB(f_dat_size);
    p_temp_buf[buf_size++] = LNLSB(f_dat_size);
    p_temp_buf[buf_size++] = LNMSB(f_dat_size);
    p_temp_buf[buf_size++] = LMSB(f_dat_size);
    length = read(local_fd_dat,p_temp_buf+buf_size,f_dat_size);
    if (length < 0)
    {
        PRINT_ERR_IEC103("zjGetComtradeFileContent read file %s failed",fname_dat);
        close(local_fd_dat);
        free(p_temp_buf);
        p_temp_buf = NULL;
        return -1;
    }
    buf_size += f_dat_size;
    close(local_fd_dat);

    local_file_pos = (asdu->file_pos[3]<<24) | (asdu->file_pos[2]<<16) | (asdu->file_pos[1]<<8) | (asdu->file_pos[0]<<0);
    if(total_size>=local_file_pos)
    {
        need_send_size = total_size-local_file_pos;
        need_send_frame_num = (need_send_size+ZJ_SEND_FILE_ONE_FRAME_BYTE_NUM-1)/ZJ_SEND_FILE_ONE_FRAME_BYTE_NUM;

        local_zj_asdu14_a.type = 0x0e;
        local_zj_asdu14_a.vsq = IEC103_VSQ;
        local_zj_asdu14_a.cot = 0;
        local_zj_asdu14_a.com_addr = 1;
        local_zj_asdu14_a.fun = 0xff;
        local_zj_asdu14_a.inf = 0;
        local_zj_asdu14_a.rii = asdu->rii;
        for(i=0;i<need_send_frame_num;i++)
        {
            if( i!=(need_send_frame_num-1) )
                local_zj_asdu14_a.cont = 1;
            else
                local_zj_asdu14_a.cont = 0;

            send_file_pos = local_file_pos+i*ZJ_SEND_FILE_ONE_FRAME_BYTE_NUM;
            local_zj_asdu14_a.file_pos[0] = LLSB(send_file_pos);
            local_zj_asdu14_a.file_pos[1] = LNLSB(send_file_pos);
            local_zj_asdu14_a.file_pos[2] = LNMSB(send_file_pos);
            local_zj_asdu14_a.file_pos[3] = LMSB(send_file_pos);

            buf_size = 0;
            memcpy(temp_buf+buf_size,&local_zj_asdu14_a,sizeof(ZJ_ASDU14_A));
            buf_size += sizeof(ZJ_ASDU14_A);

            if( i!=(need_send_frame_num-1) )
                send_frame_size = ZJ_SEND_FILE_ONE_FRAME_BYTE_NUM;
            else
                send_frame_size = need_send_size%ZJ_SEND_FILE_ONE_FRAME_BYTE_NUM;
            memcpy(temp_buf+buf_size,p_temp_buf+send_file_pos,send_frame_size);
            buf_size += send_frame_size;

            addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
        }
    }

    free(p_temp_buf);
    p_temp_buf = NULL;

    return 0;
}

// 召唤文件列表--响应召唤上送录波文件列表内容
int zjGetComtradeFileList(APP103 *dp,ZJ_ASDU15 *asdu)
{
    static char temp_buf[1200];
    int buf_size=0,file_name_length;
    int i;
    ZJ_ASDU16_A local_zj_asdu16_a;
    ZJ_ASDU16_B local_zj_asdu16_b;
    unsigned long long local_long_start_us,local_long_end_us;
    unsigned long long local_long_rpt_us;
    WAVE_CONTENT *p_wave_content;
    Uint16 list_num=0;
    Uint16 start_addr,wave_addr;
    Uint16 local_ms;
    struct tm local_tm;
    time_t local_time_t;
    struct timeval start_timeval,end_timeval;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;
    char local_buf[256];

//    PRINT_TIP_IEC103("exec");
    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        start_addr = pIec103->sram_wave_file->header.wave_addr;
    else
        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                    &(pIec103->sram_wave_file->header.wave_num-1);

    // 开始时间
    local_ms = (asdu->start_time.ms_h<<8) | asdu->start_time.ms_l;
    local_tm.tm_sec = (local_ms/1000);
    local_tm.tm_min = asdu->start_time.minu&0x3f;
    local_tm.tm_hour = asdu->start_time.hour&0x1f;
    local_tm.tm_mday = asdu->start_time.date&0x1f;
    local_tm.tm_mon = (asdu->start_time.month&0x0f) - 1;
//  local_tm.tm_year = (asdu->start_time.year&0x7f) + 100;
    if (asdu->start_time.year <= 37)     // 2000~2037
    {
        local_tm.tm_year = asdu->start_time.year + 100;
    }
    else if ((asdu->start_time.year >= 70) && (asdu->start_time.year <= 99))     // 1970~1999
    {
        local_tm.tm_year = asdu->start_time.year;
    }
    else                            // 其它年份均视为2037
    {
        local_tm.tm_year = 137;
    }
    
    start_timeval.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    start_timeval.tv_usec = local_ms%1000*1000;

    // 结束时间
    local_ms = (asdu->end_time.ms_h<<8) | asdu->end_time.ms_l;
    local_tm.tm_sec = (local_ms/1000);
    local_tm.tm_min = asdu->end_time.minu&0x3f;
    local_tm.tm_hour = asdu->end_time.hour&0x1f;
    local_tm.tm_mday = asdu->end_time.date&0x1f;
    local_tm.tm_mon = (asdu->end_time.month&0x0f) - 1;
//  local_tm.tm_year = (asdu->end_time.year&0x7f) + 100;
    if (asdu->end_time.year <= 37)     // 2000~2037
    {
        local_tm.tm_year = asdu->end_time.year + 100;
    }
    else if ((asdu->end_time.year >= 70) && (asdu->end_time.year <= 99))     // 1970~1999
    {
        local_tm.tm_year = asdu->end_time.year;
    }
    else                            // 其它年份均视为2037
    {
        local_tm.tm_year = 137;
    }

    end_timeval.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    end_timeval.tv_usec = local_ms%1000*1000;

    local_long_start_us = ((unsigned long long)start_timeval.tv_sec)*1000000 + start_timeval.tv_usec;
    local_long_end_us = ((unsigned long long)end_timeval.tv_sec)*1000000 + end_timeval.tv_usec;


    local_zj_asdu16_a.type = 0x10;
    local_zj_asdu16_a.vsq = IEC103_VSQ;
    local_zj_asdu16_a.cot = 0;
    local_zj_asdu16_a.com_addr = 1;
    local_zj_asdu16_a.fun = 0xFF;
    local_zj_asdu16_a.inf = 0;
    local_zj_asdu16_a.rii = asdu->rii;
//    local_zj_asdu16_a.cont = 1;
    local_zj_asdu16_a.start_time = asdu->start_time;
    local_zj_asdu16_a.end_time = asdu->end_time;
    local_zj_asdu16_a.cont = 0;
    local_zj_asdu16_a.file_num_l = 0;
    local_zj_asdu16_a.file_num_h = 0;

    // 由旧到新上送文件名
    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
    {
        wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
        p_wave_content = &pIec103->sram_wave_file->content[wave_addr];
        local_comtrade_time_s = p_wave_content->nof_trig_time_s;
        local_comtrade_time_us = p_wave_content->nof_trig_time_ms * 1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

        local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

        if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
        {
            if(list_num==0)
            {
                buf_size = 0;
                local_zj_asdu16_a.file_num_l = 0;
                local_zj_asdu16_a.file_num_h = 0;
                local_zj_asdu16_a.cont = 0;
                memcpy(temp_buf+buf_size,&local_zj_asdu16_a,sizeof(ZJ_ASDU16_A));
                buf_size += sizeof(ZJ_ASDU16_A);
            }

            local_time_t = p_wave_content->nof_trig_time_s;
            localtime_r(&local_time_t, &local_tm);
            local_ms = local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms;

            // 波形上送格式 YYYYMMDDHHMMSSmmmXX   ,其中XX为CPU号
            sprintf(local_buf,"%04d%02d%02d%02d%02d%02d%03d%02d"
                             ,local_tm.tm_year+1900
                             ,local_tm.tm_mon+1
                             ,local_tm.tm_mday
                             ,local_tm.tm_hour
                             ,local_tm.tm_min
                             ,local_ms/1000
                             ,local_ms%1000
                             ,1); // CPU号
            file_name_length = strlen(local_buf);
            memcpy(local_zj_asdu16_b.file_name,local_buf,file_name_length);
            if(file_name_length<40)
                memset(&local_zj_asdu16_b.file_name[file_name_length],0,40-file_name_length);

            local_zj_asdu16_b.fault_time.ms_l = LSB(local_ms);
            local_zj_asdu16_b.fault_time.ms_h = MSB(local_ms);
            local_zj_asdu16_b.fault_time.minu = local_tm.tm_min;
            local_zj_asdu16_b.fault_time.hour = local_tm.tm_hour;
            local_zj_asdu16_b.fault_time.date = local_tm.tm_mday;
            local_zj_asdu16_b.fault_time.month = local_tm.tm_mon+1;
            if(local_tm.tm_year >= 100)
            {
                local_zj_asdu16_b.fault_time.year = local_tm.tm_year-100;
            }
            else
            {
                local_zj_asdu16_b.fault_time.year = local_tm.tm_year;
            }
            memcpy(temp_buf+buf_size,&local_zj_asdu16_b,sizeof(ZJ_ASDU16_B));
            buf_size += sizeof(ZJ_ASDU16_B);

            list_num++;

            if(list_num>=16)
            {
                local_zj_asdu16_a.file_num_l = LSB(list_num);
                local_zj_asdu16_a.file_num_h = MSB(list_num);
                local_zj_asdu16_a.cont = 1;

                memcpy(temp_buf+0,&local_zj_asdu16_a,sizeof(ZJ_ASDU16_A));
                addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
                list_num = 0;
            }
        }
    }

    // 发送list_num<16的最后一帧
    local_zj_asdu16_a.cont = 0;
    local_zj_asdu16_a.file_num_l = LSB(list_num);
    local_zj_asdu16_a.file_num_h = MSB(list_num);
    memcpy(temp_buf+0,&local_zj_asdu16_a,sizeof(ZJ_ASDU16_A));
    if(list_num==0)
        buf_size = sizeof(ZJ_ASDU16_A);
    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

//    PRINT_TIP_IEC103("buf_size=%d,list_num=%d",buf_size,list_num);

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: zjSponSendEventPickupInit
//      Input:
//     Output:
//     Return: int: 函数执行情况
//Description: 发送启动变位的初始状态报文。浙江103应用
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     LiuWei       2012-07-10 11:00           create
//--------------------------------------------------------------------------------
int zjSponSendEventPickupInit(APP103 *dp, WAVE_CONTENT *p_wave_content, Uint8 rpt_type)
{
    ZJ_PICKUP_CHG_ASDU10 local_zj_pickup_chg_asdu10;
    ZJ_DATATYPE119 *p_local_zj_datatype119;
    ZJ_PICKUP_CHG_DATATYPE23 *p_local_pickup_chg_23;
    Uint16 rpt_num,lv_bin8_size,byte_index,bit_index;
    char path_name[128],rpt_name[NAME_STRING_LEN],wavebin_name[NAME_STRING_LEN],err_flag=0;
    FILE *fp;
    Uint8 *p_fun_value=NULL,*p_inf_value=NULL,*p_rpt_value=NULL;
    Uint16 *p_gin_value=NULL;
    int i,j,m,ret_val;
    //DESCRIPTION** pp_signal_desc; // 消除cgel not used告警
    REFPARAMETER* p_refer_table;
    Uint8 *p_ctrl_value;
    SUB_FILE_HEADER subfile_header;

    if(rpt_type == RPT_SELFSUPERV)
    {
        rpt_num = pIec103->selfsuperv_ctrl_num;
    }
    else if(rpt_type == RPT_BINCHG)
    {
        rpt_num = pIec103->binchg_ctrl_num;
    }
    else
    {
        return NORMAL_ERROR;
    }
       
    if( (rpt_num == 0) || (pIec103->wave_bin_user_ctrl_num == 0) )
    {
        return NORMAL_SUCCESS;
    }

    lv_bin8_size = ((pIec103->wave_bin_user_ctrl_num + 15) / 16) * 2;
    
    // 收集报文启动初始状态值的存储缓存
    p_rpt_value = (Uint8 *)calloc(lv_bin8_size, sizeof(Uint8));
    if(p_rpt_value == NULL)
    {
        return NORMAL_ERROR;
    }

    // 此后必须保证p_rpt_value被正确free
    sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"CMP");
    fp = fopen(path_name,"rb");
    if(fp==NULL)
    {
        PRINT_ERR_IEC103("nflash open failed,file name is %s",path_name);
        err_flag = 1;
    }
    else
    {
        ret_val = getSubFileHeader(fp, SUB_FILE_INDEX_PSV, &subfile_header);
        if(ret_val == NORMAL_ERROR)
        {
            PRINT_ERR_IEC103("get header of subfile(\"PSV\") failed, file_name=\"%s\"", p_wave_content->wave_file_name);
            err_flag = 1;
        }
        else
        {
            if( subfile_header.file_length != lv_bin8_size )
            {
                PRINT_ERR_IEC103("subfile_length(=%ld) != bin8_size(=%d), file_name=\"%s\""
                            ,subfile_header.file_length
                            ,lv_bin8_size
                            ,p_wave_content->wave_file_name);
                err_flag = 1;
            }
            else
            {        
                ret_val = getSubFileContent(fp, subfile_header, (char*)p_rpt_value);
                if(ret_val == NORMAL_ERROR)
                {
                    PRINT_ERR_IEC103("get content of subfile(\"PSV\") failed, file_name=\"%s\"", p_wave_content->wave_file_name);
                    err_flag = 1;
                }
            }
        }
        
        fclose(fp);
    }
    if(err_flag)
    {
        free(p_rpt_value);
        p_rpt_value = NULL;
        return NORMAL_ERROR;
    }

    if(rpt_type==RPT_SELFSUPERV)
    {
        p_refer_table = pIec103->selfsuperv_refer_table;
        p_ctrl_value = pIec103->p_selfsuperv_ctrl_value;
        //pp_signal_desc = pIec103->selfsuperv_description; // 消除cgel not used告警
        p_fun_value = pIec103->p_selfsuperv_fun_value;
        p_inf_value = pIec103->p_selfsuperv_inf_value;
        p_gin_value = pIec103->p_selfsuperv_gin_value;
    }
    else
    {
        p_refer_table = pIec103->binchg_refer_table;
        p_ctrl_value = pIec103->p_binchg_ctrl_value;
        //pp_signal_desc = pIec103->binchg_description; // 消除cgel not used告警
        p_fun_value = pIec103->p_binchg_fun_value;
        p_inf_value = pIec103->p_binchg_inf_value;
        p_gin_value = pIec103->p_pickup_binchg_gin_value;
    }

    local_zj_pickup_chg_asdu10.type = 0x0a;
    local_zj_pickup_chg_asdu10.vsq = IEC103_VSQ;
    local_zj_pickup_chg_asdu10.cot = 0x01;
    local_zj_pickup_chg_asdu10.com_addr = 1;
    local_zj_pickup_chg_asdu10.fun = 0xfe;
    local_zj_pickup_chg_asdu10.inf = 0xf1;
    local_zj_pickup_chg_asdu10.rii = 0xfb;
    local_zj_pickup_chg_asdu10.ngd = 0x81;
    local_zj_pickup_chg_asdu10.kod = 0x01;
    local_zj_pickup_chg_asdu10.type_23 = 0x17;
    local_zj_pickup_chg_asdu10.size_23 = sizeof(ZJ_PICKUP_CHG_DATATYPE23);
    local_zj_pickup_chg_asdu10.num_23 = 0x01;

    p_local_pickup_chg_23 = &local_zj_pickup_chg_asdu10.pickup_chg;
    p_local_pickup_chg_23->type_17 = 0x11;
    p_local_pickup_chg_23->size_17 = 0x02;
    p_local_pickup_chg_23->num_17 = 0x01;
    p_local_pickup_chg_23->type_119 = 119;
    p_local_pickup_chg_23->size_119 = sizeof(ZJ_DATATYPE119);
    p_local_pickup_chg_23->num_119 = 1;

    p_local_zj_datatype119 = &p_local_pickup_chg_23->gid_119;
    p_local_zj_datatype119->ret[0] = 0;
    p_local_zj_datatype119->ret[1] = 0;
    p_local_zj_datatype119->fan[0] = LSB(p_wave_content->wave_fan[0].fan);
    p_local_zj_datatype119->fan[1] = MSB(p_wave_content->wave_fan[0].fan);
    p_local_zj_datatype119->sin = 0;
        
    p_local_pickup_chg_23->type_3_nof = 3;
    p_local_pickup_chg_23->size_3_nof = 2;
    p_local_pickup_chg_23->num_3_nof = 1;    
    p_local_pickup_chg_23->gid_3_nof[0] = LSB(p_wave_content->nof);
    p_local_pickup_chg_23->gid_3_nof[1] = MSB(p_wave_content->nof);

    for(i=0; i<p_refer_table->num; i++)
    {
        if(p_ctrl_value[i] == 0) continue;
        if(getSignalName(p_refer_table->item[i], rpt_name) < 0) continue;
        
        for(j=0,m=0; j<pIec103->wave_bin_user_refer_table->num; j++)
        {
            if(pIec103->p_wave_bin_ctrl_value[j]) m++;
            else continue;

            if(getSignalName(pIec103->wave_bin_user_refer_table->item[j], wavebin_name) < 0) continue;
        
            if(strcmp(wavebin_name, rpt_name) == 0)
            {
                local_zj_pickup_chg_asdu10.gin[0] = LSB(p_gin_value[i]);
                local_zj_pickup_chg_asdu10.gin[1] = MSB(p_gin_value[i]);                

                p_local_pickup_chg_23->gid_17[0] = p_fun_value[i];
                p_local_pickup_chg_23->gid_17[1] = p_inf_value[i];
                
                byte_index = (m - 1) >> 3;
                bit_index = (m - 1) & 0x07;
                p_local_zj_datatype119->dpi = ((p_rpt_value[byte_index] >> bit_index) & 0x01) + 1;

//                PRINT_TIP_IEC103("119i gin=0x%04X,fun=%d,inf=%d,dpi=%d,ret=0ms,fan=%d,name=%s,m=%d"
//                            ,p_gin_value[i]
//                            ,p_fun_value[i]
//                            ,p_inf_value[i]
//                            ,p_local_zj_datatype119->dpi
//                            ,p_wave_content->wave_fan[0].fan
//                            ,descDesc(pp_signal_desc[i],0)
//                            ,m);
        
                addL1ListBufWithCheck(dp,(char*)&local_zj_pickup_chg_asdu10,FUNSOE,(int)sizeof(ZJ_PICKUP_CHG_ASDU10));
            }
        }
    }

    free(p_rpt_value);
    p_rpt_value = NULL;

    return NORMAL_SUCCESS;
}


// int zjSponSendEventPickupChg(APP103 *dp,WAVE_CONTENT *p_wave_content,Uint8 rpt_type,Uint32 pickup_time_val_s,Uint16 pickup_time_val_ms)
int zjSponSendEventPickupChg(APP103 *dp,WAVE_CONTENT *p_wave_content,Uint8 rpt_type,Uint32 pickup_htm_tics)
{
    ZJ_PICKUP_CHG_ASDU10 local_zj_pickup_chg_asdu10;
    ZJ_DATATYPE119 *p_local_zj_datatype119;
    ZJ_PICKUP_CHG_DATATYPE23 *p_local_pickup_chg_23;
    Uint16 fault_rpt_num;
    char path_name[128],err_flag=0;
    FILE *fp;
    Uint16 local_uint16_rt,max_item_num=0;
    EVENT_CONTENT *p_event_rpt=NULL;
    Uint8 *p_fun_value=0,*p_inf_value=0,subfile_index;
    Uint16 *p_gin_value=0;
    Uint8 *p_ctrl_value;
    int i,ret_val;
    SUB_FILE_HEADER subfile_header;
//    Uint32 new_time_val_s;
//    Uint16 new_time_val_ms;

    if(rpt_type==RPT_SELFSUPERV)
    {
        fault_rpt_num = (p_wave_content->selfsuperv_end-p_wave_content->selfsuperv_start)
                       &(pIec103->sram_selfsuperv_file->header.rpt_num-1);
        subfile_index = SUB_FILE_INDEX_SEL;
    }
    else
    {
        fault_rpt_num = (p_wave_content->binchg_end-p_wave_content->binchg_start)
                       &(pIec103->sram_binchg_file->header.rpt_num-1);
        subfile_index = SUB_FILE_INDEX_BIN;
    }
    if(fault_rpt_num)
    {
        p_event_rpt = (EVENT_CONTENT *)calloc(fault_rpt_num,sizeof(EVENT_CONTENT));
        if(p_event_rpt==NULL) return -1;

        // 此后必须保证p_fault_rpt被正确free
        sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"CMP");
        fp = fopen(path_name,"rb");
        if(fp==NULL)
        {
            PRINT_ERR_IEC103("nflash file(\"%s\") open failed", path_name);
            err_flag = 1;
        }
        else
        {
            ret_val = getSubFileHeader(fp, subfile_index, &subfile_header);
            if(ret_val == NORMAL_ERROR)
            {               
                PRINT_ERR_IEC103("get subfile header of file(\"%s\"), subfile_index=%d", path_name, subfile_index);
                err_flag = 1;
            }
            else
            {
                if( subfile_header.file_length != (fault_rpt_num * sizeof(EVENT_CONTENT)) )
                {
                    PRINT_ERR_IEC103("subfile_length(=%ld) != rpt_num(=%d) * sizeof(EVENT_CONTENT), file_name=\"%s\", subfile_index=%d"
                                ,subfile_header.file_length
                                ,fault_rpt_num
                                ,path_name
                                ,subfile_index);
                    err_flag = 1;
                }
                else
                {        
                    ret_val = getSubFileContent(fp, subfile_header, (char*)p_event_rpt);
                    if(ret_val == NORMAL_ERROR)
                    {
                        PRINT_ERR_IEC103("get subfile content of file(\"%s\") failed, subfile_index=%d", path_name, subfile_index);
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
        return 0;

    if(rpt_type==RPT_SELFSUPERV)
    {
        p_fun_value = pIec103->p_selfsuperv_fun_value;
        p_inf_value = pIec103->p_selfsuperv_inf_value;
        p_gin_value = pIec103->p_selfsuperv_gin_value;
        p_ctrl_value = pIec103->p_selfsuperv_ctrl_value;
        max_item_num = pIec103->selfsuperv_refer_table->num;
    }
    else
    {
        p_fun_value = pIec103->p_binchg_fun_value;
        p_inf_value = pIec103->p_binchg_inf_value;
        p_gin_value = pIec103->p_pickup_binchg_gin_value;
        p_ctrl_value = pIec103->p_binchg_ctrl_value;
        max_item_num = pIec103->binchg_refer_table->num;
    }

    local_zj_pickup_chg_asdu10.type = 0x0a;
    local_zj_pickup_chg_asdu10.vsq = IEC103_VSQ;
    local_zj_pickup_chg_asdu10.cot = 0x01;
    local_zj_pickup_chg_asdu10.com_addr = 1;
    local_zj_pickup_chg_asdu10.fun = 0xfe;
    local_zj_pickup_chg_asdu10.inf = 0xf1;
    local_zj_pickup_chg_asdu10.rii = 0xfb;
    local_zj_pickup_chg_asdu10.kod = 0x01;
    local_zj_pickup_chg_asdu10.type_23 = 0x17;
    local_zj_pickup_chg_asdu10.size_23 = sizeof(ZJ_PICKUP_CHG_DATATYPE23);
    local_zj_pickup_chg_asdu10.num_23 = 0x01;

    p_local_pickup_chg_23 = &local_zj_pickup_chg_asdu10.pickup_chg;
    p_local_pickup_chg_23->type_17 = 0x11;
    p_local_pickup_chg_23->size_17 = 0x02;
    p_local_pickup_chg_23->num_17 = 0x01;
    p_local_pickup_chg_23->type_119 = 119;
    p_local_pickup_chg_23->size_119 = sizeof(ZJ_DATATYPE119);
    p_local_pickup_chg_23->num_119 = 1;

    p_local_zj_datatype119 = &p_local_pickup_chg_23->gid_119;

    p_local_pickup_chg_23->type_3_nof = 3;
    p_local_pickup_chg_23->size_3_nof = 2;
    p_local_pickup_chg_23->num_3_nof = 1;

    for(i=0;i<fault_rpt_num;i++)
    {
        // 形成七个八位位组时间
//        new_time_val_s  = p_event_rpt[i].rpt_time_s;
//        new_time_val_ms = p_event_rpt[i].rpt_time_ms;
        // 计算相对时间
//        local_uint16_rt = (new_time_val_s-pickup_time_val_s)*1000
//                         +(new_time_val_ms-pickup_time_val_ms);
        
        if (p_event_rpt[i].item_index >= max_item_num) continue;        // 防错处理
        if(p_ctrl_value[p_event_rpt[i].item_index] == 0) continue;
        
        local_uint16_rt = htmTicksToMs(pickup_htm_tics, p_event_rpt[i].current_htm_tics);
        
        local_zj_pickup_chg_asdu10.ngd = 1;        
        if(i!=(fault_rpt_num-1))
            local_zj_pickup_chg_asdu10.ngd |= 0x80;

        local_zj_pickup_chg_asdu10.gin[0] = LSB(p_gin_value[p_event_rpt[i].item_index]);
        local_zj_pickup_chg_asdu10.gin[1] = MSB(p_gin_value[p_event_rpt[i].item_index]);

        p_local_pickup_chg_23->gid_17[0] = p_fun_value[p_event_rpt[i].item_index];
        p_local_pickup_chg_23->gid_17[1] = p_inf_value[p_event_rpt[i].item_index];

        p_local_zj_datatype119->dpi = (p_event_rpt[i].value&0x01)+1;
        p_local_zj_datatype119->ret[0] = LSB(local_uint16_rt);
        p_local_zj_datatype119->ret[1] = MSB(local_uint16_rt);
        p_local_zj_datatype119->fan[0] = LSB(p_event_rpt[i].fan);
        p_local_zj_datatype119->fan[1] = MSB(p_event_rpt[i].fan);
        p_local_zj_datatype119->sin = 0;

        p_local_pickup_chg_23->gid_3_nof[0] = LSB(p_wave_content->nof);
        p_local_pickup_chg_23->gid_3_nof[1] = MSB(p_wave_content->nof);

//        PRINT_TIP_IEC103("119 gin=0x%04X,fun=%d,inf=%d,dpi=%d,ret=%dms,fan=%d,name=%s"
//                    ,p_gin_value[p_event_rpt[i].item_index]
//                    ,p_local_pickup_chg_23->gid_17[0]
//                    ,p_local_pickup_chg_23->gid_17[1]
//                    ,p_local_zj_datatype119->dpi
//                    ,local_uint16_rt
//                    ,p_event_rpt[i].fan
//                    ,descDesc(pIec103->binchg_description[p_event_rpt[i].item_index],0));

        addL1ListBufWithCheck(dp,(char*)&local_zj_pickup_chg_asdu10,FUNSOE,(int)sizeof(ZJ_PICKUP_CHG_ASDU10));
    }

    free(p_event_rpt);
    p_event_rpt = NULL;

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: zjSponSendEventFaultInfo
//      Input:
//     Output:
//     Return: int: 函数执行情况
//Description: 浙江规约上送报告
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-04-19 15:30   应用到Omap平台上字节序处理
//   YanDengxue     2010-12-21 18:00   故障信息条目从HDR文件中取,对应的条目号为fault_info引用表有效条目索引
//                                     去除fault_info_valid,由HDR返回结果决定fault_info是否有效
//--------------------------------------------------------------------------------
int zjSponSendEventFaultInfo(APP103 *dp,WAVE_CONTENT *p_wave_content)
{
    int i,j,value_len;
    int32 lv_index;
    int32 lv_item_index;
    ZJ_FAULT_INFO_ASDU10 zj_fault_info_asdu10;
    ZJ_FAULT_INFO_DATATYPE23 *p_local_fault_info_23;
    Uint16 local_fan;
    double local_double_value;
    float local_float_value;
    char local_buf[64],*p_format;
    Uint32 const *lv_p_data;
    HDR_FAULTINFO *lv_p_hdr_fault_info=NULL;

    if(pIec103->fault_info_ctrl_num == 0) return 0;            // 未配置故障信息时直接返回

    if(p_wave_content->history_fault_info_flag) return 0;      // houxd add, 2015-06-18 故障信息CRC不通过即不解析

    lv_p_hdr_fault_info = malloc(sizeof(HDR_FAULTINFO) + sizeof(FAULT_ITEM) * (pIec103->fault_info_refer_table->num - 1));
    if (NULL == lv_p_hdr_fault_info)
    {
        PRINT_ERR_IEC103("lv_p_hdr_fault_info calloc failed");
        return -1;
    }
    lv_p_hdr_fault_info->max_num = pIec103->fault_info_refer_table->num;

    if (faultInfoFromHDR(p_wave_content->wave_file_name, NULL, lv_p_hdr_fault_info, NULL, pIec103->fault_info_description, pIec103->language_type, pIec103->device_type_id, FIPF_IEC103)==0)
    {
        if (lv_p_hdr_fault_info != NULL)
        {
            free(lv_p_hdr_fault_info);
            lv_p_hdr_fault_info = NULL;
        }
        return 0;                                              // houxd add, 2015-06-18 故障信息CRC不通过即不解析
    }

    if (0 == lv_p_hdr_fault_info->item_num)
    {
        if (lv_p_hdr_fault_info != NULL)
        {
            free(lv_p_hdr_fault_info);
            lv_p_hdr_fault_info = NULL;
        }
        return 0;
    }
    
    zj_fault_info_asdu10.type = 0x0a;
    zj_fault_info_asdu10.vsq = IEC103_VSQ;
    zj_fault_info_asdu10.cot = 0x01;
    zj_fault_info_asdu10.com_addr = 1;
    zj_fault_info_asdu10.fun = 0xfe;
    zj_fault_info_asdu10.inf = 0xf1;
    zj_fault_info_asdu10.rii = 0xfd;
    zj_fault_info_asdu10.kod = 0x01;
    zj_fault_info_asdu10.type_23 = 0x17;
    zj_fault_info_asdu10.num_23 = 1;

    p_local_fault_info_23 = &zj_fault_info_asdu10.fault_info;
    
    p_local_fault_info_23->type_3_fan = 3;
    p_local_fault_info_23->size_3_fan = 2;
    p_local_fault_info_23->num_3_fan = 1;
    p_local_fault_info_23->type_3_nof = 3;
    p_local_fault_info_23->size_3_nof = 2;
    p_local_fault_info_23->num_3_nof = 1;
    p_local_fault_info_23->num_fault = 1;    

    for (i = 0; i < lv_p_hdr_fault_info->item_num; i++)
    {
        lv_item_index = lv_p_hdr_fault_info->items[i].ref_index;
        if (lv_item_index >= pIec103->fault_info_refer_table->num) continue;     // 防错处理
        if (pIec103->p_fault_info_ctrl_value[lv_item_index]==0) continue;
        
        local_fan = p_wave_content->wave_fan[0].fan;

        p_local_fault_info_23->gid_3_fan[0] = LSB(local_fan);
        p_local_fault_info_23->gid_3_fan[1] = MSB(local_fan);
        p_local_fault_info_23->gid_3_nof[0] = LSB(p_wave_content->nof);
        p_local_fault_info_23->gid_3_nof[1] = MSB(p_wave_content->nof);
        
        zj_fault_info_asdu10.ngd = 1;
        if ((i+1) != lv_p_hdr_fault_info->item_num)       // 判断是否需要设置后续数据帧标志
        {
            zj_fault_info_asdu10.ngd |= 0x80;
        }

        zj_fault_info_asdu10.gin[0] = LSB(pIec103->p_fault_info_gin_value[lv_item_index]);
        zj_fault_info_asdu10.gin[1] = MSB(pIec103->p_fault_info_gin_value[lv_item_index]);
        
        p_format = pIec103->fault_info_description[lv_item_index]->format;

        // houxd add, 2015-06-18 由于history_fault_info_flag没有涉及单位和格式，所以要特殊处理
        if ((strcmp(lv_p_hdr_fault_info->items[i].format,p_format)!=0) 
            || (strcmp(lv_p_hdr_fault_info->items[i].uint,pIec103->fault_info_description[lv_item_index]->unit)!=0))
        {
            continue;
        }
        
        if(strchr(p_format, 's') != NULL)
        {
            p_local_fault_info_23->type_fault = 1;
            
            if(pIec103->fault_info_description[lv_item_index]->list_num > 0)
            {
                // 枚举字符串
                value_len = strlen(lv_p_hdr_fault_info->items[i].value);
                if(value_len > 63) value_len = 63;
                strncpy((char *)p_local_fault_info_23->gid_fault, lv_p_hdr_fault_info->items[i].value, value_len);
                p_local_fault_info_23->gid_fault[value_len++] = '\0';
                
                p_local_fault_info_23->size_fault = value_len;
                zj_fault_info_asdu10.size_23 = sizeof(ZJ_FAULT_INFO_DATATYPE23) - 64 + value_len;
                
                addL1ListBufWithCheck(dp,(char*)&zj_fault_info_asdu10,FUNSOE,sizeof(ZJ_FAULT_INFO_ASDU10) - 64 + value_len);                
            }
            else
            {   
                // 故障相别
                lv_index = 0;
                if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'L'))
                {
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, '1'))
                    {
                        local_buf[lv_index++] = 'A';
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, '2'))
                    {
                        local_buf[lv_index++] = 'B';
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, '3'))
                    {
                        local_buf[lv_index++] = 'C';
                    }
                }
                else
                {
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'A'))
                    {
                        local_buf[lv_index++] = 'A';
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'B'))
                    {
                        local_buf[lv_index++] = 'B';
                    }
                    if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'C'))
                    {
                        local_buf[lv_index++] = 'C';
                    }
                }
                if (NULL != strchr(lv_p_hdr_fault_info->items[i].value, 'N'))
                {
                    local_buf[lv_index++] = 'N';
                }
                local_buf[lv_index++] = '\0';
                
                p_local_fault_info_23->size_fault = lv_index;                    
                memcpy(p_local_fault_info_23->gid_fault, local_buf, lv_index);

                zj_fault_info_asdu10.size_23 = sizeof(ZJ_FAULT_INFO_DATATYPE23) - 64 + lv_index;                
                addL1ListBufWithCheck(dp,(char*)&zj_fault_info_asdu10,FUNSOE,sizeof(ZJ_FAULT_INFO_ASDU10) - 64 + lv_index);
            }
        }
        // 数值型故障信息
        else if( (strchr(p_format, 'f') != NULL)
              || (strchr(p_format, 'u') != NULL)
              || (strchr(p_format, 'd') != NULL) )
        {
            p_local_fault_info_23->type_fault = 7;
            p_local_fault_info_23->size_fault = 4;
            
            // float直接输出
            if(strchr(p_format, 'f') != NULL)
            {
                local_double_value = atof(lv_p_hdr_fault_info->items[i].value);
            }
            // 非float数需转换成整形
            else
            {
                local_double_value = atol(lv_p_hdr_fault_info->items[i].value);
            }

            local_float_value = local_double_value;
            lv_p_data = (Uint32 const *)(&local_float_value);
            for (j = 0; j < 4; j++)
            {
                p_local_fault_info_23->gid_fault[j] = ((*lv_p_data) >> (8 * j)) & 0xff;// *((char*)(&local_float_value)+4-1-j);
            }
            
            zj_fault_info_asdu10.size_23 = sizeof(ZJ_FAULT_INFO_DATATYPE23) - 60;
            addL1ListBufWithCheck(dp,(char*)&zj_fault_info_asdu10,FUNSOE,sizeof(ZJ_FAULT_INFO_ASDU10) - 60);
        }
        // 其它故障信息按字符串处理
        else
        {
            p_local_fault_info_23->type_fault = 1;
            
            value_len = strlen(lv_p_hdr_fault_info->items[i].value);
            if(value_len > 63) value_len = 63;
            strncpy((char *)p_local_fault_info_23->gid_fault, lv_p_hdr_fault_info->items[i].value, value_len);
            p_local_fault_info_23->gid_fault[value_len++] = '\0';
            
            p_local_fault_info_23->size_fault = value_len;
            zj_fault_info_asdu10.size_23 = sizeof(ZJ_FAULT_INFO_DATATYPE23) - 64 + value_len;            
            addL1ListBufWithCheck(dp,(char*)&zj_fault_info_asdu10,FUNSOE,sizeof(ZJ_FAULT_INFO_ASDU10) - 64 + value_len);    
        }            
    }
    
    if (lv_p_hdr_fault_info != NULL)
    {
        free(lv_p_hdr_fault_info);
        lv_p_hdr_fault_info = NULL;
    }

    return 0;
}

int zjSponSendEventPrintPage(APP103 *dp,WAVE_CONTENT *p_wave_content)
{
    static char temp_buf[1600];
    int buf_size=0,i,j;
    Uint16 local_fan;
    
    local_fan = p_wave_content->wave_fan[0].fan;
    
    temp_buf[buf_size++] = 0x0a;
    temp_buf[buf_size++] = IEC103_VSQ;
    temp_buf[buf_size++] = 0x01;    // cot
    temp_buf[buf_size++] = 1; // addr
    temp_buf[buf_size++] = 0xfe; // fun
    temp_buf[buf_size++] = 0xf1; // inf
    temp_buf[buf_size++] = 0xfa; // rii
    if(pIec103->wave_pulse_refer_table->num && pIec103->wave_title_refer_table->num)
        temp_buf[buf_size++] = pIec103->wave_title_refer_table->num; // ngd
    else
        temp_buf[buf_size++] = 0; // ngd

    if(pIec103->wave_pulse_refer_table->num && pIec103->wave_title_refer_table->num)
    {
        for(i=0;i<pIec103->wave_title_refer_table->num;i++)
        {
            temp_buf[buf_size++] = LSB(pIec103->p_print_page_gin_value[i]); // gin_l
            temp_buf[buf_size++] = MSB(pIec103->p_print_page_gin_value[i]);  // gin_h
            temp_buf[buf_size++] = 0x01; // kod
            temp_buf[buf_size++] = 0x17; // type
            temp_buf[buf_size++] = 5+5+3+pIec103->each_page_pulse_num[i]+3+pIec103->each_page_analog_num[i]; // size
            temp_buf[buf_size++] = 0x01; // num
        
            temp_buf[buf_size++] = 0x03;
            temp_buf[buf_size++] = 0x02;
            temp_buf[buf_size++] = 0x01;
            temp_buf[buf_size++] = LSB(local_fan);
            temp_buf[buf_size++] = MSB(local_fan);
            
            temp_buf[buf_size++] = 0x03;
            temp_buf[buf_size++] = 0x02;
            temp_buf[buf_size++] = 0x01;
            temp_buf[buf_size++] = LSB(p_wave_content->nof);
            temp_buf[buf_size++] = MSB(p_wave_content->nof);
            
            temp_buf[buf_size++] = 0x03;
            temp_buf[buf_size++] = 0x01;
            temp_buf[buf_size++] = pIec103->each_page_pulse_num[i];
            for(j=0;j<pIec103->each_page_pulse_num[i];j++)
                temp_buf[buf_size++] = pIec103->p_each_page_pulse_offset[i][j]+1; // 由于COMTRADE序号从1开始
            
            temp_buf[buf_size++] = 0x03;
            temp_buf[buf_size++] = 0x01;
            temp_buf[buf_size++] = pIec103->each_page_analog_num[i];
            for(j=0;j<pIec103->each_page_analog_num[i];j++)
                temp_buf[buf_size++] = pIec103->p_each_page_analog_offset[i][j]+1; // 由于COMTRADE序号从1开始
        }
    }
    
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return 0;
}

// 发送动作报告
int zjSendEventTrip(APP103 *dp,Uint8 drawoff_trip,Uint8 is_spon,Uint16 rpt_no)
{
    ZJ_TRIP_ASDU10 local_zj_trip_asdu10;
    ZJ_DATATYPE120 *p_local_zj_datatype120;
    ZJ_TRIP_DATATYPE23 *p_local_trip_23;
    Uint16 fault_rpt_num;
    EVENT_CONTENT *p_event_rpt=NULL;
    char path_name[128],err_flag=0;
    FILE *fp;
    Uint16 local_uint16_rt;
//    Uint32 rt0_time_val_s;
    Uint16 rt0_time_val_ms;
//    Uint32 new_time_val_s;
//    Uint16 new_time_val_ms;
//    Uint32 pickup_time_val_s;
//    Uint16 pickup_time_val_ms;
    struct tm local_tm,local_tm0;
    time_t local_time_t,local_time_t0;
    Uint8 *p_fun_value=0,*p_inf_value=0;
    Uint16 *p_gin_value=0;
    int i,k,ret_val;
    Uint16 start_addr,wave_addr,rpt_addr=0;
    WAVE_CONTENT *p_wave_content=NULL;
    Uint32 pickup_htm_tics;
    SUB_FILE_HEADER subfile_header;

    if(dp->active==0) return -1; 
    
//    PRINT_TIP_IEC103("drawoff=%d,spon=%d\n",drawoff_trip,is_spon);
    if(drawoff_trip)
    {
        if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
            start_addr = pIec103->sram_wave_file->header.wave_addr;
        else
            start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                        &(pIec103->sram_wave_file->header.wave_num-1);

        // 由旧到新上送文件名
        for(k=0;k<pIec103->sram_wave_file->header.wave_gate;k++)
        {
            wave_addr = (start_addr+k)&(pIec103->sram_wave_file->header.wave_num-1);
            p_wave_content = &pIec103->sram_wave_file->content[wave_addr];
            if( p_wave_content->fault_rpt_no==rpt_no )
                break;
        }
        if(k==pIec103->sram_wave_file->header.wave_gate) return -1;

        fault_rpt_num = (p_wave_content->trip_end-p_wave_content->trip_start)
                       &(pIec103->sram_trip_file->header.rpt_num-1);

        // 录波起始时的htm_ticks
        pickup_htm_tics = p_wave_content->nof_triger_htm_ticks;
        
        if(fault_rpt_num)
        {
            p_event_rpt = (EVENT_CONTENT *)calloc(fault_rpt_num,sizeof(EVENT_CONTENT));
            if(p_event_rpt==NULL) return -1;

            // 此后必须保证p_fault_rpt被正确free
            sprintf(path_name,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"CMP");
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
                    PRINT_ERR_IEC103("get subfile(\"TRP\") header of file(\"%s\")", path_name);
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
            return 0;
//            tripPhaseNotSendProcess(local_loop_num,p_event_rpt);
    }
    // 条目动作报告
    else
    {
        if(pIec103->sram_trip_file->header.rpt_gate==pIec103->sram_trip_file->header.rpt_num)
            start_addr = pIec103->sram_trip_file->header.rpt_addr;
        else
            start_addr = (pIec103->sram_trip_file->header.rpt_addr-pIec103->sram_trip_file->header.rpt_gate)
                        &(pIec103->sram_trip_file->header.rpt_num-1);

        // 由旧到新上送
        for(k=0;k<pIec103->sram_trip_file->header.rpt_gate;k++)
        {
            rpt_addr = (start_addr+k)&(pIec103->sram_trip_file->header.rpt_num-1);
            if( pIec103->sram_trip_file->content[rpt_addr].rpt_item_no==rpt_no )
                break;
        }
        if(k==pIec103->sram_trip_file->header.rpt_gate) return -1;

        p_event_rpt = (EVENT_CONTENT *)calloc(1,sizeof(EVENT_CONTENT));
        if(p_event_rpt==NULL) return -1;

        memcpy(p_event_rpt,(const char*)&pIec103->sram_trip_file->content[rpt_addr],sizeof(EVENT_CONTENT));

        fault_rpt_num = 1;

        pickup_htm_tics = p_event_rpt[0].current_htm_tics;
    }

    p_fun_value = pIec103->p_trip_fun_value;
    p_inf_value = pIec103->p_trip_inf_value;
    p_gin_value = pIec103->p_protect_trip_gin_value;

    local_zj_trip_asdu10.type = 0x0a;
    local_zj_trip_asdu10.vsq = IEC103_VSQ;
    if(is_spon)
        local_zj_trip_asdu10.cot = 0x01;
    else
        local_zj_trip_asdu10.cot = 0x12; // 响应召唤故障历史信息
    local_zj_trip_asdu10.com_addr = 1;
    local_zj_trip_asdu10.fun = 0xfe;
    local_zj_trip_asdu10.inf = 0xf1;
    local_zj_trip_asdu10.rii = 0xfc;
    local_zj_trip_asdu10.kod = 0x01;
    local_zj_trip_asdu10.type_23 = 0x17;
    local_zj_trip_asdu10.size_23 = sizeof(ZJ_TRIP_DATATYPE23);
    local_zj_trip_asdu10.num_23 = 0x01;

    p_local_trip_23 = &local_zj_trip_asdu10.trip;
    p_local_trip_23->type_17 = 0x11;
    p_local_trip_23->size_17 = 0x02;
    p_local_trip_23->num_17 = 0x01;
    p_local_trip_23->type_120 = 120;
    p_local_trip_23->size_120 = sizeof(ZJ_DATATYPE120);
    p_local_trip_23->num_120 = 1;

    p_local_zj_datatype120 = &p_local_trip_23->gid_120;

    p_local_trip_23->type_3_nof = 3;
    p_local_trip_23->size_3_nof = 2;
    p_local_trip_23->num_3_nof = 1;

    p_local_trip_23->type_3_para = 3;
    p_local_trip_23->size_3_para = 2;
    p_local_trip_23->num_3_para = 1;
    p_local_trip_23->gid_3_para[0] = 0;
    p_local_trip_23->gid_3_para[1] = 0;

    // 保存启动时间以及NOF，用于启动变位计算相对时间
//    pickup_time_val_s  = p_event_rpt[0].rpt_time_s;
//    pickup_time_val_ms = p_event_rpt[0].rpt_time_ms;

    // 若是按次动作报文，则循环多次；按条动作报文及其他报文只循环一次
    for(i=0;i<fault_rpt_num;i++)
    {
//        // 动作相别转化,不上送
//        if( p_event_rpt[j].rpt_time.tv_sec==0xffffffff ) continue;
        if (p_event_rpt[i].item_index >= pIec103->trip_refer_table->num) continue;   // 防错处理
        if (pIec103->p_trip_ctrl_value[p_event_rpt[i].item_index]==0) continue;
		
        // 动作元件在103规约规定是 暂态性状态量 ，1->0时不上送
        if( (p_event_rpt[i].value&0x01)==0 )
            continue;
            
        // 形成七个八位位组时间
//        new_time_val_s  = p_event_rpt[i].rpt_time_s;
//        new_time_val_ms = p_event_rpt[i].rpt_time_ms;
//        rt0_time_val_s  = p_event_rpt[0].rpt_time_s;
        rt0_time_val_ms = p_event_rpt[0].rpt_time_ms;
        // 计算相对时间
//        local_uint16_rt = (new_time_val_s-rt0_time_val_s)*1000
//                         +(new_time_val_ms-rt0_time_val_ms);
//        local_uint16_rt = ((Uint32)(p_event_rpt[i].current_htm_tics-pickup_htm_tics)+10000)/20000;  //*50/1000000;
        local_uint16_rt = htmTicksToMs(pickup_htm_tics, p_event_rpt[i].current_htm_tics);
        local_time_t = p_event_rpt[i].rpt_time_s;
        localtime_r(&local_time_t, &local_tm);
        local_time_t0 = p_event_rpt[0].rpt_time_s;
        localtime_r(&local_time_t0, &local_tm0);

        local_zj_trip_asdu10.ngd = 1;
        if(i!=(fault_rpt_num-1))
            local_zj_trip_asdu10.ngd |= 0x80;
        if(!is_spon)
            local_zj_trip_asdu10.ngd |= 0x81;
        
        local_zj_trip_asdu10.gin[0] = LSB(p_gin_value[p_event_rpt[i].item_index]); 
        local_zj_trip_asdu10.gin[1] = MSB(p_gin_value[p_event_rpt[i].item_index]);

        p_local_trip_23->gid_17[0] = p_fun_value[p_event_rpt[i].item_index];
        p_local_trip_23->gid_17[1] = p_inf_value[p_event_rpt[i].item_index];

        p_local_zj_datatype120->dpi = (p_event_rpt[i].value&0x01)+1;
        p_local_zj_datatype120->ret[0] = LSB(local_uint16_rt);
        p_local_zj_datatype120->ret[1] = MSB(local_uint16_rt);
        p_local_zj_datatype120->fan[0] = LSB(p_event_rpt[i].fan);
        p_local_zj_datatype120->fan[1] = MSB(p_event_rpt[i].fan);
        p_local_zj_datatype120->fault_time.ms_l = LSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
        p_local_zj_datatype120->fault_time.ms_h = MSB(local_tm0.tm_sec*1000+rt0_time_val_ms);
        p_local_zj_datatype120->fault_time.minu = local_tm0.tm_min;
        p_local_zj_datatype120->fault_time.hour = local_tm0.tm_hour;
        p_local_zj_datatype120->fault_time.date = local_tm0.tm_mday;
        p_local_zj_datatype120->fault_time.month = local_tm0.tm_mon+1;
        
//        PRINT_TIP_IEC103("120 gin=0x%04X,fun=%d,index=%d,dpi=%d,ret=%dms,fan=%d,name=%s"
//                    ,p_gin_value[p_event_rpt[i].item_index]
//                    ,p_local_trip_23->gid_17[0]
//                    ,p_local_trip_23->gid_17[1]
//                    ,p_local_zj_datatype120->dpi
//                    ,local_uint16_rt
//                    ,p_event_rpt[i].fan
//                    ,descDesc(pIec103->trip_description[p_event_rpt[i].item_index],0));
        
        if(local_tm0.tm_year >= 100)
        {
            p_local_zj_datatype120->fault_time.year = local_tm0.tm_year-100;
        }
        else
        {
            p_local_zj_datatype120->fault_time.year = local_tm0.tm_year;
        }
        p_local_zj_datatype120->fpt = 0; // 故障相别
        p_local_zj_datatype120->jpt = (p_event_rpt[i].value>>1)&0x07; // 跳闸相别
        if(p_local_zj_datatype120->jpt)
            p_local_zj_datatype120->jpt |= 0x80;
        p_local_zj_datatype120->sin = 0;

        p_local_trip_23->gid_3_nof[0] = LSB(p_event_rpt[i].nof);
        p_local_trip_23->gid_3_nof[1] = MSB(p_event_rpt[i].nof);

        addL1ListBufWithCheck(dp,(char*)&local_zj_trip_asdu10,FUNSOE,(int)sizeof(ZJ_TRIP_ASDU10));
    }

    free(p_event_rpt);
    p_event_rpt = NULL;

    // 突发整组动作报文 还要上送启动变位 ， 故障信息
    if(drawoff_trip && is_spon)
    {
//        zjSponSendEventPickupChg(dp,p_wave_content,RPT_SELFSUPERV,pickup_time_val);
//        zjSponSendEventPickupChg(dp,p_wave_content, RPT_BINCHG, pickup_time_val_s, pickup_time_val_ms);
//        zjSponSendEventPickupInit(dp,p_wave_content, RPT_SELFSUPERV);

        zjSponSendEventPickupInit(dp,p_wave_content, RPT_BINCHG);
        zjSponSendEventPickupChg(dp,p_wave_content, RPT_BINCHG, pickup_htm_tics);

        zjSponSendEventFaultInfo(dp,p_wave_content);
        zjSponSendEventPrintPage(dp,p_wave_content);
    }

    return 0;
}

// 上送历史整组动作报文
int zjGetOldEventTrip(APP103 *dp,unsigned long long local_long_start_us,unsigned long long local_long_end_us)
{
    Uint16 start_addr,wave_addr,rpt_addr;
    unsigned long long local_long_rpt_us;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;
    WAVE_CONTENT *p_wave_content;
    int k;

//    PRINT_TIP_IEC103("exec");
    // 报文不按条且不在通讯传动状态,按次（保护）则处理上送
    if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) )
    {
        if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
            start_addr = pIec103->sram_wave_file->header.wave_addr;
        else
            start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                        &(pIec103->sram_wave_file->header.wave_num-1);

        // 由旧到新上送文件名
        for(k=0;k<pIec103->sram_wave_file->header.wave_gate;k++)
        {
            wave_addr = (start_addr+k)&(pIec103->sram_wave_file->header.wave_num-1);
            p_wave_content = &pIec103->sram_wave_file->content[wave_addr];
            local_comtrade_time_s = p_wave_content->nof_trig_time_s;
            local_comtrade_time_us = p_wave_content->nof_trig_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

            local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

            if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
                zjSendEventTrip(dp,1,0,p_wave_content->fault_rpt_no);
        }
    }
    // 否则，上送条目动作报文
    else
    {
        if(pIec103->sram_trip_file->header.rpt_gate==pIec103->sram_trip_file->header.rpt_num)
            start_addr = pIec103->sram_trip_file->header.rpt_addr;
        else
            start_addr = (pIec103->sram_trip_file->header.rpt_addr-pIec103->sram_trip_file->header.rpt_gate)
                        &(pIec103->sram_trip_file->header.rpt_num-1);

        // 由旧到新上送文件名
        for(k=0;k<pIec103->sram_trip_file->header.rpt_gate;k++)
        {
            rpt_addr = (start_addr+k)&(pIec103->sram_trip_file->header.rpt_num-1);
            local_comtrade_time_s = pIec103->sram_trip_file->content[rpt_addr].rpt_time_s;
            local_comtrade_time_us = pIec103->sram_trip_file->content[rpt_addr].rpt_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

            local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

            if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
                zjSendEventTrip(dp,0,0,pIec103->sram_trip_file->content[rpt_addr].rpt_item_no);
        }
    }

    return 0;
}

// 上送历史条目报文（自检、变位）
int zjGetOldEventItem(APP103 *dp,unsigned long long local_long_start_us,unsigned long long local_long_end_us,EVENT_FILE *p_event_file,Uint8 type)
{
    Uint16 start_addr,rpt_addr,local_frame_cnt,local_frame_num;
    int k;
    unsigned long long local_long_rpt_us;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;
    Uint8 local_ngd;

    if(p_event_file->header.rpt_gate==p_event_file->header.rpt_num)
        start_addr = p_event_file->header.rpt_addr;
    else
        start_addr = (p_event_file->header.rpt_addr-p_event_file->header.rpt_gate)
                    &(p_event_file->header.rpt_num-1);

    local_frame_num = 0;
    // 先算出个数
    for(k=0;k<p_event_file->header.rpt_gate;k++)
    {
        rpt_addr = (start_addr+k)&(p_event_file->header.rpt_num-1);
        local_comtrade_time_s = p_event_file->content[rpt_addr].rpt_time_s;
        local_comtrade_time_us = p_event_file->content[rpt_addr].rpt_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

        local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

        if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
        {
            local_frame_num++;
        }
    }

    local_frame_cnt = 0;
    // 由旧到新上送
    for(k=0;k<p_event_file->header.rpt_gate;k++)
    {
        rpt_addr = (start_addr+k)&(p_event_file->header.rpt_num-1);
        local_comtrade_time_s = p_event_file->content[rpt_addr].rpt_time_s;
        local_comtrade_time_us = p_event_file->content[rpt_addr].rpt_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

        local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

        if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
        {
            local_frame_cnt++;
            local_ngd = 0;
            if(local_frame_cnt!=local_frame_num)
                local_ngd |= 0x80;

            if (type == RPT_EWD)
            {
                genrtEwdRptSpon(dp, type, p_event_file->content[rpt_addr].rpt_item_no);
            }
            else
            {
                genrtNonTripRptSpon(dp, type, p_event_file->content[rpt_addr].rpt_item_no);
            }
        }
    }

    return 0;
}

// 主站召唤装置故障历史信息
int zjGetOldEvent(APP103 *dp,ZJ_ASDU17 *asdu)
{
    unsigned long long local_long_start_us,local_long_end_us;
    struct timeval start_timeval,end_timeval;
    Uint16 local_ms;
    struct tm local_tm;

//    PRINT_TIP_IEC103("type=%d",asdu->event_type);
    // 开始时间
    local_ms = (asdu->start_time.ms_h<<8) | asdu->start_time.ms_l;
    local_tm.tm_sec = (local_ms/1000);
    local_tm.tm_min = asdu->start_time.minu&0x3f;
    local_tm.tm_hour = asdu->start_time.hour&0x1f;
    local_tm.tm_mday = asdu->start_time.date&0x1f;
    local_tm.tm_mon = (asdu->start_time.month&0x0f) - 1;
//  local_tm.tm_year = (asdu->start_time.year&0x7f) + 100;
    if (asdu->start_time.year <= 37)     // 2000~2037
    {
        local_tm.tm_year = asdu->start_time.year + 100;
    }
    else if ((asdu->start_time.year >= 70) && (asdu->start_time.year <= 99))     // 1970~1999
    {
        local_tm.tm_year = asdu->start_time.year;
    }
    else                            // 其它年份均视为2037
    {
        local_tm.tm_year = 137;
    }
    
    start_timeval.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    start_timeval.tv_usec = local_ms%1000*1000;

    // 结束时间
    local_ms = (asdu->end_time.ms_h<<8) | asdu->end_time.ms_l;
    local_tm.tm_sec = (local_ms/1000);
    local_tm.tm_min = asdu->end_time.minu&0x3f;
    local_tm.tm_hour = asdu->end_time.hour&0x1f;
    local_tm.tm_mday = asdu->end_time.date&0x1f;
    local_tm.tm_mon = (asdu->end_time.month&0x0f) - 1;
//  local_tm.tm_year = (asdu->end_time.year&0x7f) + 100;
    if (asdu->end_time.year <= 37)     // 2000~2037
    {
        local_tm.tm_year = asdu->end_time.year + 100;
    }
    else if ((asdu->end_time.year >= 70) && (asdu->end_time.year <= 99))     // 1970~1999
    {
        local_tm.tm_year = asdu->end_time.year;
    }
    else                            // 其它年份均视为2037
    {
        local_tm.tm_year = 137;
    }
    
    end_timeval.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    end_timeval.tv_usec = local_ms%1000*1000;

    local_long_start_us = ((unsigned long long)start_timeval.tv_sec)*1000000 + start_timeval.tv_usec;
    local_long_end_us = ((unsigned long long)end_timeval.tv_sec)*1000000 + end_timeval.tv_usec;

    // 动作报告
    if(asdu->event_type==1)
    {
        if(dp->special_103_type & PT103_HD)
        {
            hdGetOldEventTrip(dp,local_long_start_us,local_long_end_us);
        }
        else
        {
            zjGetOldEventTrip(dp,local_long_start_us,local_long_end_us);
        }
    }
    // 自检报告
    else if(asdu->event_type==2)
    {
        zjGetOldEventItem(dp,local_long_start_us,local_long_end_us,pIec103->sram_selfsuperv_file,RPT_SELFSUPERV);
    }
    // SOE报告
    else if(asdu->event_type==3)
    {
        zjGetOldEventItem(dp,local_long_start_us,local_long_end_us,pIec103->sram_binchg_file,RPT_BINCHG);
    }
    // 所有报告
    else if(asdu->event_type==0xff)
    {
        if(dp->special_103_type & PT103_HD)
            hdGetOldEventTrip(dp,local_long_start_us,local_long_end_us);
        else
            zjGetOldEventTrip(dp,local_long_start_us,local_long_end_us);
        zjGetOldEventItem(dp,local_long_start_us,local_long_end_us,pIec103->sram_selfsuperv_file,RPT_SELFSUPERV);
        zjGetOldEventItem(dp,local_long_start_us,local_long_end_us,pIec103->sram_binchg_file,RPT_BINCHG);
    }
    
    // 前面的报文均置ngd=0x81有后续帧，最后发送一帧空报文表示结束
    if( (dp->special_103_type & PT103_ZJ) && (asdu->event_type!=1) )
    {
        sendVoidEventData(dp,0xf4,0x12,0xfc);
    }
    else
    {
        sendVoidEventData(dp,0xf1,0x12,0xfc);
    }


    return 0;
}

// 主动上送文件列表内容（最多上送最新的16条）
int zjGenrtAsdu19(APP103 *dp)
{
    Uint8  sended_flag;
    Uint16 list_num=0,local_fan,local_nof,local_ms;
    struct tm local_tm;
    time_t local_time_t;
    Uint16 start_addr;//,end_addr;
    int i,buf_size=0,file_name_length,local_loop_num;
    ZJ_ASDU19_A local_zj_asdu19_a;
    ZJ_ASDU19_B local_zj_asdu19_b;
    static char temp_buf[1200];   // 此buf由于直接组成网口报文，不能以256串口方式处理
    char local_buf[256];

    if(dp->active==0) return -1;

    local_zj_asdu19_a.type = 0x13;
    local_zj_asdu19_a.vsq = IEC103_VSQ;
    local_zj_asdu19_a.cot = 0x01;
    local_zj_asdu19_a.com_addr = 1;
    local_zj_asdu19_a.fun = 0xFF;
    local_zj_asdu19_a.inf = 0;
    local_zj_asdu19_a.rii = 0;
    local_zj_asdu19_a.cont = 1;  // 后续帧标志
    local_zj_asdu19_a.file_num_l = 0;
    local_zj_asdu19_a.file_num_h = 0;

    if( pIec103->sram_wave_file->header.wave_gate>=16 )
        local_loop_num = 16;
    else
        local_loop_num = pIec103->sram_wave_file->header.wave_gate;
    
    // 由于规约规定最大为16条，用一帧送出即可
    for(i=0;i<local_loop_num;i++)    
    {
        start_addr = (pIec103->sram_wave_file->header.wave_addr-local_loop_num+i)
                    &(pIec103->sram_wave_file->header.wave_num-1);
        
        if(list_num==0)
        {
            buf_size = 0;

            memcpy(temp_buf+buf_size,&local_zj_asdu19_a,sizeof(ZJ_ASDU19_A));
            buf_size += sizeof(ZJ_ASDU19_A);
        }

        sended_flag = (pIec103->sram_wave_file->content[start_addr].com_port_sended>>(dp->port))&0x0001;
        if( sended_flag || (strlen(pIec103->sram_wave_file->content[start_addr].wave_file_name)==0) )
            continue;

        local_fan = pIec103->sram_wave_file->content[start_addr].wave_fan[0].fan;
        local_zj_asdu19_b.fan_l = LSB(local_fan);
        local_zj_asdu19_b.fan_h = MSB(local_fan);
        local_nof = pIec103->sram_wave_file->content[start_addr].nof;
        local_zj_asdu19_b.nof_l = LSB(local_nof);
        local_zj_asdu19_b.nof_h = MSB(local_nof);

        local_time_t = pIec103->sram_wave_file->content[start_addr].nof_trig_time_s;
        localtime_r(&local_time_t, &local_tm);
        local_ms = local_tm.tm_sec*1000+pIec103->sram_wave_file->content[start_addr].nof_trig_time_ms;

        // 波形上送格式 YYYYMMDDHHMMSSmmmXX   ,其中XX为CPU号
        sprintf(local_buf,"%04d%02d%02d%02d%02d%02d%03d%02d"
                         ,local_tm.tm_year+1900
                         ,local_tm.tm_mon+1
                         ,local_tm.tm_mday
                         ,local_tm.tm_hour
                         ,local_tm.tm_min
                         ,local_ms/1000
                         ,local_ms%1000
                         ,1); // CPU号
        file_name_length = strlen(local_buf);
        memcpy(local_zj_asdu19_b.file_name,local_buf,file_name_length);
        if(file_name_length<40)
            memset(&local_zj_asdu19_b.file_name[file_name_length],0,40-file_name_length);

        local_zj_asdu19_b.fault_time.ms_l = LSB(local_ms);
        local_zj_asdu19_b.fault_time.ms_h = MSB(local_ms);
        local_zj_asdu19_b.fault_time.minu = local_tm.tm_min;
        local_zj_asdu19_b.fault_time.hour = local_tm.tm_hour;
        local_zj_asdu19_b.fault_time.date = local_tm.tm_mday;
        local_zj_asdu19_b.fault_time.month = local_tm.tm_mon+1;
        if(local_tm.tm_year >= 100)
        {
            local_zj_asdu19_b.fault_time.year = local_tm.tm_year-100;
        }
        else
        {
            local_zj_asdu19_b.fault_time.year = local_tm.tm_year;
        }
        list_num++;

        memcpy(temp_buf+buf_size,&local_zj_asdu19_b,sizeof(ZJ_ASDU19_B));
        buf_size += sizeof(ZJ_ASDU19_B);

    }
    local_zj_asdu19_a.file_num_l = LSB(list_num);
    local_zj_asdu19_a.file_num_h = MSB(list_num);

    memcpy(temp_buf+0,&local_zj_asdu19_a,sizeof(ZJ_ASDU19_A));
    //浙江103只有网口，所以总召和SOE同一优先级
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
        
        
//    // 加入dp->sram_wave_file->header.wave_gate判断，防止清报文由于不清内容且指针不回0，在总查询时上送无效报文内容
//    if( pIec103->sram_wave_file->header.wave_gate )
//    {
//        if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
//        {
//            start_addr = pIec103->sram_wave_file->header.wave_addr;
//            end_addr = start_addr;
//        }
//        else
//        {
//            // 此时认为波形控制报文是连续的，若SLAVE加入锁存功能，造成波形控制报文不连续，则此处处理有误
//            start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
//                        &(pIec103->sram_wave_file->header.wave_num-1);
//            end_addr = pIec103->sram_wave_file->header.wave_addr;
//        }
//
//        do
//        {
//            if(list_num==0)
//            {
//                buf_size = 0;
//
//                memcpy(temp_buf+buf_size,&local_zj_asdu19_a,sizeof(ZJ_ASDU19_A));
//                buf_size += sizeof(ZJ_ASDU19_A);
//            }
//
//            sended_flag = (pIec103->sram_wave_file->content[start_addr].com_port_sended>>(dp->port))&0x0001;
//            if( sended_flag || (strlen(pIec103->sram_wave_file->content[start_addr].wave_file_name)==0) )
//            {
//                start_addr = (start_addr+1)&(pIec103->sram_wave_file->header.wave_num-1);
//                if(start_addr!=end_addr)
//                    continue;
//                else break;
//            }
//
//            local_fan = pIec103->sram_wave_file->content[start_addr].wave_fan[0].fan;
//            local_zj_asdu19_b.fan_l = LSB(local_fan);
//            local_zj_asdu19_b.fan_h = MSB(local_fan);
//            local_nof = pIec103->sram_wave_file->content[start_addr].nof;
//            local_zj_asdu19_b.nof_l = LSB(local_nof);
//            local_zj_asdu19_b.nof_h = MSB(local_nof);
//
//            local_time_t = pIec103->sram_wave_file->content[start_addr].nof_trig_time.tv_sec;
//            localtime_r(&local_time_t, &local_tm);
//            local_ms = p_local_tm->tm_sec*1000+pIec103->sram_wave_file->content[start_addr].nof_trig_time.tv_usec/1000;
//
//            // 波形上送格式 YYYYMMDDHHMMSSmmmXX   ,其中XX为CPU号
//            sprintf(local_buf,"%04d%02d%02d%02d%02d%02d%03d%02d"
//                             ,local_tm.tm_year+1900
//                             ,local_tm.tm_mon+1
//                             ,local_tm.tm_mday
//                             ,local_tm.tm_hour
//                             ,local_tm.tm_min
//                             ,local_ms/1000
//                             ,local_ms%1000
//                             ,1); // CPU号
//            file_name_length = strlen(local_buf);
//            memcpy(local_zj_asdu19_b.file_name,local_buf,file_name_length);
//            memset(&local_zj_asdu19_b.file_name[file_name_length],0,40-file_name_length);
//
//            local_zj_asdu19_b.fault_time.ms_l = LSB(local_ms);
//            local_zj_asdu19_b.fault_time.ms_h = MSB(local_ms);
//            local_zj_asdu19_b.fault_time.minu = p_local_tm->tm_min;
//            local_zj_asdu19_b.fault_time.hour = p_local_tm->tm_hour;
//            local_zj_asdu19_b.fault_time.date = p_local_tm->tm_mday;
//            local_zj_asdu19_b.fault_time.month = p_local_tm->tm_mon+1;
//            local_zj_asdu19_b.fault_time.year = p_local_tm->tm_year-100;
//
//            list_num++;
//
//            if(list_num>1)
//                temp_buf[buf_size-sizeof(SEVEN_TIME)-1] |= 0x20;               // Bit5: 扩展，有后续帧标志（置前个文件有后续帧标志）
//
//            memcpy(temp_buf+buf_size,&local_zj_asdu19_b,sizeof(ZJ_ASDU19_B));
//            buf_size += sizeof(ZJ_ASDU19_B);
//
//            if(list_num>=16)
//            {
//                local_zj_asdu19_a.file_num_l = LSB(list_num);
//                local_zj_asdu19_a.file_num_h = MSB(list_num);
//
//                memcpy(temp_buf+0,&local_zj_asdu19_a,sizeof(ZJ_ASDU19_A));
//                addL1ListBufWithCheck(dp,temp_buf,buf_size);
//                list_num = 0;
//            }
//
//            start_addr = (start_addr+1)&(pIec103->sram_wave_file->header.wave_num-1);
//        } while(start_addr!=end_addr);
//    }
//
//    PRINT_TIP_IEC103("list_num=%d",list_num);
//    // 发送list_num<16的最后一帧
//    local_zj_asdu19_a.cont = 0;
//    local_zj_asdu19_a.file_num_l = LSB(list_num);
//    local_zj_asdu19_a.file_num_h = MSB(list_num);
//    memcpy(temp_buf+0,&local_zj_asdu19_a,sizeof(ZJ_ASDU19_A));
//    if(list_num==0)
//        buf_size = sizeof(ZJ_ASDU19_A);
//    addL1ListBufWithCheck(dp,temp_buf,buf_size);


    return 0;
}
