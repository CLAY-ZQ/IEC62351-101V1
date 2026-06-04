//--------------------------------------------------------------------------------
//   Function: nofFanFileNameFrameFormed
//      Input: APP103 *dp
//     Output: APP103 *dp
//     Return: int : 函数执行情况
//Description: 兰溪录波器 波形故障报告的所包含的文件及个数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-20 22:30     2048次以上录波支持时IEC103进程会退出,发现此处buffer益处
//                                       增加分帧处理机制,超过一次能发送的最大文件数则分帧发送
//   YanDengxue     2010-09-21 22:30     IEC103checkMsgToSend定义buffer最大只有8012,而此处的buffer确达到8196
//                                       从而造成checkMsgToSend的buffer可能溢出的问题
//--------------------------------------------------------------------------------
void nofFanFileNameFrameFormed(APP103 *dp)
{
    int i,local_msec,ret_val;
    Uint16 start_addr,local_nof,local_fan,local_wave_addr; //,sended_flag;
    int buf_size,send_file_num;
    struct tm local_tm;
//    struct timespec lv_elapse_time;
    time_t local_time_t;
    char *p_local_file_name;
    ASDU19_A local_asdu19_a;
    ASDU19_B local_asdu19_b;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    EVENT_CONTENT trip_event_content;
    char local_file_name[128];
    FILE *fp;
    SUB_FILE_HEADER subfile_header;
#ifdef PCS996
    WAVE_CONTENT local_wave_content;
#endif
    
    if(dp->active==0) return; 

    local_asdu19_a.type = 0x13;
    local_asdu19_a.vsq = IEC103_VSQ;
    local_asdu19_a.cot = 0x01;
    local_asdu19_a.com_addr = dp->addr;
    local_asdu19_a.fun = 0xFF;
    local_asdu19_a.inf = 0;
    local_asdu19_a.rii = 0;
    local_asdu19_a.file_num_l = 0;
    local_asdu19_a.file_num_h = 0;

    // 文件计数及buffer字节数计数初始化
    send_file_num = 0;
    buf_size = sizeof(ASDU19_A);

    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        start_addr = pIec103->sram_wave_file->header.wave_addr;
    else
        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                    &(pIec103->sram_wave_file->header.wave_num-1);

    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
    {
        local_wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
//        PRINT_ERR_IEC103("%d name=%s",i,pIec103->sram_wave_file->content[local_wave_addr].wave_file_name);
        
//        sended_flag = (pIec103->sram_wave_file->content[local_wave_addr].com_port_sended>>(dp->port))&0x0001;
//        if(sended_flag) continue;

//        // 虽然103此时认为已有波形，但可能系统还没有完全写入到磁盘
//        // (由于怕影响HTM总线，WAVE元件没有调用sync)，因而等待500ms
//        if(send_file_num==0)
//        {
//            lv_elapse_time.tv_sec  = 0;
//            lv_elapse_time.tv_nsec = 500000000;
//            nanosleep(&lv_elapse_time, NULL);
//        }

//        // 送过的下次不再上送，由于是FTP取，因而只有通过本方式通知子站
//        pIec103->sram_wave_file->content[local_wave_addr].com_port_sended |= 1<<(dp->port);
        
#ifdef PCS996
        if(waveGetContent(pIec103->sram_wave_file->content[local_wave_addr].wave_file_name,&local_wave_content)<0)
            continue;
#endif

#ifdef PCS996
        local_fan = local_wave_content.wave_fan[0].fan;
#else
        local_fan = pIec103->sram_wave_file->content[local_wave_addr].wave_fan[0].fan;
#endif
        local_asdu19_b.fan_l = LSB(local_fan);
        local_asdu19_b.fan_h = MSB(local_fan);
        
        // 用本次波形对应的第一个TRIP的GIN覆盖FAN
        sprintf(local_file_name,"%s%sCMP",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[local_wave_addr].wave_file_name);
        fp = fopen(local_file_name,"rb");
        if(fp == NULL) continue;

        ret_val = getSubFileHeader(fp, SUB_FILE_INDEX_TRP, &subfile_header);
        if(ret_val == NORMAL_ERROR)
        {
            fclose(fp);
            continue;
        }
        if(subfile_header.file_length < sizeof(EVENT_CONTENT))
        {
            fclose(fp);
            continue;
        }
     
        ret_val = fseek(fp, subfile_header.file_addr, SEEK_SET);
        if(ret_val != 0)
        {
            fclose(fp);
            continue;
        }
                
        ret_val = fread(&trip_event_content, sizeof(EVENT_CONTENT), 1, fp);
        if(ret_val != 1)
        {
            fclose(fp);
            continue;
        }

        fclose(fp);

        if (trip_event_content.item_index >= pIec103->trip_refer_table->num) continue;       // 防错处理
        local_asdu19_b.fan_l = LSB(pIec103->p_trip_gin_value[trip_event_content.item_index]);
        local_asdu19_b.fan_h = MSB(pIec103->p_trip_gin_value[trip_event_content.item_index]);

        local_nof =  pIec103->sram_wave_file->content[local_wave_addr].nof;
        local_asdu19_b.nof_l = LSB(local_nof);
        local_asdu19_b.nof_h = MSB(local_nof);
        p_local_file_name = pIec103->sram_wave_file->content[local_wave_addr].wave_file_name;
        memset(local_asdu19_b.file_name,0,40);
        memcpy(local_asdu19_b.file_name,p_local_file_name,strlen(p_local_file_name)-1);
        
        local_msec = pIec103->sram_wave_file->content[local_wave_addr].nof_trig_time_ms;
        local_time_t = pIec103->sram_wave_file->content[local_wave_addr].nof_trig_time_s;
        localtime_r(&local_time_t, &local_tm);

        local_asdu19_b.fault_time.ms_l = LSB(local_tm.tm_sec*1000+local_msec);
        local_asdu19_b.fault_time.ms_h = MSB(local_tm.tm_sec*1000+local_msec);
        local_asdu19_b.fault_time.minu = local_tm.tm_min;
        local_asdu19_b.fault_time.hour = local_tm.tm_hour;
        local_asdu19_b.fault_time.date =  local_tm.tm_mday;
        local_asdu19_b.fault_time.month = local_tm.tm_mon+1;
        if(local_tm.tm_year >= 100)
        {
            local_asdu19_b.fault_time.year = local_tm.tm_year-100;
        }
        else
        {
            local_asdu19_b.fault_time.year = local_tm.tm_year;
        }
        memcpy(temp_buf+buf_size,&local_asdu19_b,sizeof(ASDU19_B));
        buf_size += sizeof(ASDU19_B);

        send_file_num++;

        // 超过最大次数的分段发送
        if (send_file_num >= ((sizeof(temp_buf) - sizeof(local_asdu19_a)) / sizeof(local_asdu19_b)))
        {
            // 本帧有效的发送文件个数
            local_asdu19_a.file_num_l = LSB(send_file_num);
            local_asdu19_a.file_num_h = MSB(send_file_num);

            // 帧头填入buffer
            memcpy(temp_buf,&local_asdu19_a,sizeof(ASDU19_A));   

            addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

            // 文件计数及buffer字节数计数重新初始化
            send_file_num = 0;
            buf_size = sizeof(ASDU19_A);
        }
    }

    // 最后帧有效的发送文件个数,不管文件数是否为0都将传送一帧
    local_asdu19_a.file_num_l = LSB(send_file_num);
    local_asdu19_a.file_num_h = MSB(send_file_num);

    // 帧头填入buffer
    memcpy(temp_buf,&local_asdu19_a,sizeof(ASDU19_A));   

    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    return;
}

