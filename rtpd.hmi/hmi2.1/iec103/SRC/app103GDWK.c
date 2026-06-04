
#include "app103GDWK.h"

// 通用分类服务总查询
int gdwkGenrtAsdu42Gs(APP103 *dp,Uint8 rii)
{
    int i,m;
    int vsq=0,buf_size=0;
    GDWK_ASDU42_A local_asdu42_a;
    GDWK_ASDU42_B local_asdu42_b;
    REFPARAMETER* refer_table;
    Uint16 *p_gin_value;
    SIGNAL_VALUE **p_signal_val;
    Uint8 *p_ctrl_value;
    IN_VALUE *p_in_value;
    char temp_buf[256];
    DESCRIPTION **pp_signal_desc;

//    PRINT_TIP_IEC103("exec");

    local_asdu42_a.type = 0x2a;
//    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu42_a.cot = 9;
    local_asdu42_a.com_addr = dp->addr;
    local_asdu42_a.vsq = 0;
    memcpy(temp_buf+buf_size, &local_asdu42_a, sizeof(GDWK_ASDU42_A));
    buf_size = sizeof(GDWK_ASDU42_A);
                    
    for(m=0;m<3;m++)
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
        else
        {
            refer_table = pIec103->binchg_refer_table;
            p_gin_value = pIec103->p_binchg_gin_value;
            p_signal_val = pIec103->p_binchg_value;
            p_ctrl_value = pIec103->p_binchg_ctrl_value;
            pp_signal_desc = pIec103->binchg_description;
        }

        if(refer_table->num == 0) continue;

        for(i=0;i<refer_table->num;i++)
        {
            if(p_ctrl_value[i]==0) continue;

            if(vsq == 0)
            {
                buf_size = sizeof(GDWK_ASDU42_A);
            }

            local_asdu42_b.gin_l = LSB(p_gin_value[i]);
            local_asdu42_b.gin_h = MSB(p_gin_value[i]);
            p_in_value = getInVarVal(p_signal_val[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("GS getInVarVal NULL");
                return -1;
            }

            if(    (pp_signal_desc[i])
                && (pp_signal_desc[i]->is_dps)
                && (m==2))
            {
                local_asdu42_b.dpi = (p_in_value->c_value>>6)&0x03;
            }
            else
            {
                local_asdu42_b.dpi = (p_in_value->c_value&0x01) + 1;
            }
                      
            memcpy(temp_buf+buf_size, &local_asdu42_b, sizeof(GDWK_ASDU42_B));
            buf_size += sizeof(GDWK_ASDU42_B);

            vsq++;
            
            if(vsq >= 64)            
            {
                temp_buf[1] = vsq;                      // 更新VSQ, 双点信息个数
                
                memcpy(temp_buf+buf_size, &rii, 1);     // 扫描序号SCN
                buf_size += 1;

                addL1ListBufWithCheck(dp, temp_buf, FUNGI, buf_size);
                vsq = 0;
            }
        }
        if(vsq > 0)
        {
            temp_buf[1] = vsq;                          // 更新VSQ, 双点信息个数
            
            memcpy(temp_buf+buf_size, &rii, 1);         // 扫描序号SCN
            buf_size += 1;
            
            addL1ListBufWithCheck(dp, temp_buf, FUNGI, buf_size);
            vsq = 0;
        }
    }

    return 0;
}

// 配置版本信息
void gdwkGenrtAsdu70(APP103 *dp, Uint16 config_ver, Uint8 cot_type)
{
    GDWK_ASDU70 local_asdu70;

//    PRINT_ERR_IEC103("config_version, cot=%d",cot_type);
    
    local_asdu70.type = 0x46;
    local_asdu70.vsq = 0x01;
    local_asdu70.cot = cot_type;
    local_asdu70.com_addr = dp->addr;
    local_asdu70.fun = 0xff;
    local_asdu70.inf = 0xff;
    local_asdu70.cfg_ver_l = LSB(config_ver);     // 配置版本信息
    local_asdu70.cfg_ver_h = MSB(config_ver);

    addL1ListBufWithCheck(dp, (char *)&local_asdu70, FUNSOE, sizeof(GDWK_ASDU70));

    return;
}

