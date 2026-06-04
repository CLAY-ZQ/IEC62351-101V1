

//--------------------------------------------------------------------------------
//   Function: readDynaRecFileList
//      Input: 
//     Output: 
//     Return: void
//Description: 读取动态录波文件列表
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-11 13:45     时区由原来固定减8小时修改为由定值控制
//   Liuwei         2010-12-03 13:20     文件搜索时间范围末端不再延展以防止多送一个数据文件
//--------------------------------------------------------------------------------
int readDynaRecFileList(APP103 *dp,char* data)
{
    Uint16 send_dynarec_num_one_frame;
    int buf_size=0,i,j,send_frame_num,file_size=0;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    char app_frame_flag;
    Uint32 local_dynarec_start_s,local_dynarec_end_s,local_current_s,dynarec_60_s,local_time_t;
    static Uint32 dynarec_valid_file_timestamp[14*24*60];
    static Uint32 dynarec_valid_file_size[14*24*60];
    Uint32 dynarec_valid_file_num=0,sended_valid_frame_num=0;
    char local_file_name[64];
    struct tm tm_result,local_tm;
    Uint16 start_addr,start_60_addr;
    int local_year,local_month,local_day,local_hour,local_min;
    
//    PRINT_TIP_IEC103("103 in readDynaRecFileList");
    local_dynarec_start_s = (data[4]<<24) | (data[3]<<16) | (data[2]<<8) | data[1];
    local_dynarec_end_s = (data[8]<<24) | (data[7]<<16) | (data[6]<<8) | data[5];
    PRINT_TIP_IEC103("103 recv PMU读动态录波区间,start_s=%d,end_s=%d"
    ,(int)local_dynarec_start_s,(int)local_dynarec_end_s);

    // 由于文件是按整分钟存储的，消除掉非整分钟的秒,向两端延伸
    gmtime_r((const time_t *)&local_dynarec_start_s, &tm_result);
    if(tm_result.tm_sec)
        local_dynarec_start_s -= tm_result.tm_sec;  // 首端向前减
//    gmtime_r((const time_t *)&local_dynarec_end_s, &tm_result);
//    if(tm_result.tm_sec)
//        local_dynarec_end_s = local_dynarec_end_s-tm_result.tm_sec+60; // 末端向后加

//    PRINT_TIP_IEC103("---103 111 send PMU读动态录波区间,start_s=%d,end_s=%d"
//    ,(int)local_dynarec_start_s,(int)local_dynarec_end_s);
    // 剔除掉当前回退1分钟(1个文件)，向前60分钟(60个文件)，防止读写冲突出错
    local_current_s = (Uint32)time((time_t*)NULL)-pIec103->time_zone_total_second;
    if(local_dynarec_end_s>local_current_s)             // 不能比当前时间大
        local_dynarec_end_s = local_current_s;
 
//     PRINT_TIP_IEC103("---103 333 send PMU读动态录波区间,start_s=%d,end_s=%d"
//    ,(int)local_dynarec_start_s,(int)local_dynarec_end_s);

   if(local_dynarec_start_s>local_dynarec_end_s)
        local_dynarec_start_s = local_dynarec_end_s;

//    PRINT_TIP_IEC103("---103 444 send PMU读动态录波区间,start_s=%d,end_s=%d"
//    ,(int)local_dynarec_start_s,(int)local_dynarec_end_s);

    local_tm = tm_result;       // 初始化local_tm
    
    // 若小于60个满文件，则剔除上送最旧的60个文件
    if( pIec103->sram_dynarec_file->header.file_num< (pIec103->sram_dynarec_file->header.file_gate+60) )
    {
        if(pIec103->sram_dynarec_file->header.file_num==pIec103->sram_dynarec_file->header.file_gate)
            start_addr = pIec103->sram_dynarec_file->header.file_addr;
        else
            start_addr = (pIec103->sram_dynarec_file->header.file_addr-pIec103->sram_dynarec_file->header.file_gate)
                        %pIec103->sram_dynarec_file->header.file_num;
        start_60_addr = (start_addr+60)%pIec103->sram_dynarec_file->header.file_num;
        sscanf(pIec103->sram_dynarec_file->content[start_60_addr].file_name,"%04u%02u%02u%02u%02u.dyn"
                                ,&local_year,&local_month,&local_day,&local_hour,&local_min);
        local_tm.tm_year = local_year - 1900;
        local_tm.tm_mon = local_month - 1;
        local_tm.tm_mday = local_day;
        local_tm.tm_hour = local_hour;
        local_tm.tm_min = local_min;
        local_tm.tm_sec = 0;
        dynarec_60_s = mktime(&local_tm);        
//        PRINT_TIP_IEC103("****=======oldest dynafile name is %010lu",dynarec_60_s);
        dynarec_60_s -= pIec103->time_zone_total_second;
        if(local_dynarec_start_s<dynarec_60_s)
        {
            local_dynarec_start_s = dynarec_60_s;
            if(local_dynarec_start_s>local_dynarec_end_s)
                local_dynarec_start_s = local_dynarec_end_s;
        }
    }
//    PRINT_TIP_IEC103("---103 555 send PMU读动态录波区间,start_s=%d,end_s=%d"
//    ,(int)local_dynarec_start_s,(int)local_dynarec_end_s);
    
        
    // 先找出有效文件的个数，并据此计算出帧数
    while(local_dynarec_start_s<=local_dynarec_end_s)
    {
        local_time_t = local_dynarec_start_s + pIec103->time_zone_total_second;
        gmtime_r((const time_t *)&local_time_t, &local_tm);
        sprintf(local_file_name,"%s%04u%02u%02u%02u%02u.dyn"
                              ,DYNAREC_DIR
                              ,local_tm.tm_year+1900
                              ,local_tm.tm_mon+1
                              ,local_tm.tm_mday
                              ,local_tm.tm_hour
                              ,local_tm.tm_min);
        file_size = getOneFileSize(local_file_name);

        if(file_size<0)
        {
            PRINT_ERR_IEC103("getOneFileSize of %s < 0",local_file_name);
        }
        else
        {
            dynarec_valid_file_timestamp[dynarec_valid_file_num] = local_dynarec_start_s;
            dynarec_valid_file_size[dynarec_valid_file_num] = file_size;
            dynarec_valid_file_num++;
        }
        local_dynarec_start_s += 60;
    }
//    PRINT_TIP_IEC103("kkkkkkkkk dynarec num=%d",(int)dynarec_valid_file_num);
    
    send_frame_num = (dynarec_valid_file_num+511)/512; // 每帧最多包含512个波形长度,每个波形长度为8
    // 即使对应动态录波区间没有,也要回复一帧
    if(dynarec_valid_file_num==0)
        send_frame_num = 1;
    
    for(i=0;i<send_frame_num;i++)
    {
        buf_size = 0;
        setDbgFrameHead(dp,DBG_DYNAREC_FILE_LIST,temp_buf);
        buf_size += 5;
        
        temp_buf[buf_size++] = data[0];
        
        app_frame_flag = 0;
        if(i==send_frame_num-1)
            send_dynarec_num_one_frame = dynarec_valid_file_num%512;
        else
        {
            app_frame_flag |= GET_EWAVE_APP_CONT_BIT;
            send_dynarec_num_one_frame = 512;
        }
        // 第一帧
        if(i==0)
            app_frame_flag |= GET_EWAVE_APP_FIRST_FRAME_BIT;
        temp_buf[buf_size++] = app_frame_flag; // 应用层帧标志（起始帧、后续帧）

        temp_buf[buf_size++] = LSB(send_dynarec_num_one_frame);
        temp_buf[buf_size++] = MSB(send_dynarec_num_one_frame);
        
        for(j=0;j<send_dynarec_num_one_frame;j++)
        {
            temp_buf[buf_size++] = LLSB(dynarec_valid_file_timestamp[sended_valid_frame_num]);
            temp_buf[buf_size++] = LNLSB(dynarec_valid_file_timestamp[sended_valid_frame_num]);
            temp_buf[buf_size++] = LNMSB(dynarec_valid_file_timestamp[sended_valid_frame_num]);
            temp_buf[buf_size++] = LMSB(dynarec_valid_file_timestamp[sended_valid_frame_num]);
            temp_buf[buf_size++] = LLSB(dynarec_valid_file_size[sended_valid_frame_num]);
            temp_buf[buf_size++] = LNLSB(dynarec_valid_file_size[sended_valid_frame_num]);
            temp_buf[buf_size++] = LNMSB(dynarec_valid_file_size[sended_valid_frame_num]);
            temp_buf[buf_size++] = LMSB(dynarec_valid_file_size[sended_valid_frame_num]);
            sended_valid_frame_num++;
        }

//        PRINT_TIP_IEC103("send dynarec frame index=%d",i);
//        for(j=0;j<buf_size;j++)
//        {
//            if(j%16==0) printf("\n");
//            printf("%02X,",temp_buf[j]);
//        }
//        printf("\n\n");

        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    }

    return 0;
}