//--------------------------------------------------------------------------------
//   Function: asdu247For985Send
//      Input: 
//     Output: 
//     Return: 
//Description: P发变组录波器 波形故障报告的所包含的文件及个数、包含波形类型
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue    2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                     造成TCPbuffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
void asdu247For985Send(APP103 *dp)
{
    int i,local_msec,ret_val;
    Uint16 start_addr,local_nof,local_wave_addr; //,sended_flag,local_fan; // 消除cgel not used告警
    int buf_size=0,send_file_num=0;
    struct tm local_tm;
    struct timespec lv_elapse_time;
    time_t local_time_t;
    char *p_local_file_name;
    ASDU247_A local_asdu247_a;
    ASDU247_B local_asdu247_b;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    EVENT_CONTENT trip_event_content;
    char local_file_name[128];
    FILE *fp;
    SUB_FILE_HEADER subfile_header;
#ifdef PCS996
    WAVE_CONTENT local_wave_content;
#endif
    
    if(dp->active==0) return; 

    local_asdu247_a.type = 0x13;
    local_asdu247_a.vsq = IEC103_VSQ;
    local_asdu247_a.cot = 0x01;
    local_asdu247_a.com_addr = dp->addr;
    local_asdu247_a.fun = 0xFF;
    local_asdu247_a.inf = 0;
    local_asdu247_a.rii = 0;
    local_asdu247_a.file_num_l = 0;
    local_asdu247_a.file_num_h = 0;
    
    memcpy(temp_buf+buf_size,&local_asdu247_a,sizeof(ASDU247_A));
    buf_size += sizeof(ASDU247_A);
                
    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        start_addr = pIec103->sram_wave_file->header.wave_addr;
    else
        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                    &(pIec103->sram_wave_file->header.wave_num-1);

    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
    {
        local_wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
//        PRINT_ERR_IEC103("%d name=%s",i,pIec103->sram_wave_file->content[local_wave_addr].wave_file_name);
        
//        sended_flag = (pIec103->sram_wave_file->content[local_wave_addr].com_port_sended>>(dp->port))&0x0001;
//        if(sended_flag) continue;

        // 虽然103此时认为已有波形，但可能系统还没有完全写入到磁盘
        // (由于怕影响HTM总线，WAVE元件没有调用sync)，因而等待500ms
        if(send_file_num==0)
        {
            lv_elapse_time.tv_sec  = 0;
            lv_elapse_time.tv_nsec = 500000000;
            nanosleep(&lv_elapse_time, NULL);
        }
//        // 送过的下次不再上送，由于是FTP取，因而只有通过本方式通知子站
//        pIec103->sram_wave_file->content[local_wave_addr].com_port_sended |= 1<<(dp->port);
        
#ifdef PCS996
        if(waveGetContent(pIec103->sram_wave_file->content[local_wave_addr].wave_file_name,&local_wave_content)<0)
            continue;
#endif

//#ifdef PCS996 // 消除cgel not used告警
//        local_fan = local_wave_content.wave_fan[0].fan;
//#else
//        local_fan = pIec103->sram_wave_file->content[local_wave_addr].wave_fan[0].fan;
//#endif

        sprintf(local_file_name,"%s%sCMP",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[local_wave_addr].wave_file_name);           
        fp = fopen(local_file_name,"rb");
        if(fp == NULL) continue;

        ret_val = getSubFileHeader(fp, SUB_FILE_INDEX_TRP, &subfile_header);
        if(ret_val == NORMAL_ERROR)
        {
            fclose(fp);
            continue;
        }
        if(subfile_header.file_length < sizeof(EVENT_CONTENT))
        {
            fclose(fp);
            continue;
        }
     
        ret_val = fseek(fp, subfile_header.file_addr, SEEK_SET);
        if(ret_val != 0)
        {
            fclose(fp);
            continue;
        }
                
        ret_val = fread(&trip_event_content, sizeof(EVENT_CONTENT), 1, fp);
        if(ret_val != 1)
        {
            fclose(fp);
            continue;
        }

        fclose(fp);            
        
        if (trip_event_content.item_index >= pIec103->trip_refer_table->num) continue;       // 防错处理    
        local_asdu247_b.gin_l = LSB(pIec103->p_trip_gin_value[trip_event_content.item_index]);
        local_asdu247_b.gin_h = MSB(pIec103->p_trip_gin_value[trip_event_content.item_index]);
        
        local_nof =  pIec103->sram_wave_file->content[local_wave_addr].nof;
        local_asdu247_b.nof_l = LSB(local_nof);
        local_asdu247_b.nof_h = MSB(local_nof);
        p_local_file_name = pIec103->sram_wave_file->content[local_wave_addr].wave_file_name;
        memset(local_asdu247_b.file_name,0,40);
        memcpy(local_asdu247_b.file_name,p_local_file_name,strlen(p_local_file_name)-1);
        
        local_msec = pIec103->sram_wave_file->content[local_wave_addr].nof_trig_time_ms;
        local_time_t = pIec103->sram_wave_file->content[local_wave_addr].nof_trig_time_s;
        localtime_r(&local_time_t, &local_tm);

        local_asdu247_b.fault_time.ms_l = LSB(local_tm.tm_sec*1000+local_msec);
        local_asdu247_b.fault_time.ms_h = MSB(local_tm.tm_sec*1000+local_msec);
        local_asdu247_b.fault_time.minu = local_tm.tm_min;
        local_asdu247_b.fault_time.hour = local_tm.tm_hour;
        local_asdu247_b.fault_time.date =  local_tm.tm_mday;
        local_asdu247_b.fault_time.month = local_tm.tm_mon+1;
        if(local_tm.tm_year >= 100)
        {
            local_asdu247_b.fault_time.year = local_tm.tm_year-100;
        }
        else
        {
            local_asdu247_b.fault_time.year = local_tm.tm_year;
        }
        
        local_asdu247_b.wave_type = 1;

        memcpy(temp_buf+buf_size,&local_asdu247_b,sizeof(ASDU247_B));
        buf_size += sizeof(ASDU247_B);
        
        send_file_num++;
        
        if(send_file_num>=64) break;
    }

    local_asdu247_a.file_num_l = LSB(send_file_num);
    local_asdu247_a.file_num_h = MSB(send_file_num);
    // 重新拷贝有效的发送文件个数
    memcpy(temp_buf+0,&local_asdu247_a,sizeof(ASDU247_A));   

    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);

    return;
}



typedef struct
{
    char *phase_name;
    Uint8 phase_value;
}PHASE_SELECT;

const PHASE_SELECT phase_select[] = 
{
    {"AG",   0x89,},
    {"BG",   0x8A,},
    {"CG",   0x8C,},
    {"AB",   0x83,},
    {"BC",   0x86,},
    {"AC",   0x85,},
    {"ABG",  0x8B,},
    {"BCG",  0x8E,},
    {"ACG",  0x8D,},
    {"ABC",  0x87,},
    {"ABCG", 0x8F,},
};