// 定值版本信息
void gdwkGenrtAsdu71(APP103 *dp, Uint16 setting_ver)
{
    GDWK_ASDU71 local_asdu71;

//    PRINT_ERR_IEC103("setting_version");
    
    local_asdu71.type = 0x47;
    local_asdu71.vsq = 0x01;
    local_asdu71.cot = 0x01;
    local_asdu71.com_addr = dp->addr;
    local_asdu71.fun = 0xff;
    local_asdu71.inf = 0xff;
    local_asdu71.setting_ver_l = LSB(setting_ver);     // 定值版本信息
    local_asdu71.setting_ver_h = MSB(setting_ver);

    addL1ListBufWithCheck(dp, (char *)&local_asdu71, FUNSOE, sizeof(GDWK_ASDU71));

    return;
}

// 在线实测数据上送
void gdwkGenrtAsdu80(APP103 *dp, Uint8 rii)
{
    GDWK_ASDU80_A local_asdu80_a;
    GDWK_ASDU80_B local_asdu80_b;
    static char temp_buf[SOCK_BUFFER_MAX_LENGTH];
    int i,j,buf_size=0,ngd_pos,count;
    REFPARAMETER* refer_table;
    Uint16 *p_gin_value,data_pos_start,data_pos_end;
    SIGNAL_VALUE **p_signal_val;
    Uint8 *p_ctrl_value;
    IN_VALUE *p_in_value;
    DESCRIPTION *p_signal_desc;
    float local_float_value=0;
    int local_int_value=0;
    double local_double_value;
    Uint32 const *lv_p_data;
    DESCRIPTION **pp_signal_desc;

//    PRINT_TIP_IEC103("exec");
            
    dp->ngd_count = 0;
    
    local_asdu80_a.type = 0x50;
    local_asdu80_a.vsq = 0x81;
    local_asdu80_a.cot = 0x2a;
    local_asdu80_a.com_addr = dp->addr;
    local_asdu80_a.fun = 0xfe;
    local_asdu80_a.inf = 0xf1;
    local_asdu80_a.rii = rii;
    getCurrentSevenTime(&local_asdu80_a.smpl_time);
    
    memcpy(temp_buf+buf_size, &local_asdu80_a, sizeof(GDWK_ASDU80_A));
    buf_size = sizeof(GDWK_ASDU80_A);
    
    // 运行方式字、过载模式字内容
    temp_buf[buf_size++] = pIec103->section_mode_valid_num*2;
    if(pIec103->section_mode_valid_num > 0)
    {
        data_pos_start = buf_size;
        
        // 正码内容记录
        for(i=0; i<pIec103->section_mode_refer_table->num; i++)
        {
            if(pIec103->p_section_mode_ctrl_value[i] == 0) continue;
            
            p_signal_desc = pIec103->section_mode_description[i];
            if(p_signal_desc==NULL)
            {
                PRINT_ERR_IEC103("section_mode_description is NULL, index=%d",i);
                return;
            }
                
            p_in_value = getInVarVal(pIec103->p_section_mode_value[i]);
            if(p_in_value==NULL)
            {
                PRINT_ERR_IEC103("p_section_mode_value getInVarVal NULL, index=%d",i);
                return;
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
            
            temp_buf[buf_size++] = local_int_value&0xff;
            temp_buf[buf_size++] = (local_int_value>>8)&0xff;
        }
        
        data_pos_end = buf_size;
        
        // 反码内容记录
        for(i=data_pos_start; i<data_pos_end; i++)
        {
            temp_buf[buf_size++] = ~temp_buf[i];
        }    
    }
        
    // NGD信息位置记录
    ngd_pos = buf_size++;    
    data_pos_start = buf_size;
        
    // 上送开关状态量信息
    refer_table = pIec103->binchg_refer_table;
    p_gin_value = pIec103->p_binchg_gin_value;
    p_signal_val = pIec103->p_binchg_value;
    p_ctrl_value = pIec103->p_binchg_ctrl_value;
    pp_signal_desc = pIec103->binchg_description;

    count = 0;
    buf_size = data_pos_start;
    for(i=0;i<refer_table->num;i++)
    {
        if(p_ctrl_value[i]==0) continue;
    
        local_asdu80_b.gin_l = LSB(p_gin_value[i]);
        local_asdu80_b.gin_h = MSB(p_gin_value[i]);
        local_asdu80_b.kod = 0x01;
        local_asdu80_b.gdd_type = 0x03;
        local_asdu80_b.gdd_size = 0x01;
        local_asdu80_b.gdd_num = 0x01;        
        p_in_value = getInVarVal(p_signal_val[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("binchg info getInVarVal NULL");
            return;
        }
        if((pp_signal_desc[i]) && (pp_signal_desc[i]->is_dps))
        {
            local_asdu80_b.value[0] = (p_in_value->c_value>>6)&0x03;
        } 
        else
        {
            local_asdu80_b.value[0] = (p_in_value->c_value&0x01) + 1;
        }
                  
        memcpy(temp_buf+buf_size, &local_asdu80_b, 7);
        for(j=0;j<7;j++) temp_buf[buf_size+7+j] = ~temp_buf[buf_size+j];
        buf_size += 14;
    
        count++;
        if(count >= 64)
        {
            temp_buf[ngd_pos] = count|0x80|dp->ngd_count;                        // 更新NGD
            dp->ngd_count ^= 0x40;
            
            addL1ListBufWithCheck(dp, temp_buf, FUNSOE, buf_size);
            checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
            
            buf_size = data_pos_start;
            count = 0;
        }
    }
    if(count > 0)            
    {
        temp_buf[ngd_pos] = count|0x80|dp->ngd_count;                        // 更新NGD
        dp->ngd_count ^= 0x40;
                    
        addL1ListBufWithCheck(dp, temp_buf, FUNSOE, buf_size);        
    }

    // 上送断面方式状态量信息
    refer_table = pIec103->section_mode_refer_table;
    p_gin_value = pIec103->p_section_mode_gin_value;
    p_signal_val = pIec103->p_section_mode_value;
    p_ctrl_value = pIec103->p_section_mode_ctrl_value;  
    
    count = 0;
    buf_size = data_pos_start;
    for(i=0;i<refer_table->num;i++)
    {
        if(p_ctrl_value[i]==0) continue;
    
        local_asdu80_b.gin_l = LSB(p_gin_value[i]);
        local_asdu80_b.gin_h = MSB(p_gin_value[i]);
        local_asdu80_b.kod = 0x01;
        local_asdu80_b.gdd_type = 0x03;
        local_asdu80_b.gdd_size = 0x01;
        local_asdu80_b.gdd_num = 0x01;        

        p_signal_desc = pIec103->section_mode_description[i];
        if(p_signal_desc==NULL)
        {
            PRINT_ERR_IEC103("section_mode_description is NULL, index=%d",i);
            return;
        }

        p_in_value = getInVarVal(p_signal_val[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("section info getInVarVal NULL");
            return;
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

        local_asdu80_b.value[0] = local_int_value & 0x7f;
                  
        memcpy(temp_buf+buf_size, &local_asdu80_b, 7);
        for(j=0;j<7;j++) temp_buf[buf_size+7+j] = ~temp_buf[buf_size+j];
        buf_size += 14;
    
        count++;
        if(count >= 64)
        {
            temp_buf[ngd_pos] = count|0x80|dp->ngd_count;                        // 更新NGD
            dp->ngd_count ^= 0x40;
            
            addL1ListBufWithCheck(dp, temp_buf, FUNSOE, buf_size);
            checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
            
            buf_size = data_pos_start;
            count = 0;
        }
    }
    if(count > 0)            
    {
        temp_buf[ngd_pos] = count|0x80|dp->ngd_count;                        // 更新NGD
        dp->ngd_count ^= 0x40;
                    
        addL1ListBufWithCheck(dp, temp_buf, FUNSOE, buf_size);        
    }

    // 上送模拟量信息
    refer_table = pIec103->analog_refer_table;
    p_gin_value = pIec103->p_analog_gin_value;
    p_signal_val = pIec103->p_analog_value;
    p_ctrl_value = pIec103->p_analog_ctrl_value;

    buf_size = data_pos_start;
    count = 0;
    for(i=0;i<pIec103->all_analog_content_num;i++)
    {
        if(p_ctrl_value[i]==0) continue;
        p_signal_desc = pIec103->analog_description[i];
    
        local_asdu80_b.gin_l = LSB(p_gin_value[i]);
        local_asdu80_b.gin_h = MSB(p_gin_value[i]);
        local_asdu80_b.kod = 0x01;
        local_asdu80_b.gdd_type = 0xd3;             // 广东稳控103自定义数据类型211
        local_asdu80_b.gdd_size = 0x05;
        local_asdu80_b.gdd_num = 0x01;        
        p_in_value = getInVarVal(p_signal_val[i]);
        if(p_in_value==NULL)
        {
            PRINT_ERR_IEC103("analog info getInVarVal NULL");
            return;
        }

        if(p_signal_desc->type == FLOAT_TYPE)
        {
            local_float_value = p_in_value->f_value;
            if(p_signal_desc->config.d_float.prm>1e-3)
                local_float_value = local_float_value*p_signal_desc->config.d_float.norm/p_signal_desc->config.d_float.prm;
            if( strcmp(p_signal_desc->unit,mS_str)==0 )
                local_float_value /= 1000.0;
                
            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++) local_asdu80_b.value[j] = (*lv_p_data >> (j * 8)) & 0xff;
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

            lv_p_data = (Uint32 const *)(&local_float_value);
            for(j=0;j<4;j++) local_asdu80_b.value[j] = (*lv_p_data >> (j * 8)) & 0xff;
        }
        local_asdu80_b.value[4] = 0;
                  
        memcpy(temp_buf+buf_size, &local_asdu80_b, 11);
        for(j=0;j<11;j++) temp_buf[buf_size+11+j] = ~temp_buf[buf_size+j];
        buf_size += 22;
    
        count++;
        if(count >= 32)            
        {
            temp_buf[ngd_pos] = count|0x80|dp->ngd_count;                        // 更新NGD
            dp->ngd_count ^= 0x40;
            
            addL1ListBufWithCheck(dp, temp_buf, FUNSOE, buf_size);
            checkMsgToSend(); // 加入本句，一帧一帧的发，减少网络负载
            
            buf_size = data_pos_start;
            count = 0;
        }            
    }

    // 无论count是否为0，最后一个尾帧都要送出以表示无后续帧
    temp_buf[ngd_pos] = count|dp->ngd_count;                        // 更新NGD
                    
    addL1ListBufWithCheck(dp, temp_buf, FUNSOE, buf_size);

    return;
}

// 主站召唤在线实测数据
int gdwkGetOnlineMeasure(APP103 *dp,GDWK_ASDU79 *asdu)
{       
    if(ethernet_protocol!=ETHERNET_PROTOCOL_GDWK_103) return NORMAL_ERROR;  // 广东稳控103专用
        
    if(asdu->vsq != 0x81) return NORMAL_ERROR;
    if(asdu->cot != 0x2a) return NORMAL_ERROR;
    if(asdu->fun != 0xfe) return NORMAL_ERROR;
    if(asdu->inf != 0xfc) return NORMAL_ERROR;

    if(pIec103->mon_block_state)
    {
        gsGiEnd(dp, asdu->rii);
        return NORMAL_SUCCESS;
    }

//    PRINT_TIP_IEC103("exec");

    gdwkGenrtAsdu80(dp, asdu->rii);

    return NORMAL_SUCCESS;       
}

// 主站召唤文件目录
int gdwkGetFileList(APP103 *dp, GDWK_ASDU219 *asdu)
{       
    Uint32 local_ms;
    struct tm local_tm;

    if(ethernet_protocol!=ETHERNET_PROTOCOL_GDWK_103) return NORMAL_ERROR;  // 广东稳控103专用
        
    if(asdu->vsq != 0x81) return NORMAL_ERROR;
    if(asdu->cot != 0x82) return NORMAL_ERROR;
    if(asdu->fun != 0xff) return NORMAL_ERROR;
    if(asdu->inf != 0x00) return NORMAL_ERROR;
        
//    PRINT_TIP_IEC103("exec");
    
    dp->filetrans_tripflag = asdu->trip_flag;
    dp->filetrans_stageflag = asdu->stage_flag;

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

    dp->filetrans_time_start.tv_sec = mktime(&local_tm);             // 把tm结构表示的时间转化为time_t结构表示的时间
    dp->filetrans_time_start.tv_usec = local_ms%1000*1000;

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

    dp->filetrans_time_end.tv_sec = mktime(&local_tm);              // 把tm结构表示的时间转化为time_t结构表示的时间
    dp->filetrans_time_end.tv_usec = local_ms%1000*1000;

    genrtAsdu222(dp,0,IEC103_WAVE_LIST_GDWK219);

    return NORMAL_SUCCESS;       
}

// 上送历史整组动作报文
int gdwkGetOldEventTrip(APP103 *dp,unsigned long long local_long_start_us,unsigned long long local_long_end_us)
{
    Uint16 start_addr,wave_addr,rpt_addr;
    unsigned long long local_long_rpt_us;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;
    WAVE_CONTENT *p_wave_content;
    int k;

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

// 上送历史条目报文（自检、变位）
int gdwkGetOldEventItem(APP103 *dp,unsigned long long local_long_start_us,unsigned long long local_long_end_us,EVENT_FILE *p_event_file,Uint8 type)
{
    Uint16 start_addr,rpt_addr;
    int k;
    unsigned long long local_long_rpt_us;
    Uint32 local_comtrade_time_s,local_comtrade_time_us;

    if(p_event_file->header.rpt_gate==p_event_file->header.rpt_num)
        start_addr = p_event_file->header.rpt_addr;
    else
        start_addr = (p_event_file->header.rpt_addr-p_event_file->header.rpt_gate)
                    &(p_event_file->header.rpt_num-1);

    // 由旧到新上送
    for(k=0;k<p_event_file->header.rpt_gate;k++)
    {
        rpt_addr = (start_addr+k)&(p_event_file->header.rpt_num-1);
        local_comtrade_time_s = p_event_file->content[rpt_addr].rpt_time_s;
        local_comtrade_time_us = p_event_file->content[rpt_addr].rpt_time_ms*1000; // 只保留ms部分，否则会出现us部分不为0，而下发7字节us一定为0,进而不匹配情况

        local_long_rpt_us = ((unsigned long long)local_comtrade_time_s)*1000000 + local_comtrade_time_us;

        if( (local_long_rpt_us>=local_long_start_us) && (local_long_rpt_us<=local_long_end_us)  )
        {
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

// 主站召唤历史报文
int gdwkGetOldEvent(APP103 *dp, GDWK_ASDU220 *asdu)
{       
    Uint32 local_ms;
    struct tm local_tm;
    unsigned long long local_long_start_us,local_long_end_us;
    struct timeval start_timeval,end_timeval;
    char temp_buf[256];

    if(ethernet_protocol!=ETHERNET_PROTOCOL_GDWK_103) return NORMAL_ERROR;  // 广东稳控103专用
        
    if(asdu->vsq != 0x81) return NORMAL_ERROR;
    if(asdu->cot != 0x80) return NORMAL_ERROR;
    if(asdu->fun != 0xff) return NORMAL_ERROR;
    if(asdu->inf != 0xff) return NORMAL_ERROR;

//    PRINT_TIP_IEC103("exec");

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

    end_timeval.tv_sec = mktime(&local_tm);              // 把tm结构表示的时间转化为time_t结构表示的时间
    end_timeval.tv_usec = local_ms%1000*1000;

    local_long_start_us = ((unsigned long long)start_timeval.tv_sec)*1000000 + start_timeval.tv_usec;
    local_long_end_us = ((unsigned long long)end_timeval.tv_sec)*1000000 + end_timeval.tv_usec;

    gdwkGetOldEventTrip(dp,local_long_start_us,local_long_end_us);
    gdwkGetOldEventItem(dp,local_long_start_us,local_long_end_us,pIec103->sram_selfsuperv_file,RPT_SELFSUPERV);
    gdwkGetOldEventItem(dp,local_long_start_us,local_long_end_us,pIec103->sram_binchg_file,RPT_BINCHG);
    
    // 上送历史事件信息查询结束报文
    memcpy(temp_buf, asdu, sizeof(GDWK_ASDU220));
    temp_buf[2] = 0x81;                                             // 传输原因为0x81H
    addL1ListBufWithCheck(dp, temp_buf, FUNSOE, sizeof(GDWK_ASDU220));

    return NORMAL_SUCCESS;       
}

void gdwkNofFrameFormed(APP103 *dp)
{
    int i,local_msec;
    Uint16 wave_addr,local_nof;
    int buf_size=0;
    struct tm local_tm;
    time_t local_time_t;
    char temp[64];
    ASDU10_A local_asdu10_a;
    ASDU10_B local_asdu10_b;
    char temp_buf[256];
    float local_float_value;
    Uint32 const *lv_p_data;
        
    if(dp->active==0) return; 

    wave_addr = *(dp->p_sram_103_nof_addr);
    local_nof = pIec103->sram_wave_file->content[wave_addr].nof;

    // 绝对时间
    local_time_t = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_s;
    local_msec = pIec103->sram_wave_file->content[wave_addr].nof_trig_time_ms;
    localtime_r(&local_time_t, &local_tm);

    local_asdu10_a.type = 0x0a;
    local_asdu10_a.vsq = IEC103_VSQ;
    local_asdu10_a.cot = 0x01;
    local_asdu10_a.com_addr = dp->addr;
    local_asdu10_a.fun = 254;
    local_asdu10_a.inf = 244;
    local_asdu10_a.rii = 0;
    local_asdu10_a.ngd = dp->ngd_count | 0x01;
    dp->ngd_count ^= 0x40;                          // 一位计数器翻转
    
    memcpy(temp_buf+buf_size,&local_asdu10_a,sizeof(ASDU10_A));
    buf_size += sizeof(ASDU10_A);
    
    local_asdu10_b.gin_l = LSB(pIec103->fault_info_nof_fan_gin);
    local_asdu10_b.gin_h = MSB(pIec103->fault_info_nof_fan_gin);
    local_asdu10_b.kod = 1;            
    local_asdu10_b.gdd_type = 205;            // 带相对时间七字节时标的被测值
    local_asdu10_b.gdd_size = 15;
    local_asdu10_b.gdd_num = 1;
    
    memcpy(temp_buf+buf_size,&local_asdu10_b,sizeof(ASDU10_B));
    buf_size += sizeof(ASDU10_B);
        
    local_float_value = local_nof;
    lv_p_data = (Uint32 const *)(&local_float_value);
    for(i=0;i<4;i++)
        temp[i] = ((*lv_p_data) >> (8 * i)) & 0xff;//*((char*)(&local_float_value)+4-1-j);
    
    // 相对时间
    temp[4] = 0;
    temp[5] = 0;
    // 故障序号
    temp[6] = LSB(local_nof);
    temp[7] = MSB(local_nof);
    // 绝对时间
    temp[8] = LSB(local_tm.tm_sec*1000+local_msec);
    temp[9] = MSB(local_tm.tm_sec*1000+local_msec);
    temp[10] = local_tm.tm_min;
    temp[11] = local_tm.tm_hour;
    temp[12] = local_tm.tm_mday;
    temp[13] = local_tm.tm_mon+1;
    if(local_tm.tm_year >= 100)
    {
        temp[14] = local_tm.tm_year-100;
    }
    else
    {
        temp[14] = local_tm.tm_year;
    }
    
    memcpy(temp_buf+buf_size,temp,15);
    buf_size += 15;

    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return;
}