//--------------------------------------------------------------------------------
//   Function: readPmuEventID
//      Input: 
//     Output: 
//     Return: 
//Description: PMU读event
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue    2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                     造成TCPbuffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//   Liuwei        2010-12-03 13:22    由于PMU主站仅需启动报文匹配召唤暂态录波文件，因此每次整组仅上送首条启动报文
//--------------------------------------------------------------------------------
int readPmuEventID(APP103 *dp,char* data)
{
    Uint16 rpt_addr,start_addr,sended_event_num=0,local_str_len;
    static Uint16 event_rpt_index[2048];
    Uint16 valid_event_num,send_event_num_one_frame,local_event_type,local_send_ms,rpt_nof_no=0xffff;
    int buf_size=0,i,j,send_frame_num;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    char app_frame_flag,*local_desc_str;
    Uint32 local_event_start_s,local_event_end_s,local_event_time_s,local_send_s;
    DESCRIPTION *p_local_desc;
    EVENT_CONTENT *p_event_content;
    
    // 与祈忠协定，与103通信过程中为UTC时间，不是北京时间
    local_event_start_s = (data[4]<<24) | (data[3]<<16) | (data[2]<<8) | data[1];
    local_event_end_s = (data[8]<<24) | (data[7]<<16) | (data[6]<<8) | data[5];
//    PRINT_TIP_IEC103("103 recv PMU读事件,start_s=%d,end_s=%d"
//    ,(int)local_event_start_s,(int)local_event_end_s);
    
    if(pIec103->sram_trip_file->header.rpt_gate==pIec103->sram_trip_file->header.rpt_num)
        start_addr = pIec103->sram_trip_file->header.rpt_addr;
    else
        start_addr = (pIec103->sram_trip_file->header.rpt_addr-pIec103->sram_trip_file->header.rpt_gate)
                    &(pIec103->sram_trip_file->header.rpt_num-1);

    // 查找符合时间区间的条目动作报文
    valid_event_num = 0;
    for(i=0;i<pIec103->sram_trip_file->header.rpt_gate;i++)
    {
        rpt_addr = (start_addr+i)&(pIec103->sram_trip_file->header.rpt_num-1);
        local_event_time_s = pIec103->sram_trip_file->content[rpt_addr].rpt_time_s-pIec103->time_zone_total_second;
        if( (local_event_time_s>local_event_end_s) 
         || (local_event_time_s<local_event_start_s) ) continue;
         
        if(pIec103->sram_trip_file->content[rpt_addr].rpt_nof_no == rpt_nof_no) continue;       // 每次动作整组仅上送第一条报文
        rpt_nof_no = pIec103->sram_trip_file->content[rpt_addr].rpt_nof_no;
        
        event_rpt_index[valid_event_num] = rpt_addr;
        valid_event_num++;
//        PRINT_TIP_IEC103("event_num=%d",valid_event_num);
    }
    
    send_frame_num = (valid_event_num+63)/64; // 每帧最多包含64个报文,每个报文长度为(2+4+2+48+2)
    // 即使没有事件也要回复一帧
    if(valid_event_num==0)
        send_frame_num = 1;
    
    for(i=0;i<send_frame_num;i++)
    {
        buf_size = 0;
        setDbgFrameHead(dp,DBG_PMU_EVENT_ID,temp_buf);
        buf_size += 5;
        
        temp_buf[buf_size++] = data[0];
        
        app_frame_flag = 0;
        if(i==send_frame_num-1)
            send_event_num_one_frame = valid_event_num%64;
        else
        {
            app_frame_flag |= GET_EWAVE_APP_CONT_BIT;
            send_event_num_one_frame = 64;
        }
        // 第一帧
        if(i==0)
            app_frame_flag |= GET_EWAVE_APP_FIRST_FRAME_BIT;
        temp_buf[buf_size++] = app_frame_flag; // 应用层帧标志（起始帧、后续帧）

        temp_buf[buf_size++] = LSB(send_event_num_one_frame);
        temp_buf[buf_size++] = MSB(send_event_num_one_frame);
        
        for(j=0;j<send_event_num_one_frame;j++)
        {
            p_event_content = &pIec103->sram_trip_file->content[event_rpt_index[sended_event_num]];
            if (p_event_content->item_index >= pIec103->trip_refer_table->num) continue;     // 防错处理

            local_event_type = p_event_content->event_type;
            temp_buf[buf_size++] = LSB(local_event_type);
            temp_buf[buf_size++] = MSB(local_event_type);
            local_send_s = p_event_content->rpt_time_s;
            local_send_s -= pIec103->time_zone_total_second;
            temp_buf[buf_size++] = LLSB(local_send_s);
            temp_buf[buf_size++] = LNLSB(local_send_s);
            temp_buf[buf_size++] = LNMSB(local_send_s);
            temp_buf[buf_size++] = LMSB(local_send_s);
            local_send_ms = p_event_content->rpt_time_ms;
            temp_buf[buf_size++] = LSB(local_send_ms);
            temp_buf[buf_size++] = MSB(local_send_ms);
            
            p_local_desc = pIec103->trip_description[p_event_content->item_index];
            local_desc_str = descDesc(p_local_desc,pIec103->language_type);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("trip_description descDesc failed\n");
                return 0;
            }
            local_str_len = strlen(local_desc_str);
            strcpy(temp_buf+buf_size,local_desc_str);
            buf_size += local_str_len;
            memset(temp_buf+buf_size,' ',48-local_str_len);
            buf_size += 48-local_str_len;

            temp_buf[buf_size++] = 0; // et_attach_type
            temp_buf[buf_size++] = 0;
            
            sended_event_num++;
        }
//        sended_event_num += send_event_num_one_frame;
//        PRINT_TIP_IEC103("send event frame index=%d",i);
//        for(j=0;j<buf_size;j++)
//        {
//            if(j%16==0) printf("\n");
//            printf("%02X,",temp_buf[j]);
//        }
//        printf("\n\n");

        addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
//        checkMsgToSend();
    }
        
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: readPmuComtradeDir
//      Input: 
//     Output: 
//     Return: 
//Description: PMU读comtrade文件目录
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue    2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                     造成TCPbuffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
int readPmuComtradeDir(APP103 *dp,char* data)
{
    Uint16 wave_addr,start_addr,sended_comtrade_num=0,local_str_len;
    static Uint16 wave_rpt_index[2048];
    Uint16 valid_comtrade_num,send_comtrade_num_one_frame;
    int buf_size=0,i,j,send_frame_num;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    char app_frame_flag,local_buf[256];
    Uint32 local_comtrade_start_s,local_comtrade_end_s,local_comtrade_time_s;
    WAVE_CONTENT *p_wave_content;
#ifdef PCS996
    WAVE_CONTENT local_wave_content;
#endif
    struct tm local_tm;  
    
    local_comtrade_start_s = (data[4]<<24) | (data[3]<<16) | (data[2]<<8) | data[1];
    local_comtrade_end_s = (data[8]<<24) | (data[7]<<16) | (data[6]<<8) | data[5];
//    PRINT_TIP_IEC103("103 recv PMU读暂态目录,start_s=%d,end_s=%d"
//    ,(int)local_comtrade_start_s,(int)local_comtrade_end_s);
    
    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        start_addr = pIec103->sram_wave_file->header.wave_addr;
    else
        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                    &(pIec103->sram_wave_file->header.wave_num-1);

    // 查找符合时间区间的波形报文
    valid_comtrade_num = 0;
    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
    {
        wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
        local_comtrade_time_s = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_s-pIec103->time_zone_total_second;
        
        if( (local_comtrade_time_s>local_comtrade_end_s) 
         || (local_comtrade_time_s<local_comtrade_start_s) ) continue;
        
        wave_rpt_index[valid_comtrade_num] = wave_addr;
        valid_comtrade_num++;
//        PRINT_TIP_IEC103("valid_comtrade_num=%d",valid_comtrade_num);
    }
    
    send_frame_num = (valid_comtrade_num+31)/32; // 每帧最多包含32个报文,每个报文长度为128
    // 若对应时间段无波形,则也要回复1帧
    if(valid_comtrade_num==0)
        send_frame_num = 1;
    
    for(i=0;i<send_frame_num;i++)
    {
        buf_size = 0;
        setDbgFrameHead(dp,DBG_PMU_COMTRADE_DIR,temp_buf);
        buf_size += 5;
        
        temp_buf[buf_size++] = data[0];
        
        app_frame_flag = 0;
        if(i==send_frame_num-1)
            send_comtrade_num_one_frame = valid_comtrade_num%32;
        else
        {
            app_frame_flag |= GET_EWAVE_APP_CONT_BIT;
            send_comtrade_num_one_frame = 32;
        }
        // 第一帧
        if(i==0)
            app_frame_flag |= GET_EWAVE_APP_FIRST_FRAME_BIT;
        temp_buf[buf_size++] = app_frame_flag; // 应用层帧标志（起始帧、后续帧）

        temp_buf[buf_size++] = LSB(send_comtrade_num_one_frame);
        temp_buf[buf_size++] = MSB(send_comtrade_num_one_frame);
        
        for(j=0;j<send_comtrade_num_one_frame;j++)
        {
#ifdef PCS996
            if(waveGetContent(pIec103->sram_wave_file->content[wave_rpt_index[sended_comtrade_num]].wave_file_name,&local_wave_content)<0)
                return -1;
            p_wave_content = &local_wave_content;
#else
            p_wave_content = &pIec103->sram_wave_file->content[wave_rpt_index[sended_comtrade_num]];
#endif
            local_str_len = strlen(p_wave_content->wave_file_name);
            if(local_str_len>=64)
            {
                memcpy(temp_buf+buf_size,p_wave_content->wave_file_name,64);
                buf_size += 64;
                memcpy(temp_buf+buf_size,p_wave_content->wave_file_name,64);
                buf_size += 64;
            }
            else
            {
                // HD-xxxxxxxx-20081128190144-04800
                // 4800为录波频率
                gmtime_r((time_t *)&(p_wave_content->nof_trig_time_s), &local_tm);

                // 空出8个IDCODE
                sprintf(local_buf,"HD-xxxxxxxx-%04d%02d%02d%02d%02d%02d%03d-%05d.cfg"
                ,local_tm.tm_year+1900,local_tm.tm_mon+1,local_tm.tm_mday
                ,local_tm.tm_hour,local_tm.tm_min,local_tm.tm_sec
                ,(int)(p_wave_content->nof_trig_time_ms),p_wave_content->wave_fan[0].freq);

                strcpy(temp_buf+buf_size,local_buf);
                local_str_len = strlen(local_buf);
                buf_size += local_str_len;
                memset(temp_buf+buf_size,0,64-local_str_len);
                buf_size += 64-local_str_len;

                // 空出8个IDCODE
                sprintf(local_buf,"HD-xxxxxxxx-%04d%02d%02d%02d%02d%02d%03d-%05d.dat"
                ,local_tm.tm_year+1900,local_tm.tm_mon+1,local_tm.tm_mday
                ,local_tm.tm_hour,local_tm.tm_min,local_tm.tm_sec
                ,(int)(p_wave_content->nof_trig_time_ms),p_wave_content->wave_fan[0].freq);

                strcpy(temp_buf+buf_size,local_buf);
                local_str_len = strlen(local_buf);
                buf_size += local_str_len;
                memset(temp_buf+buf_size,0,64-local_str_len);
                buf_size += 64-local_str_len;
            }
            sended_comtrade_num++;
        }
//        sended_comtrade_num += send_comtrade_num_one_frame;
//        PRINT_TIP_IEC103("send wave frame index=%d",i);
//        for(j=0;j<buf_size;j++)
//        {
//            if(j%16==0) printf("\n");
//            printf("%02X,",temp_buf[j]);
//        }
//        printf("\n\n");

        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    }
        
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: readPmuComtradeFile
//      Input: 
//     Output: 
//     Return: 
//Description: PMU读comtrade文件
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue    2010-09-21 11:30    TCP报文缓存由8012改成8192,应用程序中发送缓存都定义的为8192
//                                     造成TCPbuffer可能溢出,使用宏SOCK_BUFFER_MAX_LENGTH定义定义buffer最大长度
//--------------------------------------------------------------------------------
int readPmuComtradeFile(APP103 *dp,char* data)
{
    Uint16 wave_addr,start_addr,sended_comtrade_num=0;
    static Uint16 wave_rpt_index[2048];
    Uint16 valid_comtrade_num,send_comtrade_num_one_frame;
    int buf_size=0,i,j,send_frame_num;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    char app_frame_flag;
    Uint32 local_comtrade_start_s,local_comtrade_end_s,local_comtrade_time_s;
    Uint16 local_comtrade_time_ms;
    Uint32 local_comtrade_start_us,local_comtrade_end_us;
    WAVE_CONTENT *p_wave_content;
#ifdef PCS996
    WAVE_CONTENT local_wave_content;
#endif
    int32 file_size;
    char fname[128];
    unsigned long long local_long_start_us,local_long_end_us;
    unsigned long long local_long_rpt_us;
    
    local_comtrade_start_s = (data[4]<<24) | (data[3]<<16) | (data[2]<<8) | data[1];
    local_comtrade_end_s = (data[8]<<24) | (data[7]<<16) | (data[6]<<8) | data[5];
    local_comtrade_start_us = (data[12]<<24) | (data[11]<<16) | (data[10]<<8) | data[9];
    local_comtrade_end_us = (data[16]<<24) | (data[15]<<16) | (data[14]<<8) | data[13];
//    PRINT_TIP_IEC103("103 recv PMU读暂态文件,start_s=%d,end_s=%d,start_us=%d,end_us=%d"
//    ,(int)local_comtrade_start_s,(int)local_comtrade_end_s,(int)local_comtrade_start_us,(int)local_comtrade_end_us);
    
    if(pIec103->sram_wave_file->header.wave_gate==pIec103->sram_wave_file->header.wave_num)
        start_addr = pIec103->sram_wave_file->header.wave_addr;
    else
        start_addr = (pIec103->sram_wave_file->header.wave_addr-pIec103->sram_wave_file->header.wave_gate)
                    &(pIec103->sram_wave_file->header.wave_num-1);

    local_long_start_us = ((unsigned long long)local_comtrade_start_s)*1000000+local_comtrade_start_us;
    local_long_end_us = ((unsigned long long)local_comtrade_end_s)*1000000+local_comtrade_end_us;
    // 查找符合时间区间的波形报文
    valid_comtrade_num = 0;
    for(i=0;i<pIec103->sram_wave_file->header.wave_gate;i++)
    {
        wave_addr = (start_addr+i)&(pIec103->sram_wave_file->header.wave_num-1);
        local_comtrade_time_s = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_s-pIec103->time_zone_total_second;
        local_comtrade_time_ms = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_ms;

        local_long_rpt_us = ((unsigned long long)local_comtrade_time_s) * 1000000 + local_comtrade_time_ms * 1000;
        if( (local_long_rpt_us>local_long_end_us) 
         || (local_long_rpt_us<local_long_start_us) ) continue;

        wave_rpt_index[valid_comtrade_num] = wave_addr;
        valid_comtrade_num++;
    }
    
    send_frame_num = (valid_comtrade_num+127)/128; // 每帧最多包含128个NOF号,每个NOF长度为2
    
    // 若对应时间段无波形,则也要回复1帧
    if(valid_comtrade_num==0)
        send_frame_num = 1;
    
    for(i=0;i<send_frame_num;i++)
    {
//        PRINT_TIP_IEC103("send_frame_num=%d",send_frame_num);
        buf_size = 0;
        setDbgFrameHead(dp,DBG_PMU_COMTRADE_FILE,temp_buf);
        buf_size += 5;
        
        temp_buf[buf_size++] = data[0];
        
        app_frame_flag = 0;
        if(i==send_frame_num-1)
            send_comtrade_num_one_frame = valid_comtrade_num%128;
        else
        {
            app_frame_flag |= GET_EWAVE_APP_CONT_BIT;
            send_comtrade_num_one_frame = 128;
        }
        // 第一帧
        if(i==0)
            app_frame_flag |= GET_EWAVE_APP_FIRST_FRAME_BIT;
        temp_buf[buf_size++] = app_frame_flag; // 应用层帧标志（起始帧、后续帧）

        temp_buf[buf_size++] = LSB(send_comtrade_num_one_frame);
        temp_buf[buf_size++] = MSB(send_comtrade_num_one_frame);
        
        for(j=0;j<send_comtrade_num_one_frame;j++)
        {
#ifdef PCS996
            if(waveGetContent(pIec103->sram_wave_file->content[wave_rpt_index[sended_comtrade_num]].wave_file_name,&local_wave_content)<0)
                return -1;
            p_wave_content = &local_wave_content;
#else
            p_wave_content = &pIec103->sram_wave_file->content[wave_rpt_index[sended_comtrade_num]];
#endif
            temp_buf[buf_size++] = LSB(p_wave_content->nof);
            temp_buf[buf_size++] = MSB(p_wave_content->nof);

            local_comtrade_time_s = p_wave_content->nof_trig_time_s-pIec103->time_zone_total_second;
            local_comtrade_time_ms = p_wave_content->nof_trig_time_ms;
            temp_buf[buf_size++] = LLSB(local_comtrade_time_s);
            temp_buf[buf_size++] = LNLSB(local_comtrade_time_s);
            temp_buf[buf_size++] = LNMSB(local_comtrade_time_s);
            temp_buf[buf_size++] = LMSB(local_comtrade_time_s);
            temp_buf[buf_size++] = LSB(local_comtrade_time_ms);
            temp_buf[buf_size++] = MSB(local_comtrade_time_ms);
//            PRINT_TIP_IEC103("comtrade file nof=%d, utc_s=%lds, time_ms=%dms",p_wave_content->nof,local_comtrade_time_s,local_comtrade_time_ms);

            sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"CFG");
            file_size = getOneFileSize(fname);
            if(file_size<0)
            {
                PRINT_ERR_IEC103("getOneFileSize of %s < 0",fname);
            }
            temp_buf[buf_size++] = LLSB(file_size);
            temp_buf[buf_size++] = LNLSB(file_size);
            temp_buf[buf_size++] = LNMSB(file_size);
            temp_buf[buf_size++] = LMSB(file_size);
//            PRINT_TIP_IEC103("cfg file size=%d",(int)file_size);

            sprintf(fname,"%s%s%s",WAVE_REC_LOCAL_DIR,p_wave_content->wave_file_name,"DAT");
            file_size = getOneFileSize(fname);
            if(file_size<0)
            {
                PRINT_ERR_IEC103("getOneFileSize of %s < 0",fname);
            }
            temp_buf[buf_size++] = LLSB(file_size);
            temp_buf[buf_size++] = LNLSB(file_size);
            temp_buf[buf_size++] = LNMSB(file_size);
            temp_buf[buf_size++] = LMSB(file_size);
//            PRINT_TIP_IEC103("dat file size=%d",(int)file_size);
            
            sended_comtrade_num++;
            
        }
//        sended_comtrade_num += send_comtrade_num_one_frame;
//        PRINT_TIP_IEC103("send NOF frame index=%d",i);
//        for(j=0;j<buf_size;j++)
//        {
//            if(j%16==0) printf("\n");
//            printf("%02X,",temp_buf[j]);
//        }
//        printf("\n\n");

        addL1ListBufWithCheck(dp,temp_buf,FUNRCD,buf_size);
    }
        
    return 0;
}