// 
//--------------------------------------------------------------------------------
//   Function: sponFaultyAnalysisRpt
//      Input:
//     Output:
//     Return: int
//Description: 香港故障简报上送
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int genrtFaultyAnalysisRpt(APP103 *dp, Uint16 rpt_no)
{
    ASDU237 local_asdu237;
    Uint16 wave_addr=0,start_addr,name_length,info_num=0;
    WAVE_CONTENT *p_wave_content;
#ifdef PCS996
    WAVE_CONTENT local_wave_content;
#endif
    WAVE_HEADER *p_wave_header=NULL;
    struct tm local_tm;  
    char local_file_name[64],*p_buf,local_unit[16],*p_pos1,*p_pos2,error_flag=0;
    static char local_buf[1024];
    FILE *fp;
    EVENT_CONTENT trip_event_content;
    float local_float;
    int local_int;
    Uint8 local_value=0;
    Uint32 local_uint32_rt,pickup_htm_tics=0;
    int i,j,ret_val;
    Uint32 const *lv_p_data;
    SUB_FILE_HEADER subfile_header;
    Uint8 lv_ctrl_value;
        
    p_wave_header = &pIec103->sram_wave_file->header;
    if(p_wave_header->wave_gate == 0) return NORMAL_ERROR;
    
    if(rpt_no == 0xFFFF)        // 最新故障简报
    {
        wave_addr = (p_wave_header->wave_addr-1)&(p_wave_header->wave_num-1);
    }
    else
    {
        if(p_wave_header->wave_gate==p_wave_header->wave_num)
            start_addr = p_wave_header->wave_addr;
        else
            start_addr = (p_wave_header->wave_addr-p_wave_header->wave_gate)&(p_wave_header->wave_num-1);

        for(i=0;i<p_wave_header->wave_gate;i++)
        {
            wave_addr = (start_addr+i)&(p_wave_header->wave_num-1);
            if(pIec103->sram_wave_file->content[wave_addr].fault_rpt_no==rpt_no) break;
        }
        if(i == p_wave_header->wave_gate) return NORMAL_ERROR;
    }
    
#ifdef PCS996
    if(waveGetContent(pIec103->sram_wave_file->content[wave_addr].wave_file_name,&local_wave_content)<0)
        return NORMAL_ERROR;
    p_wave_content = &local_wave_content;
#else
    p_wave_content = &pIec103->sram_wave_file->content[wave_addr];
#endif    
    local_asdu237.type = 237;
    local_asdu237.vsq = 0x81;
    if(rpt_no == 0xFFFF)
    {
        local_asdu237.cot = 0x01;       // 传送原因:突发
    }
    else
    {
        local_asdu237.cot = COT_DBG;    // 传送原因:调试
    }
    local_asdu237.com_addr = dp->addr;
    local_asdu237.fun = 0xff;
    local_asdu237.inf = 0;

    // 用本次波形对应的第一个TRIP的GIN覆盖FAN
    sprintf(local_file_name,"%s%sCMP",WAVE_REC_LOCAL_DIR,pIec103->sram_wave_file->content[wave_addr].wave_file_name);
    fp = fopen(local_file_name,"rb");
    if(fp == NULL) 
    {
        PRINT_ERR_IEC103("can't open file=%s",local_file_name);
        return NORMAL_ERROR;
    }

    ret_val = getSubFileHeader(fp, SUB_FILE_INDEX_TRP, &subfile_header);
    if(ret_val == NORMAL_ERROR)
    {
        PRINT_ERR_IEC103("get header of subfile(\"TRP\") failed, file_name=\"%s\"", pIec103->sram_wave_file->content[wave_addr].wave_file_name);
        fclose(fp);
        return NORMAL_ERROR;
    }

    if(subfile_header.file_length < sizeof(EVENT_CONTENT))
    {
        PRINT_ERR_IEC103("subfile_length(=%ld) < sizeof(EVENT_CONTENT), file_name=\"%s\""
                    ,subfile_header.file_length
                    ,pIec103->sram_wave_file->content[wave_addr].wave_file_name);
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    ret_val = fseek(fp, subfile_header.file_addr, SEEK_SET);
    if(ret_val != 0)
    {
        perror("IEC103 SYS: genrtFaultyAnalysisRpt(), fseek error");
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    ret_val = fread(&trip_event_content, sizeof(EVENT_CONTENT), 1, fp);
    if(ret_val != 1)
    {
        PRINT_ERR_IEC103("get content of subfile(\"TRP\") failed, file_name=\"%s\"", pIec103->sram_wave_file->content[wave_addr].wave_file_name);
        fclose(fp);
        return NORMAL_ERROR;
    }
    
    pickup_htm_tics = trip_event_content.current_htm_tics;      // 获得启动时的htm_tics值
    
    do
    {
        if (trip_event_content.item_index < pIec103->trip_refer_table->num)
        {
            lv_ctrl_value = pIec103->p_trip_ctrl_value[trip_event_content.item_index];
            if(lv_ctrl_value && (trip_event_content.value&0x1))    // 仅上送0->1信号
            {
                local_uint32_rt = htmTicksToMs(pickup_htm_tics, trip_event_content.current_htm_tics);
                local_asdu237.trig_info[info_num].rt_ll = LLSB(local_uint32_rt);
                local_asdu237.trig_info[info_num].rt_lh = LNLSB(local_uint32_rt);
                local_asdu237.trig_info[info_num].rt_hl = LNMSB(local_uint32_rt);
                local_asdu237.trig_info[info_num].rt_hh = LMSB(local_uint32_rt);
                local_asdu237.trig_info[info_num].gin_l = LSB(pIec103->p_trip_gin_value[trip_event_content.item_index]);
                local_asdu237.trig_info[info_num].gin_h = MSB(pIec103->p_trip_gin_value[trip_event_content.item_index]);
        
                info_num++;
            }
        }
    
        ret_val = fread(&trip_event_content, sizeof(EVENT_CONTENT), 1, fp);
        if(ret_val != 1) break;
        
    }while(info_num<10);
    
    fclose(fp);

    for(j=info_num;j<10;j++)
    {
        local_asdu237.trig_info[j].rt_ll = 0;
        local_asdu237.trig_info[j].rt_lh = 0;
        local_asdu237.trig_info[j].rt_hl = 0;
        local_asdu237.trig_info[j].rt_hh = 0;
        local_asdu237.trig_info[j].gin_l = 0;
        local_asdu237.trig_info[j].gin_h = 0;        
    }

    local_asdu237.trig_info_num_l = LSB(info_num);
    local_asdu237.trig_info_num_h = MSB(info_num);
    local_asdu237.nof_l = LSB(p_wave_content->nof);
    local_asdu237.nof_h = MSB(p_wave_content->nof);
    local_asdu237.rptno_l = LSB(p_wave_content->fault_rpt_no);
    local_asdu237.rptno_h = MSB(p_wave_content->fault_rpt_no);
    
    name_length = strlen(p_wave_content->wave_file_name);
    memcpy(local_asdu237.file_name,p_wave_content->wave_file_name,name_length-1);
    memset(local_asdu237.file_name+name_length-1,0,40-(name_length-1));
    
//    PRINT_ERR_IEC103("p_wave_content->wave_file_name=%s",p_wave_content->wave_file_name);
    
    memset(local_asdu237.faulty_bay_name,0,40);
    
    local_asdu237.faulty_phase_type = 0;
    local_asdu237.trip_phase = 0;
    memset(local_asdu237.location_distance,0,4);
    memset(local_asdu237.location_percent,0,4);
    memset(local_asdu237.voltage_dip,0,4);
    memset(local_asdu237.fault_current,0,4);
    local_asdu237.auto_reclose = 0;
    local_asdu237.fault_keep_time_ll = 0;
    local_asdu237.fault_keep_time_lh = 0;
    local_asdu237.fault_keep_time_hl = 0;
    local_asdu237.fault_keep_time_hh = 0;
    
    local_asdu237.extract_valid = 0;

    if(p_wave_content->wave_extract)
    {
        p_buf = local_buf;
        sprintf(local_buf,"%s%sFPT",WAVE_REC_EXTRACT_DIR,p_wave_content->wave_file_name);
        fp = fopen(local_buf,"r");
        if(fp)
        {
            do {
                if (myfgets(p_buf,1024,fp) == NULL) break;
                if (feof(fp)) break;              
                
                if( (p_pos1=strstr(p_buf,"<Line_name")) )
                {
                    p_pos1 += strlen("<Line_name");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x01;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x01;
                        continue;
                    }
                    *p_pos2 = '\0';
                    name_length = strlen(p_pos1);
                    strcpy(local_asdu237.faulty_bay_name,p_pos1);
                    memset(local_asdu237.faulty_bay_name+name_length,0,40-name_length);                   
                }
                if( (p_pos1=strstr(p_buf,"<Current_max")) )
                {
                    p_pos1 += strlen("<Current_max");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x02;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x02;
                        continue;
                    }
                    *p_pos2 = '\0';
                    local_float = atof(p_pos1);
                    lv_p_data = (Uint32 const *)(&local_float);
                    for(j=0;j<4;j++)
                        local_asdu237.fault_current[j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float)+4-1-j);
                    
                    p_pos2++;
                    p_pos1 = strstr(p_pos2,"unit=\"");
                    if(p_pos1==NULL)
                    {
                        error_flag |= 0x02;
                        continue;
                    }
                    p_pos1 += strlen("unit=\"");
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x02;
                        continue;
                    }
                    *p_pos2 = '\0';
                    strcpy(local_unit,p_pos1);
                    // PRINT_TIP_IEC103("max current =%f,unit=%s",local_float,local_unit);
                }
                if( (p_pos1=strstr(p_buf,"<Location_distance")) )
                {
                    p_pos1 += strlen("<Location_distance");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x04;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x04;
                        continue;
                    }
                    *p_pos2 = '\0';
                    local_float = atof(p_pos1);
                    lv_p_data = (Uint32 const *)(&local_float);
                    for(j=0;j<4;j++)
                        local_asdu237.location_distance[j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float)+4-1-j);

                    p_pos2++;
                    p_pos1 = strstr(p_pos2,"unit=\"");
                    if(p_pos1==NULL)
                    {
                        error_flag |= 0x04;
                        continue;
                    }
                    p_pos1 += strlen("unit=\"");
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x04;
                        continue;
                    }
                    *p_pos2 = '\0';
                    strcpy(local_unit,p_pos1);
                    // PRINT_TIP_IEC103("location_distance =%f,unit=%s",local_float,local_unit);
                }
                if( (p_pos1=strstr(p_buf,"<Location_percent")) )
                {
                    p_pos1 += strlen("<Location_percent");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x08;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x08;
                        continue;
                    }
                    *p_pos2 = '\0';
                    local_float = atof(p_pos1);
                    lv_p_data = (Uint32 const *)(&local_float);
                    for(j=0;j<4;j++)
                        local_asdu237.location_percent[j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float)+4-1-j);

                    p_pos2++;
                    p_pos1 = strstr(p_pos2,"unit=\"");
                    if(p_pos1==NULL)
                    {
                        error_flag |= 0x08;
                        continue;
                    }
                    p_pos1 += strlen("unit=\"");
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x08;
                        continue;
                    }
                    *p_pos2 = '\0';
                    strcpy(local_unit,p_pos1);
                    
                    if( (local_float<=0.0001) || ((100.0-local_float)<=0.0001) )
                        local_asdu237.faulty_phase_type |= 0x10;
                    // PRINT_TIP_IEC103("location_percent =%f,unit=%s",local_float,local_unit);
                }
                if( (p_pos1=strstr(p_buf,"<Voltage_dip")) )
                {
                    p_pos1 += strlen("<Voltage_dip");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x10;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x10;
                        continue;
                    }
                    *p_pos2 = '\0';
                    local_float = atof(p_pos1);
                    lv_p_data = (Uint32 const *)(&local_float);
                    for(j=0;j<4;j++)
                        local_asdu237.voltage_dip[j] = ((*lv_p_data) >> (8 * j)) & 0xff;//*((char*)(&local_float)+4-1-j);

                    p_pos2++;
                    p_pos1 = strstr(p_pos2,"unit=\"");
                    if(p_pos1==NULL)
                    {
                        error_flag |= 0x10;
                        continue;
                    }
                    p_pos1 += strlen("unit=\"");
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x10;
                        continue;
                    }
                    *p_pos2 = '\0';
                    strcpy(local_unit,p_pos1);
                    // PRINT_TIP_IEC103("voltage_dip =%f,unit=%s",local_float,local_unit);
                }
                if( (p_pos1=strstr(p_buf,"<Fault_phase")) )
                {
                    p_pos1 += strlen("<Fault_phase");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x20;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x20;
                        continue;
                    }
                    *p_pos2 = '\0';
                    strcpy(local_unit,p_pos1);
                    // PRINT_TIP_IEC103("fault phase =%s",local_unit);
                    local_value = 0;
                    for(j=0;j<11;j++)
                    {
                        if(strcmp(p_pos1,phase_select[j].phase_name)==0)
                        {
                            local_value = phase_select[j].phase_value;
                            break;
                        }
                    }
                    local_asdu237.faulty_phase_type |= local_value; // 用或因为还有区内或区外要设定
                }
//                if( (p_pos1=strstr(p_buf,"<Fault_start_time value=\"")) )
//                {
//                    p_pos1 += strlen("<Fault_start_time value=\"");
//                    p_pos2 = strchr(p_pos1,'\"');
//                    *p_pos2 = '\0';
//                    sscanf(p_pos1,"%04d-%02d-%02d %02d:%02d:%02d:%03d"
//                                 ,&local_year,&local_month,&local_day,&local_hour,&local_minute,&local_second,&local_msecond);
//
//                    PRINT_TIP_IEC103("fault start_time =%d,unit=%s",local_int,local_unit);
//                }
                if( (p_pos1=strstr(p_buf,"<Fault_keep_time")) )
                {
                    p_pos1 += strlen("<Fault_keep_time");
                    p_pos2 = strstr(p_pos1,"value=\"");
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x40;
                        continue;
                    }
                    p_pos2 += strlen("value=\"");
                    p_pos1 = p_pos2;
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x40;
                        continue;
                    }
                    *p_pos2 = '\0';
                    local_int = atoi(p_pos1);
                    local_asdu237.fault_keep_time_ll = LLSB(local_int);
                    local_asdu237.fault_keep_time_lh = LNLSB(local_int);
                    local_asdu237.fault_keep_time_hl = LNMSB(local_int);
                    local_asdu237.fault_keep_time_hh = LMSB(local_int);

                    p_pos2++;
                    p_pos1 = strstr(p_pos2,"unit=\"");
                    if(p_pos1==NULL)
                    {
                        error_flag |= 0x40;
                        continue;
                    }
                    p_pos1 += strlen("unit=\"");
                    p_pos2 = strchr(p_pos1,'\"');
                    if(p_pos2==NULL)
                    {
                        error_flag |= 0x40;
                        continue;
                    }
                    *p_pos2 = '\0';
                    strcpy(local_unit,p_pos1);
                    // PRINT_TIP_IEC103("fault keep_time =%d,unit=%s",local_int,local_unit);
                }
            
            } while(1);
            
            if(error_flag)
            {
                local_asdu237.extract_valid = 0;
                PRINT_ERR_IEC103("error_flag=0x%X",error_flag);
            }
            else
            {
                local_asdu237.extract_valid = 1;
            }
            fclose(fp);
        }
    }

    gmtime_r((time_t *)&(p_wave_content->nof_trig_time_s), &local_tm);
    if(local_tm.tm_year >= 100)
    {
        local_asdu237.trig_time.year = local_tm.tm_year-100;
    }
    else
    {
        local_asdu237.trig_time.year = local_tm.tm_year;
    }
    local_asdu237.trig_time.month = local_tm.tm_mon+1;
    local_asdu237.trig_time.date = local_tm.tm_mday;
    local_asdu237.trig_time.hour = local_tm.tm_hour;
    local_asdu237.trig_time.minu = local_tm.tm_min;
    local_asdu237.trig_time.ms_h = MSB(local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms);
    local_asdu237.trig_time.ms_l = LSB(local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms);
    
    addL1ListBufWithCheck(dp,(char*)&local_asdu237,FUNSOE,sizeof(ASDU237));
    
//    PRINT_TIP_IEC103("---+++ send simple rpt");
    return NORMAL_SUCCESS;
}

//--------------------------------------------------------------------------------
//   Function: ergodicContinuousFile
//      Input: 
//     Output: 
//     Return: 
//Description: 按指定目录及条件搜索常态文件列表
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     liuwei      2010-07-18 15:00    因上级函数transWaveList被优化，相应本函数搜索过程也被简化。
//   YanDengxue    2010-09-21 11:30    增加防buffer溢出措施
//--------------------------------------------------------------------------------
int ergodicContinuousFile(APP103 *dp,char *directory_name,char *input_buf,int *p_buf_size,Uint16 *p_list_num,int start_min,int end_min)
{
    struct stat file_stat;
    int stat_ret;//name_length; // 消除cgel not used告警
    char local_name[128],local_valid_flag;
    char local_year_buf[8],local_month_buf[8],local_day_buf[8],local_hour_buf[8],local_minute_buf[8];
    int local_file_year,local_file_month,local_file_day,local_file_hour,local_file_minute;
    struct dirent* p_ent = NULL;
    DIR *p_dir;
    ASDU236_CONTENT local_asdu236_content;
    
    // 遍历一个小时以内的文件列表
    stat_ret = stat(directory_name,&file_stat);
    if(stat_ret<0) return -1;

    p_dir = opendir(directory_name);
    while (NULL != (p_ent=readdir(p_dir)) )
    {
        // 录波文件名为：2009_01_15_18_09.XXX
        if(strstr(p_ent->d_name,"DAT")==NULL) continue;

//      PRINT_TIP_IEC103("find a DAT file :%s",p_ent->d_name);
        strcpy(local_name,p_ent->d_name);
        memcpy(local_minute_buf,p_ent->d_name+14,2);
        local_minute_buf[2] = '\0';
        local_file_minute = atoi(local_minute_buf);
        
        if((local_file_minute>=start_min)&&(local_file_minute<=end_min))
        {
            local_valid_flag = 1;    
        }
        else
        {
            local_valid_flag = 0;
        }

        if( local_valid_flag )
        {
            local_asdu236_content.com_addr = dp->addr;
            //name_length = 16; // 消除cgel not used告警
            memcpy(local_asdu236_content.file_name,p_ent->d_name,16);
            memset(local_asdu236_content.file_name+16,0,40-16);
            
//            PRINT_TIP_IEC103("local_asdu236_content.file_name =%s",local_asdu236_content.file_name);
            
            memcpy(local_year_buf,p_ent->d_name+0,4);
            local_year_buf[4] = '\0';
            local_file_year = atoi(local_year_buf);

            memcpy(local_month_buf,p_ent->d_name+5,2);
            local_month_buf[2] = '\0';
            local_file_month = atoi(local_month_buf);

            memcpy(local_day_buf,p_ent->d_name+8,2);
            local_day_buf[2] = '\0';
            local_file_day = atoi(local_day_buf);

            memcpy(local_hour_buf,p_ent->d_name+11,2);
            local_hour_buf[2] = '\0';
            local_file_hour = atoi(local_hour_buf);
            
            local_asdu236_content.file_time.year = local_file_year-2000;
            local_asdu236_content.file_time.month = local_file_month;
            local_asdu236_content.file_time.date = local_file_day;
            local_asdu236_content.file_time.hour = local_file_hour;
            local_asdu236_content.file_time.minu = local_file_minute;
            local_asdu236_content.file_time.ms_h = 0;
            local_asdu236_content.file_time.ms_l = 0;
            
            memcpy(input_buf+*p_buf_size,&local_asdu236_content,sizeof(ASDU236_CONTENT));
            *p_buf_size += sizeof(ASDU236_CONTENT);
            
            (*p_list_num)++;

            // 
            if ((*p_list_num) >= ((SOCK_BUFFER_MAX_LENGTH - sizeof(ASDU236)) / sizeof(ASDU236_CONTENT)))
            {
                PRINT_ERR_IEC103("file num(=%u) in one hour > MAX_FILE_NUM(=%u)"
                                       , *p_list_num
                                       , ((SOCK_BUFFER_MAX_LENGTH - sizeof(ASDU236)) / sizeof(ASDU236_CONTENT)));
                closedir(p_dir);
                return -1;
            }
        }
    }
    closedir(p_dir);
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: transWaveList
//      Input: 
//     Output: 
//     Return: 
//Description: 录波器向DFR主站上送常态或暂态文件列表
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//     liuwei      2010-07-18 15:00    文件列表原来只能单帧上送，现改为可任意多帧上送
//     liuwei      2010-08-12 16:00    增加电能质量录波文件列表上送功能 wave_type=4
//   YanDengxue    2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                     造成TCPbuffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
#define CONTINUOUS_WAVE_PATH   "/home/wave/steady_wave"
#define POWERQUALITY_WAVE_PATH   "/home/wave/pq_wave"
#define TEST_WAVE_PATH   "/home/wave/tr_wave"
#define SERACH_PERIOD_IN_HOURS      168             // 常态录波搜索时间段设为7天 24*7=168
// 香港录波功能扩展
int transWaveList(APP103 *dp,ASDU235 *asdu)
{
    Uint16 wave_addr,start_addr;
    int i,ret_val,start_min,end_min;
//    time_t time_t_val;
    struct tm local_tm,start_tm,end_tm;
    time_t local_timep;
    Uint32 local_ms;
    struct timeval start_timeval,end_timeval,local_timeval;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;    
    ASDU236 local_asdu236;
    ASDU236_CONTENT local_asdu236_content;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    int buf_size,name_length;
    Uint16 list_num,hour_count,file_count;
    WAVE_CONTENT *p_wave_content;
#ifdef PCS996
    WAVE_CONTENT local_wave_content;
#endif
    unsigned long long local_long_start_us,local_long_end_us;
    unsigned long long local_long_rpt_us;
    char directory_name[128],fname[64];
    struct stat file_stat;
    int stat_ret,local_year,local_month,local_day,local_hour,local_min,local_sec;
    struct dirent* p_ent = NULL;
    DIR *p_dir;
    
    if((dp == &app103[RS485A]) || (dp == &app103[RS485B]) || (dp == &app103[RSDBG])) return 0;        // 串口103不支持上送文件列表
    
    time(&local_timep);
    localtime_r(&local_timep, &local_tm);       // 初始化local_tm
    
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
    
    start_tm = local_tm;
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
    
    end_tm = local_tm;
    end_timeval.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    end_timeval.tv_usec = local_ms%1000*1000;

    local_long_start_us = ((unsigned long long)start_timeval.tv_sec)*1000000 + start_timeval.tv_usec;
    local_long_end_us = ((unsigned long long)end_timeval.tv_sec)*1000000 + end_timeval.tv_usec;
    
//    PRINT_TIP_IEC103("start long us=%lld,end long us =%lld",local_long_start_us,local_long_end_us);
    
    local_asdu236.type = 236;
    local_asdu236.vsq = 0x81;
    local_asdu236.cot = 0x14;
    local_asdu236.com_addr = dp->addr;
    local_asdu236.fun = 0xff;
    local_asdu236.inf = 0x0;
    local_asdu236.rii = asdu->rii;
    local_asdu236.cont = 0x80;          // 后续帧标志
    local_asdu236.wave_type = asdu->wave_type;
    local_asdu236.start_time = asdu->start_time;
    local_asdu236.end_time = asdu->end_time;
    
    buf_size = sizeof(ASDU236);
    
//    PRINT_TIP_IEC103("wave list start time=%d-%d-%d %d:%d:%d  tv_sec=%d,tv_usec=%d"
//           ,asdu->start_time.year
//           ,asdu->start_time.month
//           ,asdu->start_time.date
//           ,asdu->start_time.hour
//           ,asdu->start_time.minu
//           ,(asdu->start_time.ms_h<<8) | asdu->start_time.ms_l
//           ,start_timeval.tv_sec
//           ,start_timeval.tv_usec);
//    PRINT_TIP_IEC103("wave list end time=%d-%d-%d %d:%d:%d  tv_sec=%d,tv_usec=%d"
//           ,asdu->end_time.year
//           ,asdu->end_time.month
//           ,asdu->end_time.date
//           ,asdu->end_time.hour
//           ,asdu->end_time.minu
//           ,(asdu->end_time.ms_h<<8) | asdu->end_time.ms_l
//           ,end_timeval.tv_sec
//           ,end_timeval.tv_usec);
//    PRINT_TIP_IEC103("asdu->wave_type=%d",asdu->wave_type);

    if(local_long_start_us>local_long_end_us)       // 搜索起始时间不能大于搜索结束时间
    {
        local_asdu236.cont = 0;          // 最终帧
        local_asdu236.list_num_l = 0;
        local_asdu236.list_num_h = 0;
    
        memcpy(temp_buf+0,&local_asdu236,sizeof(ASDU236));
        
        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    }

    // 稳态录波列表
    if(asdu->wave_type==3)
    {
        // 初始化搜索起始时间(定位到整小时)
        local_tm = start_tm;
        local_tm.tm_sec = 0;
        local_tm.tm_min = 0;    
        local_timeval.tv_sec = mktime(&local_tm);
        local_timeval.tv_usec = 0;
        
        hour_count = 0;
        do
        {
            list_num = 0;
            buf_size = sizeof(ASDU236);
            
            start_min = 0;      // 缺省搜索起始分钟值
            end_min = 59;       // 缺省搜索结束分钟值
            
            if( (start_tm.tm_hour==local_tm.tm_hour)
             && (start_tm.tm_mday==local_tm.tm_mday)
             && (start_tm.tm_mon==local_tm.tm_mon)
             && (start_tm.tm_year==local_tm.tm_year))
            {
                start_min = start_tm.tm_min;            // 修正搜索第一个小时时的起始分钟值
            }

            if( (end_tm.tm_hour==local_tm.tm_hour)
             && (end_tm.tm_mday==local_tm.tm_mday)
             && (end_tm.tm_mon==local_tm.tm_mon)
             && (end_tm.tm_year==local_tm.tm_year))
            {
                end_min = end_tm.tm_min;                // 修正搜索最后一个小时时的结束分钟值
            }
                        
            sprintf(directory_name,"%s/%04d_%02d_%02d/%02d"
                        ,CONTINUOUS_WAVE_PATH,local_tm.tm_year+1900,local_tm.tm_mon+1,local_tm.tm_mday,local_tm.tm_hour);

            ret_val = ergodicContinuousFile(dp,directory_name,temp_buf,&buf_size,&list_num,start_min,end_min);
            if(ret_val<0)       // 当前搜索目录不存在
            {
                PRINT_ERR_IEC103("send normal filelist,dir=%s search fail",directory_name);
//                break;
            }
            else
            {
//                PRINT_TIP_IEC103("send normal filelist,dir=%s file_num=%d",directory_name,list_num);

                local_asdu236.list_num_l = LSB(list_num);
                local_asdu236.list_num_h = MSB(list_num);       
                memcpy(temp_buf,&local_asdu236,sizeof(ASDU236));
                
                addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
                
                checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
            }
                        
            hour_count++;
            if(hour_count>=SERACH_PERIOD_IN_HOURS)      // 达到搜索时间段上限则退出
            {
                break;
            }
            
            local_timeval.tv_sec += 3600;
            if(local_timeval.tv_sec > end_timeval.tv_sec)
            {
                break;          // 已达搜索终点
            }
            
            gmtime_r((const time_t *)&local_timeval, &local_tm);        // 准备搜索下一个小时
            
        }while(1);

    }
    // PQ电能质量录波列表
    else if(asdu->wave_type==4)
    {
        // 初始化搜索起始时间(定位到整小时)
        local_tm = start_tm;
        local_tm.tm_sec = 0;
        local_tm.tm_min = 0;    
        local_timeval.tv_sec = mktime(&local_tm);
        local_timeval.tv_usec = 0;
        
        list_num = 0;
        buf_size = sizeof(ASDU236);
        
        hour_count = 0;
        do
        {
            // 文件名:PQ_YYYY_MM_DD_HH 年4 月2 日2 时2
            sprintf(fname,"PQ_%04d_%02d_%02d_%02d.DAT"
                            ,local_tm.tm_year+1900
                            ,local_tm.tm_mon+1
                            ,local_tm.tm_mday
                            ,local_tm.tm_hour);
            sprintf(directory_name,"%s/%04d_%02d_%02d/%s"
                        ,POWERQUALITY_WAVE_PATH
                        ,local_tm.tm_year+1900
                        ,local_tm.tm_mon+1
                        ,local_tm.tm_mday
                        ,fname);

            ret_val = stat(directory_name,&file_stat);
            if(ret_val==0)
            {
                local_asdu236_content.com_addr = dp->addr;
                name_length = 16;
                memcpy(local_asdu236_content.file_name,fname,16);
                memset(local_asdu236_content.file_name+16,0,40-16);                

                if(local_tm.tm_year >= 100)
                {
                    local_asdu236_content.file_time.year = local_tm.tm_year-100;
                }
                else
                {
                    local_asdu236_content.file_time.year = local_tm.tm_year;
                }
                local_asdu236_content.file_time.month = local_tm.tm_mon+1;
                local_asdu236_content.file_time.date = local_tm.tm_mday;
                local_asdu236_content.file_time.hour = local_tm.tm_hour;
                local_asdu236_content.file_time.minu = local_tm.tm_min;
                local_asdu236_content.file_time.ms_h = 0;
                local_asdu236_content.file_time.ms_l = 0;

                memcpy(temp_buf+buf_size,&local_asdu236_content,sizeof(ASDU236_CONTENT));
                buf_size += sizeof(ASDU236_CONTENT);
                
                list_num++;
            }

            if(list_num>=60)        // 一帧最多上送60个文件名
            {
                local_asdu236.list_num_l = LSB(list_num);
                local_asdu236.list_num_h = MSB(list_num);       
                memcpy(temp_buf,&local_asdu236,sizeof(ASDU236));
                
                addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
                
                checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
            
                list_num = 0;
                buf_size = sizeof(ASDU236);
            }
                        
            hour_count++;
            if(hour_count>=SERACH_PERIOD_IN_HOURS)      // 达到搜索时间段上限则退出
            {
                break;
            }
            
            local_timeval.tv_sec += 3600;
            if(local_timeval.tv_sec > end_timeval.tv_sec)
            {
                break;          // 已达搜索终点
            }
            
            gmtime_r((const time_t *)&local_timeval, &local_tm);        // 准备搜索下一个小时
            
        }while(1);

        if(list_num>0)      // 发送可能的最后一帧数据
        {
            local_asdu236.list_num_l = LSB(list_num);
            local_asdu236.list_num_h = MSB(list_num);       
            memcpy(temp_buf,&local_asdu236,sizeof(ASDU236));
            
            addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
            
            checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
        }

    }
    // 测试录波列表
    else if(asdu->wave_type==5)
    {
        list_num = 0;
        buf_size = sizeof(ASDU236);

        stat_ret = stat(TEST_WAVE_PATH,&file_stat);
        if(stat_ret<0) return -1;
    
        p_dir = opendir(TEST_WAVE_PATH);
        while (NULL != (p_ent=readdir(p_dir)) )
        {            
            if(strstr(p_ent->d_name,".DAT")==NULL) continue;

            // TR_YYYYMMDD_HHMMSS
            ret_val = sscanf(p_ent->d_name,"TR_%04u%02u%02u_%02u%02u%02u.DAT"
                                ,&local_year,&local_month,&local_day,&local_hour,&local_min,&local_sec);
            if(ret_val==6)
            {  
                local_tm.tm_sec = local_sec;
                local_tm.tm_min = local_min;
                local_tm.tm_hour = local_hour;
                local_tm.tm_mday = local_day;
                local_tm.tm_mon = local_month - 1;
                local_tm.tm_year = local_year - 1900;
                
                local_timeval.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
                if( (local_timeval.tv_sec < start_timeval.tv_sec) || (local_timeval.tv_sec > end_timeval.tv_sec) ) continue;       // 判断是否满足时间段条件
                
                local_asdu236_content.com_addr = dp->addr;
                memcpy(local_asdu236_content.file_name,p_ent->d_name,18);
                memset(local_asdu236_content.file_name+18,0,40-18);

                local_asdu236_content.file_time.year = local_year-2000;
                local_asdu236_content.file_time.month = local_month;
                local_asdu236_content.file_time.date = local_day;
                local_asdu236_content.file_time.hour = local_hour;
                local_asdu236_content.file_time.minu = local_min;
                local_asdu236_content.file_time.ms_h = MSB(local_sec*1000);
                local_asdu236_content.file_time.ms_l = LSB(local_sec*1000);

                memcpy(temp_buf+buf_size,&local_asdu236_content,sizeof(ASDU236_CONTENT));
                buf_size += sizeof(ASDU236_CONTENT);
                
                list_num++;
            }
            
            if(list_num>=60)        // 一帧最多上送60个文件名
            {
                local_asdu236.list_num_l = LSB(list_num);
                local_asdu236.list_num_h = MSB(list_num);       
                memcpy(temp_buf,&local_asdu236,sizeof(ASDU236));
                
                addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
                
                checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
            
                list_num = 0;
                buf_size = sizeof(ASDU236);
            }
        }
        closedir(p_dir);
        
        if(list_num>0)      // 发送可能的最后一帧数据
        {
            local_asdu236.list_num_l = LSB(list_num);
            local_asdu236.list_num_h = MSB(list_num);       
            memcpy(temp_buf,&local_asdu236,sizeof(ASDU236));
            
            addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
            
            checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
        }

    }
    // 暂态录波列表
    else
    {
        list_num = 0;
        buf_size = sizeof(ASDU236);
        file_count = 0;

        if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
            start_addr = pIec103->sram_wave_file->header.wave_addr;
        else
            start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                        &(pIec103->sram_wave_file->header.wave_num-1);
        
        for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
        {
            wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
#ifdef PCS996
//            PRINT_TIP_IEC103("file %d,name=%s",wave_addr,pIec103->sram_wave_file->content[wave_addr].wave_file_name);
            if(waveGetContent(pIec103->sram_wave_file->content[wave_addr].wave_file_name,&local_wave_content)<0)
                continue;
            p_wave_content = &local_wave_content;
//            PRINT_TIP_IEC103("find valid");
#else
            p_wave_content = &pIec103->sram_wave_file->content[wave_addr];
#endif
            local_comtrade_time_s = p_wave_content->nof_trig_time_s;
            local_comtrade_time_us = p_wave_content->nof_trig_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况
            
            local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;
//            PRINT_TIP_IEC103("wave %d,tv=%d,tv_usec=%d,org_us=%d"
//                   ,i,local_comtrade_time_s,local_comtrade_time_us,p_wave_content->nof_trig_time.tv_usec);
//            PRINT_TIP_IEC103("%d us=%lld",i,local_long_rpt_us);
            
//      
//            PRINT_TIP_IEC103("wave type=%d,extract=%d",asdu->wave_type,p_wave_content->wave_extract);
            // 全录波 或 抽取录波有效
            if( (asdu->wave_type==1) || (p_wave_content->wave_extract) )
            {
                if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
                {
                    local_asdu236_content.com_addr = dp->addr;
                    name_length = strlen(p_wave_content->wave_file_name);
                    memcpy(local_asdu236_content.file_name,p_wave_content->wave_file_name,name_length-1);
                    memset(local_asdu236_content.file_name+name_length-1,0,40-(name_length-1));
                    
                    gmtime_r((time_t *)&(p_wave_content->nof_trig_time_s), &local_tm);
                    if(local_tm.tm_year >= 100)
                    {
                        local_asdu236_content.file_time.year = local_tm.tm_year-100;
                    }
                    else
                    {
                        local_asdu236_content.file_time.year = local_tm.tm_year;
                    }
                    
                    local_asdu236_content.file_time.month = local_tm.tm_mon+1;
                    local_asdu236_content.file_time.date = local_tm.tm_mday;
                    local_asdu236_content.file_time.hour = local_tm.tm_hour;
                    local_asdu236_content.file_time.minu = local_tm.tm_min;
                    local_asdu236_content.file_time.ms_h = MSB(local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms);
                    local_asdu236_content.file_time.ms_l = LSB(local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms);
                    
                    memcpy(temp_buf+buf_size,&local_asdu236_content,sizeof(ASDU236_CONTENT));
                    buf_size += sizeof(ASDU236_CONTENT);
                    
                    file_count++;
                    list_num++;

                    if(list_num>=120)
                    {
//                        PRINT_TIP_IEC103("send transient filelist, file_count=%d, list_num=120",file_count);
                        
                        local_asdu236.list_num_l = LSB(list_num);
                        local_asdu236.list_num_h = MSB(list_num);
                   
                        memcpy(temp_buf+0,&local_asdu236,sizeof(ASDU236));
                        
                        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
                        
                        checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载

                        list_num = 0;
                        buf_size = sizeof(ASDU236);
                    }
                }
            }
        }

        if(pIec103->sram_wave_lock_file->header.wave_gate==pIec103->sram_wave_lock_file->header.wave_num)
            start_addr = pIec103->sram_wave_lock_file->header.wave_addr;
        else
            start_addr = (pIec103->sram_wave_lock_file->header.wave_addr-pIec103->sram_wave_lock_file->header.wave_gate)
                        &(pIec103->sram_wave_lock_file->header.wave_num-1);

        for(i=0;i<pIec103->sram_wave_lock_file->header.wave_gate;i++)
        {
            wave_addr = (start_addr+i)&(pIec103->sram_wave_lock_file->header.wave_num-1);
            p_wave_content = &pIec103->sram_wave_lock_file->content[wave_addr];

            local_comtrade_time_s = p_wave_content->nof_trig_time_s;
            local_comtrade_time_us = p_wave_content->nof_trig_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况
            
            local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

            // 全录波 或 抽取录波有效
            if( (asdu->wave_type==1) || (p_wave_content->wave_extract) )
            {
                if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
                {
                    local_asdu236_content.com_addr = dp->addr;
                    name_length = strlen(p_wave_content->wave_file_name);
                    memcpy(local_asdu236_content.file_name,p_wave_content->wave_file_name,name_length-1);
                    memset(local_asdu236_content.file_name+name_length-1,0,40-(name_length-1));
                    
                    gmtime_r((time_t *)&(p_wave_content->nof_trig_time_s), &local_tm);
                    if(local_tm.tm_year >= 100)
                    {
                        local_asdu236_content.file_time.year = local_tm.tm_year-100;
                    }
                    else
                    {
                        local_asdu236_content.file_time.year = local_tm.tm_year;
                    }
                    local_asdu236_content.file_time.month = local_tm.tm_mon+1;
                    local_asdu236_content.file_time.date = local_tm.tm_mday;
                    local_asdu236_content.file_time.hour = local_tm.tm_hour;
                    local_asdu236_content.file_time.minu = local_tm.tm_min;
                    local_asdu236_content.file_time.ms_h = MSB(local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms);
                    local_asdu236_content.file_time.ms_l = LSB(local_tm.tm_sec*1000+p_wave_content->nof_trig_time_ms);
                    
                    memcpy(temp_buf+buf_size,&local_asdu236_content,sizeof(ASDU236_CONTENT));
                    buf_size += sizeof(ASDU236_CONTENT);
                    
                    file_count++;
                    list_num++;
//                  PRINT_TIP_IEC103("find one,list_num=%d",list_num);

                    if(list_num>=120)
                    {
//                        PRINT_TIP_IEC103("send transient filelist, file_count=%d, list_num=120",file_count);
                        
                        local_asdu236.list_num_l = LSB(list_num);
                        local_asdu236.list_num_h = MSB(list_num);
                        
                        memcpy(temp_buf+0,&local_asdu236,sizeof(ASDU236));
                        
                        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
                        
                        checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载

                        list_num = 0;
                        buf_size = sizeof(ASDU236);
                    }
                }
            }
        }
        
        if(list_num>0)
        {
//            PRINT_TIP_IEC103("send transient filelist, file_count=%d, list_num=%d",file_count,list_num);
            
            local_asdu236.list_num_l = LSB(list_num);
            local_asdu236.list_num_h = MSB(list_num);
        
            memcpy(temp_buf+0,&local_asdu236,sizeof(ASDU236));
            
            addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
            
            checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载

            list_num = 0;
            buf_size = sizeof(ASDU236);
        }
    }


    local_asdu236.cont = 0;          // 无后续帧
    local_asdu236.list_num_l = 0;
    local_asdu236.list_num_h = 0;
    buf_size = sizeof(ASDU236);
    
    memcpy(temp_buf+0,&local_asdu236,sizeof(ASDU236));
    
    addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);          // 最终帧

    return 0;
}

void readCurrentRptNo(APP103 *dp, Uint8 spon_flag)
{
    WAVE_HEADER *p_wave_header=NULL;
    EVENT_HEADER *p_event_header=NULL;
    Uint8 num_type,i,j;
    Uint16 rpt_addr=0,rpt_no,rpt_num;
    int buf_size=0;
    char temp_buf[256],rpt_info[7];
    
    buf_size = 0;

    temp_buf[0] = TYP_DBG;
    temp_buf[1] = IEC103_VSQ;
    if(spon_flag)
    {
        temp_buf[2] = 0x01;         // 传送原因:突发
    }
    else
    {
        temp_buf[2] = COT_DBG;      // 传送原因:调试
    }
    temp_buf[3] = dp->addr;
    temp_buf[4] = DBG_CURRENT_RPTNO;
    buf_size += 5;

    num_type = 0x03;            // 动作、自检、变位三类报文
    memcpy(temp_buf+buf_size,&num_type,sizeof(num_type));
    buf_size += sizeof(num_type);
    
    for(i=0;i<num_type;i++)
    {
        rpt_num = 0;
        rpt_no = 0;
        
        if(i==0)    // 动作报文相关信息
        {
            if( (pIec103->rpt_form_in_item==0) && (*(pIec103->p_comm_test_enable)==0) )     // 报文不是按条，而是按次（保护应用），则从FLASH中取故障报告
            {
                p_wave_header = &pIec103->sram_wave_file->header;
        
                rpt_num = p_wave_header->wave_gate;
                if(rpt_num > 0)
                {
                    rpt_addr = (p_wave_header->wave_addr + p_wave_header->wave_num - 1) & (p_wave_header->wave_num - 1);        // 最新报文地址
                    rpt_no = pIec103->sram_wave_file->content[rpt_addr].fault_rpt_no;
                    if (pIec103->sram_wave_file->content[rpt_addr].history_rpt_flag)                                            // add by houxd, 2016-01-27, 防止历史报告被索引
                    {
                        rpt_num = 0;
                        rpt_no = 0;
                    }
                    else
                    {
                        rpt_num = 0;
                        for (j=0; j<p_wave_header->wave_gate; j++)
                        {
                            rpt_addr = (p_wave_header->wave_addr + p_wave_header->wave_num - 1 - j) & (p_wave_header->wave_num - 1);
                            if (pIec103->sram_wave_file->content[rpt_addr].history_rpt_flag)
                            {
                                rpt_num++;
                            } 
                            else
                            {
                                break;
                            }
                        }
                    }
                }
            }
            else
            {
                p_event_header = &pIec103->sram_trip_file->header;
        
                rpt_num = p_event_header->rpt_gate;
                if(rpt_num > 0)
                {
                    rpt_addr = (p_event_header->rpt_addr + p_event_header->rpt_num - 1) & (p_event_header->rpt_num - 1);        // 最新报文地址
                    rpt_no = pIec103->sram_trip_file->content[rpt_addr].rpt_item_no;
                }
            }
        }
        else if(i==1)       // 自检报文相关信息
        {
            p_event_header = &pIec103->sram_selfsuperv_file->header;
            
            rpt_num = p_event_header->rpt_gate;
            if(rpt_num > 0)
            {
                rpt_addr = (p_event_header->rpt_addr + p_event_header->rpt_num - 1) & (p_event_header->rpt_num - 1);        // 最新报文地址
                rpt_no = pIec103->sram_selfsuperv_file->content[rpt_addr].rpt_item_no;
            }            
        }
        else if(i==2)       // 变位报文相关信息
        {
            p_event_header = &pIec103->sram_binchg_file->header;
            
            rpt_num = p_event_header->rpt_gate;
            if(rpt_num > 0)
            {
                rpt_addr = (p_event_header->rpt_addr + p_event_header->rpt_num - 1) & (p_event_header->rpt_num - 1);        // 最新报文地址
                rpt_no = pIec103->sram_binchg_file->content[rpt_addr].rpt_item_no;
            }            
        }        
        
        rpt_info[0] = i+1;      // 报文类型 1:动作报文;2:自检报文;3:变位报文
        rpt_info[1] = LSB(rpt_num);
        rpt_info[2] = MSB(rpt_num);
        rpt_info[3] = LSB(REPORT_NO_MAX);
        rpt_info[4] = MSB(REPORT_NO_MAX);
        rpt_info[5] = LSB(rpt_no);
        rpt_info[6] = MSB(rpt_no);
        memcpy(temp_buf+buf_size,rpt_info,sizeof(rpt_info));
        buf_size += sizeof(rpt_info);
    }
    
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
        
    return;
}

