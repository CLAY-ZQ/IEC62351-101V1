
// ------------------------new阶段调用函数(LinkSignalInWithPtr必须在New阶段完成)----------------------
// 动作报告
int newLinkInPtrTripVar(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->trip_refer_table==NULL) return -1;
    if(dp->trip_refer_table->num==0) return 0;
    
    dp->p_trip_value = (SIGNAL_VALUE**)calloc(dp->trip_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_trip_value==NULL)
    {
        PRINT_ERR_IEC103("p_trip_value calloc failed!");
        return -1;
    }
    
    dp->p_trip_gin_value = (Uint16*)calloc(dp->trip_refer_table->num,sizeof(Uint16));
    if(dp->p_trip_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_trip_gin_value calloc failed!");
        return -1;
    }
    // 浙江103规约增加 "保护事件" 组
    dp->p_protect_trip_gin_value = (Uint16*)calloc(dp->trip_refer_table->num,sizeof(Uint16));
    if(dp->p_protect_trip_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_protect_trip_gin_value calloc failed!");
        return -1;
    }
    dp->p_trip_fun_value = (Uint8*)calloc(dp->trip_refer_table->num,sizeof(Uint8));
    if(dp->p_trip_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_trip_fun_value calloc NULL!");
        return -1;
    }
    dp->p_trip_inf_value = (Uint8*)calloc(dp->trip_refer_table->num,sizeof(Uint8));
    if(dp->p_trip_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_trip_inf_value calloc NULL!");
        return -1;
    }
    dp->p_trip_item_attribute = (Uint8*)calloc(dp->trip_refer_table->num,sizeof(Uint8));
    if(dp->p_trip_item_attribute==NULL)
    {
        PRINT_ERR_IEC103("p_trip_item_attribute calloc NULL!");
        return -1;
    }
    
    for(i=0;i<dp->trip_refer_table->num;i++) 
    {
        if(getSignalName(dp->trip_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_trip_value+i),name);

        if(getSignalAttribute(dp->trip_refer_table->item[i],REFER_FUN_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_trip_fun_value[i] = local_value;

        if(getSignalAttribute(dp->trip_refer_table->item[i],REFER_INF_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_trip_inf_value[i] = local_value;

        if(getSignalAttribute(dp->trip_refer_table->item[i],REFER_TRIP_BREAK,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_trip_item_attribute[i] = local_value;
    }

    return 0;
}

// 自检报告
int newLinkInPtrSelfsupervVar(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->selfsuperv_refer_table==NULL) return -1;
    if(dp->selfsuperv_refer_table->num==0) return 0;
    
    dp->p_selfsuperv_value = (SIGNAL_VALUE**)calloc(dp->selfsuperv_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_selfsuperv_value==NULL)
    {
        PRINT_ERR_IEC103("p_selfsuperv_value calloc failed!");
        return -1;
    }

    dp->p_selfsuperv_gin_value = (Uint16*)calloc(dp->selfsuperv_refer_table->num,sizeof(Uint16));
    if(dp->p_selfsuperv_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_selfsuperv_gin_value calloc failed!");
        return -1;
    }
    dp->p_selfsuperv_fun_value = (Uint8*)calloc(dp->selfsuperv_refer_table->num,sizeof(Uint8));
    if(dp->p_selfsuperv_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_selfsuperv_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_selfsuperv_inf_value = (Uint8*)calloc(dp->selfsuperv_refer_table->num,sizeof(Uint8));
    if(dp->p_selfsuperv_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_selfsuperv_inf_value calloc NULL!");
        return -1;
    }    

    dp->p_selfsuperv_type_value = (Uint8*)calloc(dp->selfsuperv_refer_table->num,sizeof(Uint8));
    if(dp->p_selfsuperv_type_value==NULL)
    {
        PRINT_ERR_IEC103("p_selfsuperv_type_value calloc NULL!");
        return -1;
    }

    for(i=0;i<dp->selfsuperv_refer_table->num;i++) 
    {
        if(getSignalName(dp->selfsuperv_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_selfsuperv_value+i),name);

        if(getSignalAttribute(dp->selfsuperv_refer_table->item[i],REFER_FUN_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_selfsuperv_fun_value[i] = local_value;

        if(getSignalAttribute(dp->selfsuperv_refer_table->item[i],REFER_INF_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_selfsuperv_inf_value[i] = local_value;

        if(getSignalAttribute(dp->selfsuperv_refer_table->item[i],REFER_TRIP_BREAK,name)<0)     // 自检报文类型（广东稳控103专用）
        {
            dp->p_selfsuperv_type_value[i] = 0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0)
            {
                dp->p_selfsuperv_type_value[i] = 0;
            }
            else
            {
                dp->p_selfsuperv_type_value[i] = local_value;
            }
        }
    }

    return 0;
}

// 变位报告
int newLinkInPtrBinchgVar(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->binchg_refer_table==NULL) return -1;
    if(dp->binchg_refer_table->num==0) return 0;
    
    dp->p_binchg_value = (SIGNAL_VALUE**)calloc(dp->binchg_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_binchg_value==NULL)
    {
        PRINT_ERR_IEC103("p_binchg_value calloc failed!");
        return -1;
    }

    dp->p_binchg_gin_value = (Uint16*)calloc(dp->binchg_refer_table->num,sizeof(Uint16));
    if(dp->p_binchg_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_binchg_gin_value calloc failed!");
        return -1;
    }
    dp->p_pickup_binchg_gin_value = (Uint16*)calloc(dp->binchg_refer_table->num,sizeof(Uint16));
    if(dp->p_pickup_binchg_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_pickup_binchg_gin_value calloc failed!");
        return -1;
    }
    dp->p_binchg_fun_value = (Uint8*)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
    if(dp->p_binchg_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_binchg_fun_value calloc NULL!");
        return -1;
    }
    dp->p_binchg_inf_value = (Uint8*)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
    if(dp->p_binchg_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_binchg_inf_value calloc NULL!");
        return -1;
    }
    dp->p_binchg_bi_ctrl_value = (Uint8*)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
    if(dp->p_binchg_bi_ctrl_value==NULL)
    {
        PRINT_ERR_IEC103("p_binchg_bi_value calloc NULL!");
        return -1;
    }
    dp->p_binchg_yx_ctrl_value = (Uint8*)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
    if(dp->p_binchg_yx_ctrl_value==NULL)
    {
        PRINT_ERR_IEC103("p_binchg_yx_value calloc NULL!");
        return -1;
    }
    dp->p_binchg_com_ctrl_value = (Uint8*)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
    if(dp->p_binchg_com_ctrl_value==NULL)
    {
        printf("IEC103:p_binchg_com_value calloc NULL!\n");
        return -1;
    }    

    for(i=0;i<dp->binchg_refer_table->num;i++) 
    {
        if(getSignalName(dp->binchg_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_binchg_value+i),name);

        if(getSignalAttribute(dp->binchg_refer_table->item[i],REFER_FUN_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_binchg_fun_value[i] = local_value;

        if(getSignalAttribute(dp->binchg_refer_table->item[i],REFER_INF_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_binchg_inf_value[i] = local_value;
        
        // 对于变位报文引用表第四个属性为1则是硬压板;如果不配置或者配置为0认为不是硬压板
        // 默认硬压板个数小于254
        if(getSignalAttribute(dp->binchg_refer_table->item[i],REFER_AUX_INDEX,name)<0)
        {
            dp->p_binchg_bi_ctrl_value[i] = 0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
            dp->p_binchg_bi_ctrl_value[i] = local_value;
        }
        
        dp->p_binchg_com_ctrl_value[i] = 0; // 特殊置为0，防止低压的普通遥信功能影响高压装置    

        if (dp->p_binchg_bi_ctrl_value[i] == 0)
        {
            dp->p_binchg_yx_ctrl_value[i] = 1;
        }
        else
        {
            dp->p_binchg_yx_ctrl_value[i] = 0;
        }
    }

    return 0;
}

// 运行报告
int newLinkInPtrRunVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->run_refer_table==NULL) return -1;
    if(dp->run_refer_table->num==0) return 0;
    
    dp->p_run_value = (SIGNAL_VALUE**)calloc(dp->run_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_run_value==NULL)
    {
        PRINT_ERR_IEC103("p_run_value calloc failed!");
        return -1;
    }

    dp->p_run_gin_value = (Uint16*)calloc(dp->run_refer_table->num,sizeof(Uint16));
    if(dp->p_run_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_run_gin_value calloc failed!");
        return -1;
    }

    for(i=0;i<dp->run_refer_table->num;i++) 
    {
        if(getSignalName(dp->run_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_run_value+i),name);
    }

    return 0;
}

// 带值报告
int newLinkInPtrEwdVar(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->ewd_refer_table==NULL) return -1;
    if(dp->ewd_refer_table->num==0) return 0;

    dp->p_ewd_value = (SIGNAL_VALUE**)calloc(dp->ewd_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_ewd_value==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_value calloc failed!");
        return -1;
    }

    dp->p_ewd_gin_value = (Uint16*)calloc(dp->ewd_refer_table->num,sizeof(Uint16));
    if(dp->p_ewd_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_gin_value calloc failed!");
        return -1;
    }

    dp->p_ewd_fun_value = (Uint8*)calloc(dp->ewd_refer_table->num,sizeof(Uint8));
    if(dp->p_ewd_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_fun_value calloc NULL!");
        return -1;
    }

    dp->p_ewd_inf_value = (Uint8*)calloc(dp->ewd_refer_table->num,sizeof(Uint8));
    if(dp->p_ewd_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_inf_value calloc NULL!");
        return -1;
    }

    dp->p_ewd_type_value = (Uint8*)calloc(dp->ewd_refer_table->num,sizeof(Uint8));
    if(dp->p_ewd_type_value==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_type_value calloc NULL!");
        return -1;
    }

    for(i=0;i<dp->ewd_refer_table->num;i++) 
    {
        if(getSignalName(dp->ewd_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_ewd_value+i),name);

        if(getSignalAttribute(dp->ewd_refer_table->item[i],REFER_FUN_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_ewd_fun_value[i] = local_value;

        if(getSignalAttribute(dp->ewd_refer_table->item[i],REFER_INF_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_ewd_inf_value[i] = local_value;

        if(getSignalAttribute(dp->ewd_refer_table->item[i],REFER_TRIP_BREAK,name)<0)
        {
            dp->p_ewd_type_value[i] = 0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
            if ((local_value >= 1) && (local_value <=3))
            {
                dp->p_ewd_type_value[i] = local_value;
            } 
            else
            {
                dp->p_ewd_type_value[i] = 0;
            }
        }
    }

    return 0;
}

// 带值报告值
int newLinkInPtrEwdDataVar(IEC103 *dp)
{
    if(dp->ewd_data_refer_table==NULL) return -1;
    if(dp->ewd_data_refer_table->num==0) return 0;

    dp->p_ewd_data_gin_value = (Uint16*)calloc(dp->ewd_data_refer_table->num,sizeof(Uint16));
    if(dp->p_ewd_data_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_data_gin_value calloc failed!");
        return -1;
    }

    dp->p_ewd_data_gs_data_103_index = (Uint16*)calloc(dp->ewd_data_refer_table->num,sizeof(Uint16));
    if(dp->p_ewd_data_gs_data_103_index==NULL)
    {
        PRINT_ERR_IEC103("p_ewd_data_gs_data_103_index calloc failed!");
        return -1;
    }

    return 0;
}

// 瞬时值／幅值录波内容
int newWaveAnalogRefer(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    
    if( (dp->wave_inst_user_refer_table==NULL)||(dp->wave_inst_debug_refer_table==NULL) ) return 0;

    dp->wave_analog_num = dp->wave_inst_user_refer_table->num + dp->wave_inst_debug_refer_table->num;
    
    dp->p_wave_page_value = (Uint32*)calloc(dp->wave_inst_user_refer_table->num,sizeof(Uint32));
    if(dp->p_wave_page_value==NULL)
    {
        PRINT_ERR_IEC103("dp->p_wave_page_value calloc NULL!");
        return -1;
    }
    for(i=0;i<dp->wave_inst_user_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->wave_inst_user_refer_table->item[i],REFER_PRINT_GROUP_INDEX,name)<0) return -1;
        dp->p_wave_page_value[i] = strtoul(name,NULL,16);
    }

    return 0;
}

// 开关量录波内容
int newWaveBinRefer(IEC103 *dp)
{
    if( (dp->wave_bin_user_refer_table==NULL)||(dp->wave_bin_debug_refer_table==NULL) ) return 0;

    dp->wave_user_bin_int16_num = (dp->wave_bin_user_refer_table->num+15)/16;
    dp->wave_debug_bin_int16_num = (dp->wave_bin_debug_refer_table->num+15)/16;
    dp->wave_bin_bit_num = dp->wave_bin_user_refer_table->num + dp->wave_bin_debug_refer_table->num;

    if(dp->wave_bin_bit_num==0) return 0;
    
    dp->p_wave_bin_gin_value = (Uint16*)calloc(dp->wave_bin_bit_num,sizeof(Uint16));
    if(dp->p_wave_bin_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_wave_bin_gin_value calloc NULL!");
        return -1;
    }
    
    return 0;
}


int newPulseRefer(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->wave_pulse_refer_table==NULL) return -1;
    if(dp->wave_pulse_refer_table->num==0) return 0;
    
    dp->p_wave_pulse_page_value = (Uint16*)calloc(dp->wave_pulse_refer_table->num,sizeof(Uint16));
    if(dp->p_wave_pulse_page_value==NULL)
    {
        PRINT_ERR_IEC103("dp->p_wave_pulse_page_value calloc NULL!");
        return -1;
    }
    
    for(i=0;i<dp->wave_pulse_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->wave_pulse_refer_table->item[i],REFER_PULSE_GROUP_INDEX,name)<0) return -1;
        dp->p_wave_pulse_page_value[i] = strtoul(name,NULL,16);
    }
    
    return 0;
}

// 当前状态 分组每组个数
int newAnalogTitleRefer(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->analog_title_refer_table==NULL) return -1;
    if(dp->analog_title_refer_table->num==0) return 0;
    
    dp->p_analog_each_group_num_value = (int*)calloc(dp->analog_title_refer_table->num,sizeof(int));
    if(dp->p_analog_each_group_num_value==NULL)
    {
        PRINT_ERR_IEC103("p_analog_each_group_num_value calloc NULL!");
        return -1;
    }
    
    dp->p_analog_group_value = (Uint8*)calloc(dp->analog_title_refer_table->num,sizeof(Uint8));
    if(dp->p_analog_group_value==NULL)
    {
        PRINT_ERR_IEC103("p_analog_group_value calloc NULL!");
        return -1;
    }
    
//    dp->p_analog_each_group_type_value = (int*)calloc(dp->analog_title_refer_table->num,sizeof(int));
//    if(dp->p_analog_each_group_type_value==NULL)
//    {
//        PRINT_ERR_IEC103("p_analog_each_group_type_value calloc NULL!");
//        return -1;
//    }

    for(i=0;i<dp->analog_title_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->analog_title_refer_table->item[i],REFER_ANALOG_EACH_NUM_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_analog_each_group_num_value[i] = local_value;
        dp->all_analog_content_num += dp->p_analog_each_group_num_value[i];
        if(dp->p_analog_each_group_num_value[i]>254)
        {
            PRINT_ERR_IEC103("p_analog_each_group_num_value could not bigger 254");
            return -1;
        }
        
//        if(getSignalAttribute(dp->analog_title_refer_table->item[i],REFER_ANALOG_ANA_BIN_INDEX,name)<0) 
//            dp->p_analog_each_group_type_value[i] = 0;   // 若不配置是MODBUS模拟量组还是开关量组，则默认为模拟量，保证配置文件与以前兼容
//        else
//        {
//            if(sscanf(name,"%u",&local_value)==0) return -1;
//            dp->p_analog_each_group_type_value[i] = local_value;
//        }
    }

    return 0;
}

int newLinkInPtrAnalogVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->analog_refer_table==NULL) return -1;
    if(dp->analog_refer_table->num==0) return 0;
    
    dp->p_analog_value = (SIGNAL_VALUE**)calloc(dp->analog_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_analog_value==NULL)
    {
        PRINT_ERR_IEC103("p_analog_value calloc failed!");
        return -1;
    }

    for(i=0;i<dp->analog_refer_table->num;i++) 
    {
        if(getSignalName(dp->analog_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_analog_value+i),name);
    }

    return 0;
}

// 出口传动 分组每组个数
int newExportTitleRefer(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->export_title_refer_table==NULL) return -1;
    if(dp->export_title_refer_table->num==0) return 0;
    
    dp->p_export_each_group_num_value = (int*)calloc(dp->export_title_refer_table->num,sizeof(int));
    if(dp->p_export_each_group_num_value==NULL)
    {
        PRINT_ERR_IEC103("p_export_each_group_num_value calloc NULL!");
        return -1;
    }

    for(i=0;i<dp->export_title_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->export_title_refer_table->item[i],REFER_ANALOG_EACH_NUM_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_export_each_group_num_value[i] = local_value;
        dp->all_export_content_num += dp->p_export_each_group_num_value[i];
        if(dp->p_export_each_group_num_value[i]>254)
        {
            PRINT_ERR_IEC103("p_export_each_group_num_value could not bigger 254");
            return -1;
        }
    }

    return 0;
}

int newLinkInPtrExportVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->export_refer_table==NULL) return -1;
    if(dp->export_refer_table->num==0) return 0;
    
    dp->p_export_value = (SIGNAL_VALUE**)calloc(dp->export_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_export_value==NULL)
    {
        PRINT_ERR_IEC103("p_export_value calloc failed!");
        return -1;
    }

    for(i=0;i<dp->export_refer_table->num;i++) 
    {
        if(getSignalName(dp->export_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_export_value+i),name);
    }

    return 0;
}

// 遥测
int newLinkInPtrTelemeterVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    unsigned int local_value;

    if(dp->telemeter_refer_table==NULL) return -1;
    if(dp->telemeter_refer_table->num==0) return 0;
    
    dp->p_telemeter_value = (SIGNAL_VALUE**)calloc(dp->telemeter_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_telemeter_value==NULL)
    {
        PRINT_ERR_IEC103("p_telemeter_value calloc NULL!");
        return -1;
    }
    dp->p_telemeter_value_old = (IN_VALUE*)calloc(dp->telemeter_refer_table->num,sizeof(IN_VALUE));
    if(dp->p_telemeter_value_old==NULL)
    {
        PRINT_ERR_IEC103("p_telemeter_value_old calloc NULL!");
        return -1;
    }
    dp->p_telemeter_gin_value = (Uint16*)calloc(dp->telemeter_refer_table->num,sizeof(Uint16));
    if(dp->p_telemeter_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_telemeter_gin_value calloc failed!");
        return -1;
    }
    dp->p_telemeter_threshold = (float*)calloc(dp->telemeter_refer_table->num,sizeof(float));
    if(dp->p_telemeter_threshold==NULL)
    {
        PRINT_ERR_IEC103("p_telemeter_threshold calloc NULL!");
        return -1;
    }
    dp->p_telemeter_fun_value = (Uint8*)calloc(dp->telemeter_refer_table->num,sizeof(Uint8));
    if(dp->p_telemeter_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_telemeter_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_telemeter_inf_value = (Uint8*)calloc(dp->telemeter_refer_table->num,sizeof(Uint8));
    if(dp->p_telemeter_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_telemeter_inf_value calloc NULL!");
        return -1;
    }
    for(i=0;i<dp->telemeter_refer_table->num;i++) 
    {
        if(getSignalAttribute(dp->telemeter_refer_table->item[i],REFER_FUN_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telemeter_fun_value[i] = local_value;
        
        if(getSignalAttribute(dp->telemeter_refer_table->item[i],REFER_INF_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telemeter_inf_value[i] = local_value;
    }
    for(i=0;i<dp->telemeter_refer_table->num;i++)
    {
        if(getSignalName(dp->telemeter_refer_table->item[i],name)<0)
        {
            PRINT_ERR_IEC103("item[%d]:%s get name failed", i, dp->telemeter_refer_table->item[i]);
            return -1;
        }
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_telemeter_value+i),name);
    }

    return 0;
}

// 遥控
int telectrlRecvFromLogic(LOGIC2COMM *logic2comm)
{
    APP103 *dp=NULL;
    int i,m,buf_size=0;
    char temp_buf[256],prefix_str[32];
    
    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
         for(i=0;i<pIec103->telectrl_refer_table->num;i++)
         {
             if(logic2comm==app103[m].p_telectrl_logic2comm+i)
             {
                 dp = &app103[m];
                 break;
             }
         }
         if(dp) break;
    }
    
    if(dp==NULL) return -1;
    
    if(dp->telectrl_check.write_num[1])
        strcpy(prefix_str, "op or can:");
    else
        strcpy(prefix_str, "sel:");
    if(logic2comm->add_cause==0xFF)
    {
        PRINT_TIP_IEC103("%s suc", prefix_str);
        memcpy(temp_buf,dp->telectrl_check.apply_data_ok,dp->telectrl_check.apply_data_ok_length);
        buf_size += dp->telectrl_check.apply_data_ok_length;
    }
    else
    {
        PRINT_TIP_IEC103("%s fail", prefix_str);
        memcpy(temp_buf,dp->telectrl_check.apply_data_err,dp->telectrl_check.apply_data_err_length);
        buf_size += dp->telectrl_check.apply_data_err_length;
    }
    
    // 若是失败或 执行、取消下的成功，则控制结构清0
    if( (logic2comm->add_cause!=0xFF) || (dp->telectrl_check.write_num[1]) )
        memset(&(dp->telectrl_check),0,sizeof(TELE_CHECK_STR));
    
    // 清除之后再送数据，防止遥控250有时不回报文问题
    addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
//        printf("listnum=%d,buf_size=%d\n",dp->l1_list_buf->buf_num,buf_size);
//    for(i=0;i<buf_size;i++)
//        printf("0x%02X,",temp_buf[i]);
//        printf("\n");
    
    return 0;
}

// 遥控
int telectrlAsdu64RecvFromLogic(LOGIC2COMM *logic2comm)
{
    APP103 *dp=NULL;
    int i,m,buf_size=0;
    char temp_buf[256],prefix_str[32];
    
    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
        for(i=0;i<pIec103->telectrl_refer_table->num;i++)
        {
            if(logic2comm==app103[m].p_asdu64_logic2comm+i)
            {
                dp = &app103[m];
                break;
            }
        }
        
        if(dp) break;
    }
    
    if(dp==NULL) return -1;
    
    if(dp->asdu64_check.write_num[1])
        strcpy(prefix_str, "op or can:");
    else
        strcpy(prefix_str, "sel:");
    if(logic2comm->add_cause==0xFF)
    {
        PRINT_TIP_IEC103("%s suc", prefix_str);
        memcpy(temp_buf,dp->asdu64_check.apply_data_ok,dp->asdu64_check.apply_data_ok_length);
        buf_size += dp->asdu64_check.apply_data_ok_length;
    }
    else
    {
        PRINT_TIP_IEC103("%s fail", prefix_str);
        memcpy(temp_buf,dp->asdu64_check.apply_data_err,dp->asdu64_check.apply_data_err_length);
        buf_size += dp->asdu64_check.apply_data_err_length;
    }
    
    if( (logic2comm->add_cause!=0xFF) || (dp->asdu64_check.write_num[1]) ) // addL1ListBufWithCheck有可能阻塞，导致下帧的控制信息被清零，所以提至前面，防止下帧250无回复。
        memset(&(dp->asdu64_check),0,sizeof(TELE_CHECK_STR));
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return 0;
}

int newLinkPtrTelectrlVar(IEC103 *dp)
{
    int i,m,find_flag=0;
    char name[NAME_STRING_LEN];
    unsigned int local_value;

    if(dp->telectrl_refer_table==NULL) return -1;
    if(dp->telectrl_refer_table->num==0) return 0;    

    dp->p_telectrl_gin_value = (Uint16*)calloc(dp->telectrl_refer_table->num,sizeof(Uint16));
    if(dp->p_telectrl_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_telectrl_gin_value calloc failed!");
        return -1;
    }

    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
        app103[m].p_telectrl_logic2comm = (LOGIC2COMM *)calloc(dp->telectrl_refer_table->num,sizeof(LOGIC2COMM));
        if(app103[m].p_telectrl_logic2comm==NULL)
        {
            PRINT_ERR_IEC103("app103[i].p_telectrl_logic2comm calloc NULL!");
            return -1;
        }
        
        app103[m].p_asdu64_logic2comm = (LOGIC2COMM *)calloc(dp->telectrl_refer_table->num,sizeof(LOGIC2COMM));
        if(app103[m].p_asdu64_logic2comm==NULL)
        {
            PRINT_ERR_IEC103("app103[i].p_asdu64_logic2comm calloc NULL!");
            return -1;
        }
		
        for(i=0;i<dp->telectrl_refer_table->num;i++) 
        {
            if(getSignalName(dp->telectrl_refer_table->item[i],name)<0) return -1;
            if( strstr(name,"Iec103.telectrl_wave_trigger")  )
            {
                dp->telectrl_asdu64_wave_trigger_index = i;
                dp->telectrl_wave_trigger_index = i;
                find_flag = 1;
            }
            else
            {
                linkDigitalOrder(app103[m].p_asdu64_logic2comm+i,name,i,IEC103_COMM_ID,(void *)telectrlAsdu64RecvFromLogic,app103[m].p_asdu64_logic2comm+i);
                linkDigitalOrder(app103[m].p_telectrl_logic2comm+i,name,i,IEC103_COMM_ID,(void *)telectrlRecvFromLogic,app103[m].p_telectrl_logic2comm+i);
            }
        }
        if(find_flag==0)
        {
            dp->telectrl_asdu64_wave_trigger_index = 0xffff;
            dp->telectrl_wave_trigger_index = 0xffff;
        }
    }

    dp->p_telectrl_fun_value = (Uint8*)calloc(dp->telectrl_refer_table->num,sizeof(Uint8));
    if(dp->p_telectrl_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_telectrl_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_telectrl_inf_value = (Uint8*)calloc(dp->telectrl_refer_table->num,sizeof(Uint8));
    if(dp->p_telectrl_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_telectrl_inf_value calloc NULL!");
        return -1;
    }

    for(i=0;i<dp->telectrl_refer_table->num;i++) 
    {
        if(getSignalAttribute(dp->telectrl_refer_table->item[i],REFER_CTR_FUN_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telectrl_fun_value[i] = local_value;
        
        if(getSignalAttribute(dp->telectrl_refer_table->item[i],REFER_CTR_INF_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telectrl_inf_value[i] = local_value;
    }

    return 0;
}

int newLinkPtrTeleplusVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    unsigned int local_value;
    
    if(dp->telepulse_refer_table==NULL) return -1;
    if(dp->telepulse_refer_table->num==0) return 0;
//    if(dp->telepulse_refer_table->num>120)
//    {
//        PRINT_ERR_IEC103("telepulse_refer_table->num shouldn't be bigger than 120!");
//        return -1;
//    }
    dp->p_telepulse_fun_value = (Uint8*)calloc(dp->telepulse_refer_table->num,sizeof(Uint8));
    if(dp->p_telepulse_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_telepulse_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_telepulse_inf_value = (Uint8*)calloc(dp->telepulse_refer_table->num,sizeof(Uint8));
    if(dp->p_telepulse_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_telepulse_inf_value calloc NULL!");
        return -1;
    }
    dp->p_telepulse_gin_value = (Uint16*)calloc(dp->telepulse_refer_table->num,sizeof(Uint16));
    if(dp->p_telepulse_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_telepulse_gin_value calloc failed!");
        return -1;
    }
    for(i=0;i<dp->telepulse_refer_table->num;i++) 
    {
        if(getSignalAttribute(dp->telepulse_refer_table->item[i],REFER_FUN_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telepulse_fun_value[i] = local_value;
        
        if(getSignalAttribute(dp->telepulse_refer_table->item[i],REFER_INF_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telepulse_inf_value[i] = local_value;
    }
    
    dp->p_telepulse_value = (SIGNAL_VALUE**)calloc(dp->telepulse_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_telepulse_value==NULL)
    {
        PRINT_ERR_IEC103("p_telepulse_value calloc NULL!");
        return -1;
    }
    for(i=0;i<dp->telepulse_refer_table->num;i++)
    {
        if(getSignalName(dp->telepulse_refer_table->item[i],name)<0)
        {
            PRINT_ERR_IEC103("item[%d]:%s get name failed", i, dp->telepulse_refer_table->item[i]);
            return -1;
        }
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_telepulse_value+i),name);
    }
    
    return 0;
}

int newLinkPtrTeleVEBIVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    unsigned int local_value;
    
    if(dp->telectrl_virtual_link_refer_table==NULL) return -1;
    if(dp->telectrl_virtual_link_refer_table->num==0) return 0;    
    
    dp->p_telectrl_virtual_link_fun_value = (Uint8*)calloc(dp->telectrl_virtual_link_refer_table->num,sizeof(Uint8));
    if(dp->p_telectrl_virtual_link_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_telectrl_virtual_link_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_telectrl_virtual_link_inf_value = (Uint8*)calloc(dp->telectrl_virtual_link_refer_table->num,sizeof(Uint8));
    if(dp->p_telectrl_virtual_link_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_telectrl_virtual_link_inf_value calloc NULL!");
        return -1;
    }
    
    for(i=0;i<dp->telectrl_virtual_link_refer_table->num;i++) 
    {
        if(getSignalAttribute(dp->telectrl_virtual_link_refer_table->item[i],REFER_FUN_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telectrl_virtual_link_fun_value[i] = local_value;
        
        if(getSignalAttribute(dp->telectrl_virtual_link_refer_table->item[i],REFER_INF_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telectrl_virtual_link_inf_value[i] = local_value;
    }
    
    return 0;
}

// 遥控接地试跳
int telectrlAsdu67RecvFromLogic(LOGIC2COMM *logic2comm)
{
    APP103 *dp=NULL;
    int i,m,buf_size=0;
    char temp_buf[256],prefix_str[32];
    
    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
        for(i=0;i<pIec103->test_op_zpg_refer_table->num;i++)
        {
            if(logic2comm==app103[m].p_asdu67_logic2comm+i)
            {
                dp = &app103[m];
                break;
            }
        }
        
        if(dp) break;
    }
    
    if(dp==NULL) return -1;
    
    if(dp->asdu67_check.write_num[1])
        strcpy(prefix_str, "op or can:");
    else
        strcpy(prefix_str, "sel:");
    if(logic2comm->add_cause==0xFF)
    {
        PRINT_TIP_IEC103("%s suc", prefix_str);
        memcpy(temp_buf,dp->asdu67_check.apply_data_ok,dp->asdu67_check.apply_data_ok_length);
        buf_size += dp->asdu67_check.apply_data_ok_length;
    }
    else
    {
        PRINT_TIP_IEC103("%s fail", prefix_str);
        memcpy(temp_buf,dp->asdu67_check.apply_data_err,dp->asdu67_check.apply_data_err_length);
        buf_size += dp->asdu67_check.apply_data_err_length;
    }
    
    //        printf("buf_size=%d\n",buf_size);
    //    for(i=0;i<buf_size;i++)
    //        printf("0x%02X,",temp_buf[i]);
    //        printf("\n");
    
    // 若是失败或 执行、取消下的成功，则控制结构清0
    if( (logic2comm->add_cause!=0xFF) || (dp->asdu67_check.write_num[1]) )
        memset(&(dp->asdu67_check),0,sizeof(TELE_CHECK_STR));
    addL1ListBufWithCheck(dp,temp_buf,FUNSOE,buf_size);
    
    return 0;
}

// 遥控接地试跳
int telectrlZgpRecvFromLogic(LOGIC2COMM *logic2comm)
{
    APP103 *dp=NULL;
    int i,m,buf_size=0;
    char temp_buf[256],prefix_str[32];
    
    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
        for(i=0;i<pIec103->test_op_zpg_refer_table->num;i++)
        {
            if(logic2comm==app103[m].p_telectrl_zpg_logic2comm+i)
            {
                dp = &app103[m];
                break;
            }
        }
        
        if(dp) break;
    }
    
    if(dp==NULL) return -1;
    
    if(dp->telectrl_zpg_check.write_num[1])
        strcpy(prefix_str, "op or can:");
    else
        strcpy(prefix_str, "sel:");
    if(logic2comm->add_cause==0xFF)
    {
        PRINT_TIP_IEC103("%s suc", prefix_str);
        memcpy(temp_buf,dp->telectrl_zpg_check.apply_data_ok,dp->telectrl_zpg_check.apply_data_ok_length);
        buf_size += dp->telectrl_zpg_check.apply_data_ok_length;
    }
    else
    {
        PRINT_TIP_IEC103("%s fail", prefix_str);
        memcpy(temp_buf,dp->telectrl_zpg_check.apply_data_err,dp->telectrl_zpg_check.apply_data_err_length);
        buf_size += dp->telectrl_zpg_check.apply_data_err_length;
    }
    
    //        printf("buf_size=%d\n",buf_size);
    //    for(i=0;i<buf_size;i++)
    //        printf("0x%02X,",temp_buf[i]);
    //        printf("\n");
    
    // 若是失败或 执行、取消下的成功，则控制结构清0
    if( (logic2comm->add_cause!=0xFF) || (dp->telectrl_zpg_check.write_num[1]) )
        memset(&(dp->telectrl_zpg_check),0,sizeof(TELE_CHECK_STR));
    addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
    
    return 0;
}

int newLinkPtrTestOpZpgVar(IEC103 *dp)
{
    int i,m;
    char name[NAME_STRING_LEN];
    unsigned int local_value;
    
    if(dp->test_op_zpg_refer_table==NULL) return -1;
    if(dp->test_op_zpg_refer_table->num==0) return 0;    
    
    dp->p_test_op_zpg_gin_value = (Uint16*)calloc(dp->test_op_zpg_refer_table->num,sizeof(Uint16));
    if(dp->p_test_op_zpg_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_test_op_zpg_gin_value calloc failed!");
        return -1;
    }

    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
        app103[m].p_asdu67_logic2comm = (LOGIC2COMM *)calloc(dp->test_op_zpg_refer_table->num,sizeof(LOGIC2COMM));
        if(app103[m].p_asdu67_logic2comm==NULL)
        {
            PRINT_ERR_IEC103("app103[i].p_asdu67_logic2comm calloc NULL!");
            return -1;
        }
        app103[m].p_telectrl_zpg_logic2comm = (LOGIC2COMM *)calloc(dp->test_op_zpg_refer_table->num,sizeof(LOGIC2COMM));
        if(app103[m].p_telectrl_zpg_logic2comm==NULL)
        {
            PRINT_ERR_IEC103("app103[i].p_telectrl_zgp_logic2comm calloc NULL!");
            return -1;
        }

        
        for(i=0;i<dp->test_op_zpg_refer_table->num;i++) 
        {
            if(getSignalName(dp->test_op_zpg_refer_table->item[i],name)<0) return -1;
            linkDigitalOrder(app103[m].p_asdu67_logic2comm+i,name,i,IEC103_COMM_ID,(void *)telectrlAsdu67RecvFromLogic,app103[m].p_asdu67_logic2comm+i);
            linkDigitalOrder(app103[m].p_telectrl_zpg_logic2comm+i,name,i,IEC103_COMM_ID,(void *)telectrlZgpRecvFromLogic,app103[m].p_telectrl_zpg_logic2comm+i);
        }
    }
    
    dp->p_test_op_zpg_fun_value = (Uint8*)calloc(dp->test_op_zpg_refer_table->num,sizeof(Uint8));
    if(dp->p_test_op_zpg_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_test_op_zpg_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_test_op_zpg_inf_value = (Uint8*)calloc(dp->test_op_zpg_refer_table->num,sizeof(Uint8));
    if(dp->p_test_op_zpg_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_test_op_zpg_inf_value calloc NULL!");
        return -1;
    }
    
    for(i=0;i<dp->test_op_zpg_refer_table->num;i++) 
    {
        if(getSignalAttribute(dp->test_op_zpg_refer_table->item[i],REFER_FUN_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_test_op_zpg_fun_value[i] = local_value;
        
        if(getSignalAttribute(dp->test_op_zpg_refer_table->item[i],REFER_INF_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_test_op_zpg_inf_value[i] = local_value;
    }
    
    return 0;
}

int newLinkPtrTestZpgVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    float local_value;
    
    if(dp->test_zpg_refer_table==NULL) return -1;
    if(dp->test_zpg_refer_table->num==0) return 0;

    dp->p_test_zpg_gin_value = (Uint16*)calloc(dp->test_zpg_refer_table->num,sizeof(Uint16));
    if(dp->p_test_zpg_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_test_zpg_gin_value calloc failed!");
        return -1;
    }

    dp->p_test_zpg_value = (SIGNAL_VALUE**)calloc(dp->test_zpg_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_test_zpg_value==NULL)
    {
        PRINT_ERR_IEC103("p_test_analog_zpg_value calloc NULL!");
        return -1;
    }
    dp->p_test_zpg_factor = (float*)calloc(dp->test_zpg_refer_table->num,sizeof(float));
    if(dp->p_test_zpg_factor==NULL)
    {
        PRINT_ERR_IEC103("p_test_analog_zpg_factor calloc NULL!");
        return -1;
    }
    for(i=0;i<dp->test_zpg_refer_table->num;i++)
    {
        if(getSignalName(dp->test_zpg_refer_table->item[i],name)<0)
        {
            PRINT_ERR_IEC103("item[%d]:%s get name failed", i, dp->test_zpg_refer_table->item[i]);
            return -1;
        }
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_test_zpg_value+i),name);

        if(getSignalAttribute(dp->test_zpg_refer_table->item[i],REFER_ZGP_FACTOR,name)<0)
        {
            dp->p_test_zpg_factor[i] = 0;
        }
        else
        {
            if(sscanf(name,"%f",&local_value)==0) return -1;
            dp->p_test_zpg_factor[i] = local_value;
        }
    }
    
    return 0;
}
// 遥调
int teleregulateRecvFromLogic(LOGIC2COMM *logic2comm)
{
    APP103 *dp=NULL;
    int i,m,buf_size=0;
    char temp_buf[256],prefix_str[32];
    
    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
         for(i=0;i<pIec103->teleregulate_refer_table->num;i++)
         {
             if(logic2comm==app103[m].p_teleregulate_logic2comm+i)
             {
                 dp = &app103[m];
                 break;
             }
         }
         
         if(dp) break;
    }
    
    if(dp==NULL) return -1;
    
    if(dp->teleregulate_check.write_num[1])
        strcpy(prefix_str, "op or can:");
    else
        strcpy(prefix_str, "sel:");
    if(logic2comm->add_cause==0xFF)
    {
        PRINT_TIP_IEC103("%s suc", prefix_str);
        memcpy(temp_buf,dp->teleregulate_check.apply_data_ok,dp->teleregulate_check.apply_data_ok_length);
        buf_size += dp->teleregulate_check.apply_data_ok_length;
    }
    else
    {
        PRINT_TIP_IEC103("%s fail", prefix_str);
        memcpy(temp_buf,dp->teleregulate_check.apply_data_err,dp->teleregulate_check.apply_data_err_length);
        buf_size += dp->teleregulate_check.apply_data_err_length;
    }
    
    // 若是失败或 执行、取消下的成功，则控制结构清0
    if( (logic2comm->add_cause!=0xFF) || (dp->teleregulate_check.write_num[1]) )
        memset(&(dp->teleregulate_check),0,sizeof(TELE_CHECK_STR));
    
    // 清除之后再送数据，防止遥调250有时不回报文问题
    addL1ListBufWithCheck(dp,temp_buf,FUNGS,buf_size);
//        printf("buf_size=%d\n",buf_size);
//    for(i=0;i<buf_size;i++)
//        printf("0x%02X,",temp_buf[i]);
//        printf("\n");
    
    return 0;
}

int newLinkInPtrTeleregulateVar(IEC103 *dp)
{
    int i,m;
    char name[NAME_STRING_LEN];

    if(dp->teleregulate_refer_table==NULL) return -1;
    if(dp->teleregulate_refer_table->num==0) return 0;
    
    dp->p_teleregulate_gin_value = (Uint16*)calloc(dp->teleregulate_refer_table->num,sizeof(Uint16));
    if(dp->p_teleregulate_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_teleregulate_gin_value calloc failed!");
        return -1;
    }
    
    for(m=0;m<COMM_CONNECT_MAX;m++)
    {
        app103[m].p_teleregulate_logic2comm = (LOGIC2COMM *)calloc(dp->teleregulate_refer_table->num,sizeof(LOGIC2COMM));
        if(app103[m].p_teleregulate_logic2comm==NULL)
        {
            PRINT_ERR_IEC103("app103[i].p_teleregulate_logic2comm calloc NULL!");
            return -1;
        }
        
        for(i=0;i<dp->teleregulate_refer_table->num;i++) 
        {
            if(getSignalName(dp->teleregulate_refer_table->item[i],name)<0) return -1;
            linkAnalogOrder(app103[m].p_teleregulate_logic2comm+i,name,i,IEC103_COMM_ID,(void *)teleregulateRecvFromLogic,app103[m].p_teleregulate_logic2comm+i);
        }
    }

    return 0;
}

// 档位
int newLinkInPtrTelestepVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    unsigned int local_value;

    if(dp->telestep_refer_table==NULL) return -1;
    if(dp->telestep_refer_table->num==0) return 0;

    dp->p_telestep_value = (SIGNAL_VALUE**)calloc(dp->telestep_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_telestep_value==NULL)
    {
        PRINT_ERR_IEC103("p_telestep_value calloc NULL!");
        return -1;
    }
    dp->p_telestep_value_old = (IN_VALUE*)calloc(dp->telestep_refer_table->num,sizeof(IN_VALUE));
    if(dp->p_telestep_value_old==NULL)
    {
        PRINT_ERR_IEC103("p_telestep_value_old calloc NULL!");
        return -1;
    }
    dp->p_telestep_gin_value = (Uint16*)calloc(dp->telestep_refer_table->num,sizeof(Uint16));
    if(dp->p_telestep_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_telestep_gin_value calloc failed!");
        return -1;
    }
    dp->p_telestep_fun_value = (Uint8*)calloc(dp->telestep_refer_table->num,sizeof(Uint8));
    if(dp->p_telestep_fun_value==NULL)
    {
        PRINT_ERR_IEC103("p_telestep_fun_value calloc NULL!");
        return -1;
    }    
    dp->p_telestep_inf_value = (Uint8*)calloc(dp->telestep_refer_table->num,sizeof(Uint8));
    if(dp->p_telestep_inf_value==NULL)
    {
        PRINT_ERR_IEC103("p_telestep_inf_value calloc NULL!");
        return -1;
    }
    for(i=0;i<dp->telestep_refer_table->num;i++) 
    {
        if(getSignalAttribute(dp->telestep_refer_table->item[i],REFER_FUN_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telestep_fun_value[i] = local_value;

        if(getSignalAttribute(dp->telestep_refer_table->item[i],REFER_INF_INDEX,name)<0)
        {
            local_value=0;
        }
        else
        {
            if(sscanf(name,"%u",&local_value)==0) return -1;
        }
        dp->p_telestep_inf_value[i] = local_value;
    }
    for(i=0;i<dp->telestep_refer_table->num;i++)
    {
        if(getSignalName(dp->telestep_refer_table->item[i],name)<0)
        {
            PRINT_ERR_IEC103("item[%d]:%s get name failed", i, dp->telestep_refer_table->item[i]);
            return -1;
        }
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_telestep_value+i),name);
    }

    dp->init_step = 0;

    return 0;
}

// 稳控装置断面运行方式
int newLinkInPtrSectModeVar(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->section_mode_refer_table->num==0) return 0;
    
    dp->p_section_mode_value = (SIGNAL_VALUE**)calloc(dp->section_mode_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_section_mode_value==NULL)
    {
        PRINT_ERR_IEC103("p_section_mode_value calloc failed!");
        return -1;
    }

    dp->p_section_mode_num_value = (Uint8*)calloc(dp->section_mode_refer_table->num,sizeof(Uint8));
    if(dp->p_section_mode_num_value==NULL)
    {
        PRINT_ERR_IEC103("p_section_mode_num_value calloc failed!");
        return -1;
    }

    for(i=0;i<dp->section_mode_refer_table->num;i++) 
    {
        if(getSignalName(dp->section_mode_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_section_mode_value+i),name);

        if(getSignalAttribute(dp->section_mode_refer_table->item[i],1,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_section_mode_num_value[i] = local_value;
    }

    return 0;
}

int defineExtendedSignalOut(IEC103 *dp)
{
    int i;
    char p_temp[64];
    
    for(i=0;i<EXTENDED_OUTPUT_NUM;i++)
    {
        sprintf(p_temp,"extern_cmd%01d",i+1);
        strcat(p_temp," type=b level=3");
        defineSignalOut((Component *)dp,(void *)(dp->extern_cmd+i),p_temp);
    }
    
    return 0;
}

// 通用引用表
int newCommonTitleRefer(IEC103 *dp)
{
    int i;
    unsigned int local_value;
    char name[NAME_STRING_LEN];

    if(dp->common_title_refer_table==NULL) return -1;
    if(dp->common_title_refer_table->num==0) return 0;

    dp->p_common_each_group_num_value = (int*)calloc(dp->common_title_refer_table->num,sizeof(int));
    if(dp->p_common_each_group_num_value==NULL)
    {
        PRINT_ERR_IEC103("p_common_each_group_num_value calloc NULL!");
        return -1;
    }

    for(i=0;i<dp->common_title_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->common_title_refer_table->item[i],REFER_COMMON_EACH_NUM_INDEX,name)<0) return -1;
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_common_each_group_num_value[i] = local_value;
        dp->all_common_content_num += dp->p_common_each_group_num_value[i];
        if(dp->p_common_each_group_num_value[i]>254)
        {
            PRINT_ERR_IEC103("p_common_each_group_num_value could not bigger 254");
            return -1;
        }
    }

    return 0;
}

int newLinkInPtrCommonVar(IEC103 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->common_refer_table==NULL) return -1;
    if(dp->common_refer_table->num==0) return 0;

    dp->p_common_value = (SIGNAL_VALUE**)calloc(dp->common_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->p_common_value==NULL)
    {
        PRINT_ERR_IEC103("p_common_value calloc failed!");
        return -1;
    }

    for(i=0;i<dp->common_refer_table->num;i++) 
    {
        if(getSignalName(dp->common_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->p_common_value+i),name);
    }

    return 0;
}

int newSramFileCreate(IEC103 *dp)
{
    int sram_flag;

    sram_flag = sramFileCreate("103Trip.add",sizeof(Uint16)*COMM_CONNECT_MAX);     // 给每个连接分配一个
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }
   
    sram_flag = sramFileCreate("103Self.add",sizeof(Uint16)*COMM_CONNECT_MAX);
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }

    sram_flag = sramFileCreate("103Bin.add",sizeof(Uint16)*COMM_CONNECT_MAX);
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }

    sram_flag = sramFileCreate("103Ewd.add",sizeof(Uint16)*COMM_CONNECT_MAX);
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }

    sram_flag = sramFileCreate("103Nof.add",sizeof(Uint16)*COMM_CONNECT_MAX);
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }

    sram_flag = sramFileCreate("103Run.add",sizeof(Uint16)*COMM_CONNECT_MAX);
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }

    sram_flag = sramFileCreate("103SetVer.val",4);
    if(sram_flag==-1)
    {
        TRACE_EXCEPTION_IEC103("sramFileCreate failed!");
        return -1;
    }

    return 0;
}

//--------------------------------------------------------------------------------
//   Function: newTimeZoneCal
//      Input: DYNAREC * dp
//     Output: DYNAREC * dp
//     Return: int : 函数执行情况
//Description: 时区处理函数,时区转换成s
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-09 18:00           Create
//--------------------------------------------------------------------------------
int newTimeZoneCal(IEC103 *dp)
{
    dp->time_zone_total_second = dp->time_zone_hour * 3600 + dp->time_zone_minute * 60;
    return NORMAL_SUCCESS;
}


// ------------------------init阶段调用函数----------------------

int initIec103Ctrl(IEC103 *dp)
{
    int i,j,k,local_cnt;
    unsigned int local_value;
    char name[NAME_STRING_LEN],name2[NAME_STRING_LEN];
    int local_print_page_num=0,local_print_each_page_pulse_num=0;
    
    if(dp->wave_bin_user_refer_table->num+dp->wave_bin_debug_refer_table->num)  
    { 
        dp->p_wave_bin_fun_value = (Uint8*)calloc(dp->wave_bin_user_refer_table->num+dp->wave_bin_debug_refer_table->num,sizeof(Uint8));
        if(dp->p_wave_bin_fun_value==NULL)
        {
            PRINT_ERR_IEC103("p_wave_bin_fun_value calloc NULL!");
            return -1;
        }
    }
    for(i=0;i<dp->wave_bin_user_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->wave_bin_user_refer_table->item[i],REFER_FUN_INDEX,name)<0) 
        {
            PRINT_ERR_IEC103("can't find FUN in wave_bin_user_refer_table");
            return -1;
        }
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_wave_bin_fun_value[i] = local_value;
    }
    for(i=dp->wave_bin_user_refer_table->num;i<dp->wave_bin_user_refer_table->num+dp->wave_bin_debug_refer_table->num;i++)
        dp->p_wave_bin_fun_value[i] = INNER_FUN_START+(i-dp->wave_bin_user_refer_table->num)/256;   // 内部录波开关量FUN由70开始

    if(dp->wave_bin_user_refer_table->num+dp->wave_bin_debug_refer_table->num)
    {
        dp->p_wave_bin_inf_value = (Uint8*)calloc(dp->wave_bin_user_refer_table->num+dp->wave_bin_debug_refer_table->num,sizeof(Uint8));
        if(dp->p_wave_bin_inf_value==NULL)
        {
            PRINT_ERR_IEC103("p_wave_bin_inf_value calloc NULL!");
            return -1;
        }
    }
    for(i=0;i<dp->wave_bin_user_refer_table->num;i++)
    {
        if(getSignalAttribute(dp->wave_bin_user_refer_table->item[i],REFER_INF_INDEX,name)<0) 
        {
            PRINT_ERR_IEC103("can't find INF in wave_bin_user_refer_table");
            return -1;
        }
        if(sscanf(name,"%u",&local_value)==0) return -1;
        dp->p_wave_bin_inf_value[i] = local_value;
    }
    for(i=dp->wave_bin_user_refer_table->num;i<dp->wave_bin_user_refer_table->num+dp->wave_bin_debug_refer_table->num;i++)
        dp->p_wave_bin_inf_value[i] = (i-dp->wave_bin_user_refer_table->num)&0xFF;
    
    if( dp->wave_pulse_refer_table->num && dp->wave_title_refer_table->num )
    {
        // 处理打印波形分页
        for(i=0;i<PRINT_WAVE_PAGE_MAX;i++)
        {
            dp->p_each_page_analog_offset[i] = (Uint16*)calloc(dp->wave_inst_user_refer_table->num,sizeof(Uint16));
            if(dp->p_each_page_analog_offset[i]==NULL)
            {
                PRINT_ERR_IEC103("dp->p_each_page_analog_offset calloc NULL!");
                return -1;
            }
            dp->p_each_page_pulse_offset[i] = (Uint16*)calloc(dp->wave_pulse_refer_table->num,sizeof(Uint16));
            if(dp->p_each_page_pulse_offset[i]==NULL)
            {
                PRINT_ERR_IEC103("dp->p_each_page_pulse_offset calloc NULL!");
                return -1;
            }
            
            local_cnt = 0;
            for(j=0;j<dp->wave_inst_user_refer_table->num;j++)
            {
                if(dp->p_wave_analog_ctrl_value[j]==0) continue;
                
                if( dp->p_wave_page_value[j]&(1<<i) )
                {
                    // 此时的偏移已经去除了控制,因此与在config.txt中的偏移可能不一致
                    dp->p_each_page_analog_offset[i][dp->each_page_analog_num[i]] = local_cnt;
#ifdef IEC103_DBG
                    PRINT_ERR_IEC103("dp->p_each_page_analog_offset[%d][%d]=%d",i,dp->each_page_analog_num[i],local_cnt);
#endif
                    dp->each_page_analog_num[i]++;
                }
                local_cnt++;
            }
            if(dp->each_page_analog_num[i]) local_print_page_num++;
#ifdef IEC103_DBG
            PRINT_ERR_IEC103("dp->each_page_analog_num[%d]=%d",i,dp->each_page_analog_num[i]);
#endif
            
            for(j=0;j<dp->wave_pulse_refer_table->num;j++)
            {
                if(getSignalName(dp->wave_pulse_refer_table->item[j],name)<0) return -1;
                if( dp->p_wave_pulse_page_value[j]&(1<<i) )
                {
                    local_cnt = 0;
                    for(k=0;k<dp->wave_bin_user_refer_table->num;k++)
                    {
                        if(dp->p_wave_bin_ctrl_value[k]==0) continue;
                        if(getSignalName(dp->wave_bin_user_refer_table->item[k],name2)<0) return -1;
                        if(strcmp(name,name2)==0)
                        {
#ifdef IEC103_DBG
                            PRINT_TIP_IEC103("pulse i=%d,j=%d,k=%d,local_cnt=%d,name=%s,name2=%s",i,j,k,local_cnt,name,name2);
#endif
                            dp->p_each_page_pulse_offset[i][dp->each_page_pulse_num[i]] = local_cnt;
                            break;
                        }
                        local_cnt++;
                    }
                    // 若已经找到最后一个也没找到,则跳过本个
                    if(k==dp->wave_bin_user_refer_table->num) continue;
                
                    // 此时的偏移已经去除了控制,因此与在config.txt中的偏移可能不一致
#ifdef IEC103_DBG
                    PRINT_TIP_IEC103("dp->p_each_page_pulse_offset[%d][%d]=%d",i,dp->each_page_pulse_num[i],local_cnt);
#endif
                    dp->each_page_pulse_num[i]++;
                }
            }
            if(dp->each_page_pulse_num[i]) local_print_each_page_pulse_num++;
#ifdef IEC103_DBG
            PRINT_ERR_IEC103("dp->each_page_pulse_num[%d]=%d",i,dp->each_page_pulse_num[i]);
#endif
        }
        
        // 每页中模拟量通道个数不能超限
        for(i=0;i<dp->wave_title_refer_table->num;i++)
        {
            if( dp->each_page_analog_num[i]>EACH_PAGE_ANALOG_MAX_NUM )
            {
                PRINT_ERR_IEC103("dp->each_page_analog_num[%d]==%d (>24)",i,dp->each_page_analog_num[i]);
                return -1;
            }
        }
        // 每页中跳闸脉冲个数不能超限
        for(i=0;i<dp->wave_title_refer_table->num;i++)
        {
            if( dp->each_page_pulse_num[i]>EACH_PAGE_PULSE_MAX_NUM )
            {
                PRINT_ERR_IEC103("dp->each_page_pulse_num[%d]==%d (>32)",i,dp->each_page_pulse_num[i]);
                return -1;
            }
        }
        // 页数必须小于等于标题数
        if(local_print_page_num>dp->wave_title_refer_table->num)
        {
            PRINT_ERR_IEC103("local_print_page_num %d >dp->wave_title_refer_table->num %d",local_print_page_num,dp->wave_title_refer_table->num);
            return -1;
        }
        
        // 分配打印分页gin号
        dp->p_print_page_gin_value = (Uint16*)calloc(dp->wave_title_refer_table->num,sizeof(Uint16));
        if(dp->p_print_page_gin_value==NULL)
        {
            PRINT_ERR_IEC103("p_print_page_gin_value calloc failed!");
            return -1;
        }
    }
    
    // 分配跳闸矩阵描述引用表gin号
    dp->p_matrix_gin_value = (Uint16*)calloc(dp->matrix_name_refer_table->num,sizeof(Uint16));
    if(dp->p_matrix_gin_value==NULL)
    {
        PRINT_ERR_IEC103("p_matrix_gin_value calloc failed!");
        return -1;
    }
    
    return 0;
}

int initSramFileGetContent(IEC103 *dp)
{
    int i;
    char local_buf[64];
    
    sram_103_trip_addr = (Uint16 *)sramFileGetContent("103Trip.add");
    if(sram_103_trip_addr==NULL)
    {
        PRINT_ERR_IEC103("sram_103_trip_addr is NULL!");
        return -1;
    }
   
    sram_103_selfsuperv_addr = (Uint16 *)sramFileGetContent("103Self.add");
    if(sram_103_selfsuperv_addr==NULL)
    {
        PRINT_ERR_IEC103("sram_103_selfsuperv_addr is NULL!");
        return -1;
    }

    sram_103_binchg_addr = (Uint16 *)sramFileGetContent("103Bin.add");
    if(sram_103_binchg_addr==NULL)
    {
        PRINT_ERR_IEC103("sram_103_binchg_addr is NULL!");
        return -1;
    }

    sram_103_ewd_addr = (Uint16 *)sramFileGetContent("103Ewd.add");
    if(sram_103_ewd_addr==NULL)
    {
        PRINT_ERR_IEC103("sram_103_ewd_addr is NULL!");
        return -1;
    }
    
    sram_103_nof_addr = (Uint16 *)sramFileGetContent("103Nof.add");
    if(sram_103_nof_addr==NULL)
    {
        PRINT_ERR_IEC103("sram_103_nof_addr is NULL!");
        return -1;
    }
    
    sram_103_run_addr = (Uint16 *)sramFileGetContent("103Run.add");
    if(sram_103_run_addr==NULL)
    {
        PRINT_ERR_IEC103("sram_103_run_addr is NULL!");
        return -1;
    }

    dp->p_setting_version = (Uint16 *)sramFileGetContent("103SetVer.val");
    if(dp->p_setting_version==NULL)
    {
        PRINT_ERR_IEC103("dp->p_setting_version is NULL!");
        return -1;
    }
    
    dp->sram_trip_file = (EVENT_FILE *)sramFileGetContent("evtTrip.rpt");
    if(dp->sram_trip_file==NULL)
    {
        PRINT_ERR_IEC103("dp->sram_trip_file is NULL!");
        return -1;
    }
    dp->sram_selfsuperv_file = (EVENT_FILE *)sramFileGetContent("evtSelf.rpt");
    if(dp->sram_selfsuperv_file==NULL)
    {
        PRINT_ERR_IEC103("dp->sram_selfsuperv_file is NULL!");
        return -1;
    }
    dp->sram_binchg_file = (EVENT_FILE *)sramFileGetContent("evtBin.rpt");
    if(dp->sram_binchg_file==NULL)
    {
        PRINT_ERR_IEC103("dp->sram_binchg_file is NULL!");
        return -1;
    }
    if ((dp->ewd_refer_table!=NULL) && (dp->ewd_refer_table->num!=0))
    {
        dp->sram_ewd_file = (EVENT_WITH_DATA_FILE *)sramFileGetContent("evtData.rpt");
        if(dp->sram_ewd_file==NULL)
        {
            PRINT_TIP_IEC103("dp->sram_ewd_file is NULL!");
            return -1;
        }
    }
    dp->sram_wave_file = (WAVE_FILE *)sramFileGetContent("wavNof.rpt.f");
    if(dp->sram_wave_file==NULL)
    {
        PRINT_ERR_IEC103("dp->sram_wave_file is NULL!");
        return -1;
    }
    dp->sram_wave_lock_file = (WAVE_FILE *)sramFileGetContent("wavLock.rpt.f");
    if(dp->sram_wave_lock_file==NULL)
    {
        PRINT_ERR_IEC103("dp->sram_wave_lock_file is NULL!");
        return -1;
    }
    dp->sram_run_file = (EVENT_FILE *)sramFileGetContent("evtRun.rpt");
    if(dp->sram_run_file==NULL)
    {
        PRINT_ERR_IEC103("dp->sram_run_file is NULL!");
        return -1;
    }
    
    // 根据Args参数获得是否有dynarec
    if(getSignalAttribute(dp->component_args,3,local_buf)<0)
    {
        ;       // PRINT_TIP_IEC103("no DynaRec included!");
    }
    else
    {
        if(strcmp(local_buf,"dynarec")==0)
        {
            PRINT_TIP_IEC103("DynaRec included!");
            
            dp->sram_dynarec_file = (DYNAREC_FILE *)sramFileGetContent("dynaRec.dat");
            if(dp->sram_dynarec_file==NULL)
            {
                PRINT_ERR_IEC103("dp->sram_dynarec_file is NULL!");
                return -1;
            }
        }
    }
    
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        if(sram_103_trip_addr[i]>=dp->sram_trip_file->header.rpt_num) 
            sram_103_trip_addr[i] = dp->sram_trip_file->header.rpt_addr;  // 此处是建立在SLAVE已经对rpt_addr进行了有效性校验
        if(sram_103_selfsuperv_addr[i]>=dp->sram_selfsuperv_file->header.rpt_num) 
            sram_103_selfsuperv_addr[i] = dp->sram_selfsuperv_file->header.rpt_addr;
        if(sram_103_binchg_addr[i]>=dp->sram_binchg_file->header.rpt_num) 
            sram_103_binchg_addr[i] = dp->sram_binchg_file->header.rpt_addr;
        if(sram_103_nof_addr[i]>=dp->sram_wave_file->header.wave_num) 
            sram_103_nof_addr[i] = dp->sram_wave_file->header.wave_addr;
        if(sram_103_run_addr[i]>=dp->sram_run_file->header.rpt_num) 
            sram_103_run_addr[i] = dp->sram_run_file->header.rpt_addr;
        if ((dp->ewd_refer_table!=NULL) && (dp->ewd_refer_table->num!=0) && (dp->sram_ewd_file!=NULL))
        {
            if(sram_103_ewd_addr[i]>=dp->sram_ewd_file->header.rpt_num) 
                sram_103_ewd_addr[i] = dp->sram_ewd_file->header.rpt_addr;
        }
    }
    
    // 获取LCD创建的遥测置数共享内存
    dp->p_test_telemeter_value = (float *)sramFileGetContent("televalue.f");
    if(dp->p_test_telemeter_value==NULL)
    {
        PRINT_ERR_IEC103("dp->p_test_telemeter_value is NULL!");
        return -1;
    }
    dp->p_test_telemeter_valid = (Uint8 *)sramFileGetContent("televalid.f");
    if(dp->p_test_telemeter_valid==NULL)
    {
        PRINT_ERR_IEC103("dp->p_test_telemeter_valid is NULL!");
        return -1;
    }
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: signalDescCopy
//      Input: IEC103 *dp
//     Output: IEC103 *dp
//     Return: int : 函数执行情况
//Description: 
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   LiDewen        2011-07-17 10:00   用户级+调试级录波模拟量大于254，调试口扰动数据录波仅录用户级波形
//--------------------------------------------------------------------------------
int signalDescCopy(IEC103 *dp)
{
    int i,j,local_index,count;

    if(copySignalDecs(dp->trip_description,dp->trip_refer_table)<0) return -1;
    dp->trip_ctrl_num = 0;
    for(i=0;i<dp->trip_refer_table->num;i++)
    {
        if( (dp->trip_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_trip_ctrl_value[i] = 1;
            dp->trip_ctrl_num++;
        }
        else dp->p_trip_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->selfsuperv_description,dp->selfsuperv_refer_table)<0) return -1;
    dp->selfsuperv_ctrl_num = 0;
    for(i=0;i<dp->selfsuperv_refer_table->num;i++)
    {
        if( (dp->selfsuperv_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_selfsuperv_ctrl_value[i] = 1;
            dp->selfsuperv_ctrl_num++;
        }
        else dp->p_selfsuperv_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->binchg_description,dp->binchg_refer_table)<0) return -1;
    dp->binchg_ctrl_num = 0;
    dp->binchg_yx_ctrl_num = 0;
    dp->binchg_bi_ctrl_num = 0;
    dp->binchg_com_ctrl_num = 0;
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if( (dp->binchg_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_binchg_ctrl_value[i] = 1;
            dp->binchg_ctrl_num++;
            if(dp->p_binchg_yx_ctrl_value[i]) dp->binchg_yx_ctrl_num++;
            if(dp->p_binchg_bi_ctrl_value[i]) dp->binchg_bi_ctrl_num++;
            if(dp->p_binchg_com_ctrl_value[i]) dp->binchg_com_ctrl_num++;
        }
        else
        {
            dp->p_binchg_ctrl_value[i] = 0;
        }
    }
    if(dp->binchg_bi_ctrl_num>254)
    {
        PRINT_ERR_IEC103("ENABLE_BI_NUM of binchg_refer_table over 254!");
        return -1;
    }
    
    if(dp->binchg_com_ctrl_num>254)
    {
        PRINT_ERR_IEC103("IEC103: COMMON_BI_NUM of binchg_refer_table over 254!");
        return -1;
    }
        
    if(copySignalDecs(dp->run_description,dp->run_refer_table)<0) return -1;
    for(i=0;i<dp->run_refer_table->num;i++)
    {
        // 注意：运行报文此处使用103的显示属性
        if( (dp->run_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) dp->p_run_ctrl_value[i] = 1;
        else dp->p_run_ctrl_value[i] = 0;
    }

    if ((dp->ewd_refer_table!=NULL) && (dp->ewd_refer_table->num))
    {
        if(copySignalDecs(dp->ewd_description,dp->ewd_refer_table)<0) return -1;
        dp->ewd_ctrl_num = 0;
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if( (dp->ewd_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
            {
                dp->p_ewd_ctrl_value[i] = 1;
                dp->ewd_ctrl_num++;
            }
            else dp->p_ewd_ctrl_value[i] = 0;
        }
    }

    if ((dp->ewd_data_refer_table!=NULL) && (dp->ewd_data_refer_table->num))
    {
        if(copySignalDecs(dp->p_ewd_data_desc,dp->ewd_data_refer_table)<0) return -1;
        dp->ewd_data_ctrl_num = 0;
        for(i=0;i<dp->ewd_data_refer_table->num;i++)
        {
            if( (dp->p_ewd_data_desc[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
            {
                dp->p_ewd_data_ctrl_value[i] = 1;
                dp->ewd_data_ctrl_num++;
            }
            else dp->p_ewd_data_ctrl_value[i] = 0;
        }
    }

    if(copySignalDecs(dp->telemeter_description,dp->telemeter_refer_table)<0) return -1;
    for(i=0,count=0;i<dp->telemeter_refer_table->num;i++)
    {
        if( (dp->telemeter_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_telemeter_ctrl_value[i] = 1;
            count++;
        }
        else
        {
            dp->p_telemeter_ctrl_value[i] = 0;
        }
    }
    dp->telemeter_valid_num = count;
    
    if(copySignalDecs(dp->telectrl_description,dp->telectrl_refer_table)<0) return -1;
    dp->telectrl_ctrl_num = 0;
    for(i=0;i<dp->telectrl_refer_table->num;i++)
    {
        if( (dp->telectrl_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_telectrl_ctrl_value[i] = 1;
            dp->telectrl_ctrl_num++;
        }
        else dp->p_telectrl_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->telepulse_description,dp->telepulse_refer_table)<0) return -1;
    for(i=0,count=0;i<dp->telepulse_refer_table->num;i++)
    {
        if( (dp->telepulse_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_telepulse_ctrl_value[i] = 1;
            dp->p_telepulse_valid_index[count++] = i;
        }
        else dp->p_telepulse_ctrl_value[i] = 0;
    }
    dp->telepulse_valid_num = count;

    if(copySignalDecs(dp->telectrl_virtual_link_description,dp->telectrl_virtual_link_refer_table)<0) return -1;
    for(i=0;i<dp->telectrl_virtual_link_refer_table->num;i++)
    {
        if( (dp->telectrl_virtual_link_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) dp->p_telectrl_virtual_link_ctrl_value[i] = 1;
        else dp->p_telectrl_virtual_link_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->test_op_zpg_description,dp->test_op_zpg_refer_table)<0) return -1;
    dp->test_op_zpg_ctrl_num = 0;
    for(i=0;i<dp->test_op_zpg_refer_table->num;i++)
    {
        if( (dp->test_op_zpg_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) 
        {
            dp->p_test_op_zpg_ctrl_value[i] = 1;
            dp->test_op_zpg_ctrl_num++;
        }
        else dp->p_test_op_zpg_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->test_zpg_description,dp->test_zpg_refer_table)<0) return -1;
    dp->test_zpg_ctrl_num = 0;
    for(i=0;i<dp->test_zpg_refer_table->num;i++)
    {
        if( (dp->test_zpg_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) 
        {
            dp->p_test_zpg_ctrl_value[i] = 1;
            dp->test_zpg_ctrl_num++;
        }
        else dp->p_test_zpg_ctrl_value[i] = 0;
    }
    
    if(copySignalDecs(dp->teleregulate_description,dp->teleregulate_refer_table)<0) return -1;
    dp->teleregulate_ctrl_num = 0;
    for(i=0;i<dp->teleregulate_refer_table->num;i++)
    {
        if( (dp->teleregulate_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_teleregulate_ctrl_value[i] = 1;
            dp->teleregulate_ctrl_num++;
        }
        else dp->p_teleregulate_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->telestep_description,dp->telestep_refer_table)<0) return -1;
    for(i=0,count=0;i<dp->telestep_refer_table->num;i++)
    {
        if( (dp->telestep_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_telestep_ctrl_value[i] = 1;
            dp->p_telestep_valid_index[count++] = i;
        }
        else dp->p_telestep_ctrl_value[i] = 0;
    }
    dp->telestep_valid_num = count;

    if(copySignalDecs(dp->analog_description,dp->analog_refer_table)<0) return -1;
    // 在可视化工具配置下，标题不能被注释，因而不再用等号判断（即可以内容个数大于标题标识个数）
    if(dp->all_analog_content_num > dp->analog_refer_table->num)
    {
        PRINT_ERR_IEC103("analog_refer_table->num  GT  sum of analog_group_num_refer_table!,sum=%d,refer=%d"
        ,(int)dp->all_analog_content_num,(int)dp->analog_refer_table->num);
        return -1;
    }
    for(i=0;i<dp->analog_title_refer_table->num;i++)
    {
        local_index = 0;
        for(j=0;j<i;j++)
            local_index += dp->p_analog_each_group_num_value[j];
        
        for(j=0;j<dp->p_analog_each_group_num_value[i];j++)
        {
            if( (dp->analog_description[local_index+j]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) dp->p_analog_ctrl_value[local_index+j] = 1;
            else dp->p_analog_ctrl_value[local_index+j] = 0;
        }
    }

    if(copySignalDecs(dp->export_description,dp->export_refer_table)<0) return -1;
    for(i=0;i<dp->export_title_refer_table->num;i++)
    {
        local_index = 0;
        for(j=0;j<i;j++)
            local_index += dp->p_export_each_group_num_value[j];
        
        for(j=0;j<dp->p_export_each_group_num_value[i];j++)
        {
            if( (dp->export_description[local_index+j]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) dp->p_export_ctrl_value[local_index+j] = 1;
            else dp->p_export_ctrl_value[local_index+j] = 0;
        }
    }

    if(copySignalDecs(dp->fault_info_description,dp->fault_info_refer_table)<0) return -1;
    dp->fault_info_ctrl_num = 0;
    for(i = 0; i < dp->fault_info_refer_table->num; i++)
    {
        if((dp->fault_info_description[i]->show_attr & (1 << FORMAT_CTRL_SLAVE)) == 0)
        {
            dp->p_fault_info_ctrl_value[i] = 0;
        }
        else if((dp->fault_info_description[i]->show_attr & (1 << FORMAT_CTRL_NOT_REC)) != 0)
        {
            dp->p_fault_info_ctrl_value[i] = 0;
        }
        else if((dp->fault_info_description[i]->show_attr & (1 << FORMAT_CTRL_IEC103)) == 0)
        {
            dp->p_fault_info_ctrl_value[i] = 0;
        }
        else
        {
            dp->p_fault_info_ctrl_value[i] = 1;
            dp->fault_info_ctrl_num++;
        }
    }

    if(copySignalDecs(dp->wave_analog_description,dp->wave_inst_user_refer_table)<0) return -1;
    if(copySignalDecs(dp->wave_analog_description+dp->wave_inst_user_refer_table->num,dp->wave_inst_debug_refer_table)<0) return -1;
    // 由于会有2次调用,因而必须把值清0
    dp->wave_inst_user_ctrl_num = 0;
    dp->wave_inst_debug_ctrl_num = 0;
    if(dp->wave_inst_user_refer_table->num+dp->wave_inst_debug_refer_table->num)
    {
        dp->acc_number = (Uint8*)calloc(dp->wave_inst_user_refer_table->num+dp->wave_inst_debug_refer_table->num,sizeof(Uint8));
        if(dp->acc_number==NULL)
        {
            PRINT_ERR_IEC103("acc_number calloc NULL!");
            return -1;
        }
    }

    for(i=0;i<dp->wave_inst_user_refer_table->num+dp->wave_inst_debug_refer_table->num;i++)
    {
        // 注意：模拟量录波控制用SLAVE（由于WAVE用SLAVE）
        if( (dp->wave_analog_description[i]->show_attr&(1<<FORMAT_CTRL_SLAVE)) ) 
        {
            dp->p_wave_analog_ctrl_value[i] = 1;
            if(i<dp->wave_inst_user_refer_table->num) 
            {
                dp->acc_number[dp->wave_inst_user_ctrl_num] = (dp->acc_start+dp->wave_inst_user_ctrl_num)&0xFF;
                dp->wave_inst_user_ctrl_num++;
            }
            else
            {
                dp->acc_number[dp->wave_inst_user_ctrl_num+dp->wave_inst_debug_ctrl_num] = (dp->acc_start+dp->wave_inst_user_ctrl_num+dp->wave_inst_debug_ctrl_num)&0xFF;
                dp->wave_inst_debug_ctrl_num++;
            }
        }
        else dp->p_wave_analog_ctrl_value[i] = 0;
    }

    if(copySignalDecs(dp->wave_bin_description,dp->wave_bin_user_refer_table)<0) return -1;
    if(copySignalDecs(dp->wave_bin_description+dp->wave_bin_user_refer_table->num,dp->wave_bin_debug_refer_table)<0) return -1;
    // 由于会有2次调用,因而必须把值清0
    dp->wave_bin_user_ctrl_num = 0;
    dp->wave_bin_debug_ctrl_num = 0;
    for(i=0;i<dp->wave_bin_bit_num;i++)
    {
        // 注意：开关量录波控制用SLAVE（由于WAVE用SLAVE）
        if( dp->wave_bin_description[i]->show_attr&(1<<FORMAT_CTRL_SLAVE) ) 
        {
            dp->p_wave_bin_ctrl_value[i] = 1;
            if(i<dp->wave_bin_user_refer_table->num) 
                dp->wave_bin_user_ctrl_num++;
            else
                dp->wave_bin_debug_ctrl_num++;
        }
        else dp->p_wave_bin_ctrl_value[i] = 0;
    }

    // 稳控装置断面运行方式
    if(copySignalDecs(dp->section_mode_description,dp->section_mode_refer_table)<0) return -1;
    dp->section_mode_valid_num = 0;
    for(i=0,count=0;i<dp->section_mode_refer_table->num;i++)
    {
        if( (dp->section_mode_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) )
        {
            dp->p_section_mode_ctrl_value[i] = 1;
            count += dp->p_section_mode_num_value[i];
            dp->section_mode_valid_num++;
        }
        else
        {     
            dp->p_section_mode_ctrl_value[i] = 0;
        }
    }
    if(dp->section_mode_valid_num > 8)
    {
        // 因每个断面运行方式最多对应32个位描述，而位描述最多254个，因此运行方式个数不能超过8个
        PRINT_ERR_IEC103("num(=%d) of section_mode > 8",dp->section_mode_valid_num);
        return -1;        
    }
    if(count != dp->section_desc_refer_table->num)
    {
        // 有效运行方式的位描述个数总和应该与断面方式描述引用表的个数相同
        PRINT_ERR_IEC103("sum(=%d) of section_mode != dp->section_desc_refer_table->num(=%d)",count,dp->section_desc_refer_table->num);
        return -1;
    }
    if(dp->section_desc_refer_table->num > 254)
    {
        PRINT_ERR_IEC103("dp->section_desc_refer_table->num(=%d) > 254",dp->section_desc_refer_table->num);
        return -1;        
    }
            
    if(copySignalDecs(dp->common_description,dp->common_refer_table)<0) return -1;
    // 在可视化工具配置下，标题不能被注释，因而不再用等号判断（即可以内容个数大于标题标识个数）
    if(dp->all_common_content_num > dp->common_refer_table->num)
    {
        PRINT_ERR_IEC103("common_refer_table->num  GT  sum of common_group_num_refer_table!,sum=%d,refer=%d"
            ,(int)dp->all_common_content_num,(int)dp->common_refer_table->num);
        return -1;
    }
    for(i=0;i<dp->common_title_refer_table->num;i++)
    {
        local_index = 0;
        for(j=0;j<i;j++)
            local_index += dp->p_common_each_group_num_value[j];

        for(j=0;j<dp->p_common_each_group_num_value[i];j++)
        {
            if( (dp->common_description[local_index+j]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) dp->p_common_ctrl_value[local_index+j] = 1;
            else dp->p_common_ctrl_value[local_index+j] = 0;
        }
    }
            
    return 0;
}

int initLanguageNode(IEC103 *dp)
{
    int i;
    LANGUAGE_NODE *p_language_node;
    
    for(i=0;i<sizeof(iec103_translate_str_array)/sizeof(IEC103_TRANSLATE_STR);i++)
    {
        p_language_node = getLanguageDesc(iec103_translate_str_array[i].identity_str);
        if(p_language_node==NULL)
        {
            PRINT_ERR_IEC103("getLanguageDesc %s failed",iec103_translate_str_array[i].identity_str);
            return -1;
        }
        *(iec103_translate_str_array[i].p_language_node) = p_language_node;
    }
    
    return 0;
}

int initIec103Desc(IEC103 *dp)
{
    DEVICEDESC *p_device_desc;
    int i,j,index=0;
    char name[128];
    
    // 装置描述
    p_device_desc = getDeviceDesc();
    if(p_device_desc==NULL)
    {
        PRINT_ERR_IEC103("getDeviceDesc NULL");
        return -1;
    }
    copyGlbDeviceDesc(&(dp->sys_to_app),p_device_desc);
    
    // 定值
    dp->sys_to_app.p_settinggrps = getDeviceSettingGrpInfo();
    if(dp->sys_to_app.p_settinggrps==NULL)
    {
        PRINT_ERR_IEC103("getDeviceSettingGrpInfo NULL");
        return -1;
    }

    if(dp->sys_to_app.p_settinggrps->group_num)
    {
        dp->p_setting_content_num = (Uint32*)calloc(dp->sys_to_app.p_settinggrps->group_num,sizeof(Uint32));
        if(dp->p_setting_content_num==NULL) 
        {
            PRINT_ERR_IEC103("dp->p_setting_content_num calloc fail");
            return -1;
        }
        dp->p_setting_group_value = (Uint8*)calloc(dp->sys_to_app.p_settinggrps->group_num,sizeof(Uint8));
        if(dp->p_setting_group_value==NULL)
        {
            PRINT_ERR_IEC103("dp->p_setting_group_value calloc fail");
            return -1;
        }
    }

    for(i=1;i<dp->sys_to_app.p_settinggrps->group_num;i++)
    {
        dp->p_setting_content_num[i] = dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        dp->all_setting_content_num += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        if(dp->sys_to_app.p_settinggrps->group[i].section_num > dp->multiset_group_max_value)
            dp->multiset_group_max_value = dp->sys_to_app.p_settinggrps->group[i].section_num;
    }

    if(dp->all_setting_content_num)
    {
        dp->setting_description = (DESCRIPTION **)calloc(dp->all_setting_content_num,sizeof(DESCRIPTION *));
        if(dp->setting_description==NULL) 
        {
            PRINT_ERR_IEC103("dp->setting_description calloc fail");
            return -1;
        }
        dp->p_setting_ctrl_value = (Uint8 *)calloc(dp->all_setting_content_num,sizeof(Uint8));
        if(dp->p_setting_ctrl_value==NULL)
        {
            PRINT_ERR_IEC103("dp->p_setting_ctrl_value calloc fail");
            return -1;
        }
        dp->p_setting_gin_value = (Uint16 *)calloc(dp->all_setting_content_num,sizeof(Uint16));
        if(dp->p_setting_gin_value==NULL)
        {
            printf("IEC103 dp->p_setting_gin_value calloc fail\n");
            return -1;
        }
        dp->p_set_buf = (double **)calloc(dp->all_setting_content_num,sizeof(double *));
        if(dp->p_set_buf==NULL)
        {
            PRINT_ERR_IEC103("dp->p_set_buf calloc NULL!");
            return -1;
        }
    }
        
    for(i=1;i<dp->sys_to_app.p_settinggrps->group_num;i++)
    {
        for(j=0;j<dp->sys_to_app.p_settinggrps->group[i].group_item_num;j++)
        {
            dp->setting_description[index] = getDeviceSettingDesc(i,1,j);
            if(dp->setting_description[index]==NULL)
            {
                PRINT_ERR_IEC103("getDeviceSettingDesc NULL,grp=%d,no=%d",i,j);
                return -1;
            }
            
            if( dp->setting_description[index]->show_attr&(1<<FORMAT_CTRL_IEC103) ) dp->p_setting_ctrl_value[index] = 1;
            else dp->p_setting_ctrl_value[index] = 0;
            
            dp->p_set_buf[index] = getDeviceSettingValuePtr(i,1,j);
            if(dp->p_set_buf[index] == NULL)
            {
                PRINT_ERR_IEC103("getDeviceSettingValue(%d,1,%d) failed",i,j);
                return -1;
            }
            index++;
        }
    }

    // 跳闸引用表
    if(dp->trip_refer_table->num)
    {
        dp->trip_description = (DESCRIPTION **)calloc(dp->trip_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->trip_description==NULL) return -1;
        dp->p_trip_ctrl_value = (Uint8 *)calloc(dp->trip_refer_table->num,sizeof(Uint8));
        if(dp->p_trip_ctrl_value==NULL) return -1;
    }

    // 自检引用表
    if(dp->selfsuperv_refer_table->num)
    {
        dp->selfsuperv_description = (DESCRIPTION **)calloc(dp->selfsuperv_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->selfsuperv_description==NULL) return -1;
        dp->p_selfsuperv_ctrl_value = (Uint8 *)calloc(dp->selfsuperv_refer_table->num,sizeof(Uint8));
        if(dp->p_selfsuperv_ctrl_value==NULL) return -1;
    }

    // 变位引用表
    if(dp->binchg_refer_table->num)
    {
        dp->binchg_description = (DESCRIPTION **)calloc(dp->binchg_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->binchg_description==NULL) return -1;
        dp->p_binchg_ctrl_value = (Uint8 *)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
        if(dp->p_binchg_ctrl_value==NULL) return -1;
    }

    // 运行报文引用表
    if(dp->run_refer_table->num)
    {
        dp->run_description = (DESCRIPTION **)calloc(dp->run_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->run_description==NULL) return -1;
        dp->p_run_ctrl_value = (Uint8 *)calloc(dp->run_refer_table->num,sizeof(Uint8));
        if(dp->p_run_ctrl_value==NULL) return -1;
    }

    // 带值报文引用表
    if((dp->ewd_refer_table!=NULL) && (dp->ewd_refer_table->num))
    {
        dp->ewd_description = (DESCRIPTION **)calloc(dp->ewd_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->ewd_description==NULL) return -1;
        dp->p_ewd_ctrl_value = (Uint8 *)calloc(dp->ewd_refer_table->num,sizeof(Uint8));
        if(dp->p_ewd_ctrl_value==NULL) return -1;
    }

    if((dp->ewd_data_refer_table!=NULL) && (dp->ewd_data_refer_table->num))
    {
        dp->p_ewd_data_desc = (DESCRIPTION **)calloc(dp->ewd_data_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->p_ewd_data_desc==NULL) return -1;
        dp->p_ewd_data_ctrl_value = (Uint8 *)calloc(dp->ewd_data_refer_table->num,sizeof(Uint8));
        if(dp->p_ewd_data_ctrl_value==NULL) return -1;
    }

    // 遥测引用表
    if(dp->telemeter_refer_table->num)
    {
        dp->telemeter_description = (DESCRIPTION **)calloc(dp->telemeter_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->telemeter_description==NULL) return -1;
        dp->p_telemeter_ctrl_value = (Uint8 *)calloc(dp->telemeter_refer_table->num,sizeof(Uint8));
        if(dp->p_telemeter_ctrl_value==NULL) return -1;
    }

    // 遥控引用表
    if(dp->telectrl_refer_table->num)
    {
        dp->telectrl_description = (DESCRIPTION **)calloc(dp->telectrl_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->telectrl_description==NULL) return -1;
        dp->p_telectrl_ctrl_value = (Uint8 *)calloc(dp->telectrl_refer_table->num,sizeof(Uint8));
        if(dp->p_telectrl_ctrl_value==NULL) return -1;
    }

    // 遥脉引用表
    if(dp->telepulse_refer_table->num)
    {
        dp->telepulse_description = (DESCRIPTION **)calloc(dp->telepulse_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->telepulse_description==NULL) return -1;
        dp->p_telepulse_ctrl_value = (Uint8 *)calloc(dp->telepulse_refer_table->num,sizeof(Uint8));
        if(dp->p_telepulse_ctrl_value==NULL) return -1;
        dp->p_telepulse_valid_index = (Uint16 *)calloc(dp->telepulse_refer_table->num,sizeof(Uint16));
        if(dp->p_telepulse_valid_index==NULL) return -1;
    }

    // 遥控软压板引用表
    if(dp->telectrl_virtual_link_refer_table->num)
    {
        dp->telectrl_virtual_link_description = (DESCRIPTION **)calloc(dp->telectrl_virtual_link_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->telectrl_virtual_link_description==NULL) return -1;
        dp->p_telectrl_virtual_link_ctrl_value = (Uint8 *)calloc(dp->telectrl_virtual_link_refer_table->num,sizeof(Uint8));
        if(dp->p_telectrl_virtual_link_ctrl_value==NULL) return -1;
    }

    // 遥控接地试跳引用表
    if(dp->test_op_zpg_refer_table->num)
    {
        dp->test_op_zpg_description = (DESCRIPTION **)calloc(dp->test_op_zpg_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->test_op_zpg_description==NULL) return -1;
        dp->p_test_op_zpg_ctrl_value = (Uint8 *)calloc(dp->test_op_zpg_refer_table->num,sizeof(Uint8));
        if(dp->p_test_op_zpg_ctrl_value==NULL) return -1;
    }

    // 接地选线数据引用表
    if(dp->test_zpg_refer_table->num)
    {
        dp->test_zpg_description = (DESCRIPTION **)calloc(dp->test_zpg_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->test_zpg_description==NULL) return -1;
        dp->p_test_zpg_ctrl_value = (Uint8 *)calloc(dp->test_zpg_refer_table->num,sizeof(Uint8));
        if(dp->p_test_zpg_ctrl_value==NULL) return -1;
    }

    // 遥调引用表
    if(dp->teleregulate_refer_table->num)
    {
        dp->teleregulate_description = (DESCRIPTION **)calloc(dp->teleregulate_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->teleregulate_description==NULL) return -1;
        dp->p_teleregulate_ctrl_value = (Uint8 *)calloc(dp->teleregulate_refer_table->num,sizeof(Uint8));
        if(dp->p_teleregulate_ctrl_value==NULL) return -1;
    }

    // 档位引用表
    if(dp->telestep_refer_table->num)
    {
        dp->telestep_description = (DESCRIPTION **)calloc(dp->telestep_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->telestep_description==NULL) return -1;
        dp->p_telestep_ctrl_value = (Uint8 *)calloc(dp->telestep_refer_table->num,sizeof(Uint8));
        if(dp->p_telestep_ctrl_value==NULL) return -1;
        dp->p_telestep_valid_index = (Uint16 *)calloc(dp->telestep_refer_table->num,sizeof(Uint16));
        if(dp->p_telestep_valid_index==NULL) return -1;
    }

    if(dp->all_analog_content_num)
    {
        dp->analog_description = (DESCRIPTION **)calloc(dp->all_analog_content_num,sizeof(DESCRIPTION *));
        if(dp->analog_description==NULL) return -1;
        dp->p_analog_ctrl_value = (Uint8 *)calloc(dp->all_analog_content_num,sizeof(Uint8));
        if(dp->p_analog_ctrl_value==NULL) return -1;
        dp->p_analog_gin_value = (Uint16 *)calloc(dp->all_analog_content_num,sizeof(Uint16));
        if(dp->p_analog_gin_value==NULL) return -1;
    }

    if(dp->all_export_content_num)
    {
        dp->export_description = (DESCRIPTION **)calloc(dp->all_export_content_num,sizeof(DESCRIPTION *));
        if(dp->export_description==NULL) return -1;
        dp->p_export_ctrl_value = (Uint8 *)calloc(dp->all_export_content_num,sizeof(Uint8));
        if(dp->p_export_ctrl_value==NULL) return -1;
    }

    // 故障报告引用表
    if(dp->fault_info_refer_table->num)
    {
        dp->fault_info_description = (DESCRIPTION **)calloc(dp->fault_info_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->fault_info_description==NULL) return -1;

        dp->p_fault_info_ctrl_value = (Uint8 *)calloc(dp->fault_info_refer_table->num,sizeof(Uint8));
        if(dp->p_fault_info_ctrl_value==NULL) return -1;

        dp->p_fault_info_gin_value = (Uint16*)calloc(dp->fault_info_refer_table->num,sizeof(Uint16));
        if(dp->p_fault_info_gin_value==NULL) return -1;

        //dp->p_hdr_fault_info = malloc(sizeof(HDR_FAULTINFO) + sizeof(FAULT_ITEM) * (dp->fault_info_refer_table->num - 1));
        //if (NULL == dp->p_hdr_fault_info)
        //{
        //    PRINT_ERR_IEC103("p_hdr_fault_info calloc failed");
        //    return -1;
        //}
        //dp->p_hdr_fault_info->max_num = dp->fault_info_refer_table->num;
    }

    // 模拟量录波引用表
    if(dp->wave_analog_num)
    {
        dp->wave_analog_description = (DESCRIPTION **)calloc(dp->wave_analog_num,sizeof(DESCRIPTION *));
        if(dp->wave_analog_description==NULL) return -1;
        dp->p_wave_analog_ctrl_value = (Uint8 *)calloc(dp->wave_analog_num,sizeof(Uint8));
        if(dp->p_wave_analog_ctrl_value==NULL) return -1;
    }

    // 开关量录波引用表
    if(dp->wave_bin_bit_num)
    {
        dp->wave_bin_description = (DESCRIPTION **)calloc(dp->wave_bin_bit_num,sizeof(DESCRIPTION *));
        if(dp->wave_bin_description==NULL) return -1;
        dp->p_wave_bin_ctrl_value = (Uint8 *)calloc(dp->wave_bin_bit_num,sizeof(Uint8));
        if(dp->p_wave_bin_ctrl_value==NULL) return -1;
    }

    // 稳控装置断面运行方式引用表
    if(dp->section_mode_refer_table->num)
    {
        dp->section_mode_description = (DESCRIPTION **)calloc(dp->section_mode_refer_table->num,sizeof(DESCRIPTION *));
        if(dp->section_mode_description==NULL) return -1;
        dp->p_section_mode_ctrl_value = (Uint8 *)calloc(dp->section_mode_refer_table->num,sizeof(Uint8));
        if(dp->p_section_mode_ctrl_value==NULL) return -1;
        dp->p_section_mode_gin_value = (Uint16 *)calloc(dp->section_mode_refer_table->num,sizeof(Uint16));
        if(dp->p_section_mode_gin_value==NULL) return -1;
    }    
    if(dp->section_desc_refer_table->num)
    {
        dp->p_section_desc_gin_h_value = (Uint8 *)calloc(dp->section_desc_refer_table->num,sizeof(Uint8));
        if(dp->p_section_desc_gin_h_value==NULL) return -1;
    }
  
    // 扩展输出
    dp->extended_output_description = (DESCRIPTION **)calloc(EXTENDED_OUTPUT_NUM,sizeof(DESCRIPTION *));
    if(dp->extended_output_description==NULL) return -1;
    dp->p_extended_output_ctrl_value = (Uint8 *)calloc(EXTENDED_OUTPUT_NUM,sizeof(Uint8));
    if(dp->p_extended_output_ctrl_value==NULL) return -1;
    dp->p_extended_output_gin_value = (Uint16 *)calloc(EXTENDED_OUTPUT_NUM,sizeof(Uint16));
    if(dp->p_extended_output_gin_value==NULL) return -1;
    for(i=0;i<EXTENDED_OUTPUT_NUM;i++)
    {
        sprintf(name,"B%02d.Iec103.extern_cmd%01d",mcpu_address,i+1);
        dp->extended_output_description[i] = getSignalDesc(name);
        if(dp->extended_output_description[i] == NULL)
        {
            PRINT_ERR_IEC103("getSignalDesc(%s) NULL",name);
            return -1;
        }
        if( (dp->extended_output_description[i]->show_attr&(1<<FORMAT_CTRL_IEC103)) ) dp->p_extended_output_ctrl_value[i] = 1;
        else dp->p_extended_output_ctrl_value[i] = 0;
    }

    if(dp->all_common_content_num)
    {
        dp->common_description = (DESCRIPTION **)calloc(dp->all_common_content_num,sizeof(DESCRIPTION *));
        if(dp->common_description==NULL) return -1;
        dp->p_common_ctrl_value = (Uint8 *)calloc(dp->all_common_content_num,sizeof(Uint8));
        if(dp->p_common_ctrl_value==NULL) return -1;
        dp->p_common_gin_value = (Uint16 *)calloc(dp->all_common_content_num,sizeof(Uint16));
        if(dp->p_common_gin_value==NULL) return -1;
    }
    
    if(signalDescCopy(dp)<0) return -1;

    if(getEditedSettingGroup(dp)<0) return -1;

    dp->set_grp_old = dp->sys_to_app.p_settinggrps->current_section;
    
    return 0;
}

//int init103WaveData(IEC103 *dp)
//{
//    int i;
//    
//    for(i=0;i<COMM_CONNECT_MAX;i++)
//    {
//        if(dp->wave_analog_num)
//        {
//            app103[i].nflash_wave_data.p_analog_max = (double*)calloc(dp->wave_analog_num,sizeof(double));
//            if(app103[i].nflash_wave_data.p_analog_max==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_analog_max calloc failed");
//                return -1;
//            }
//            app103[i].nflash_wave_data.p_analog_min = (double*)calloc(dp->wave_analog_num,sizeof(double));
//            if(app103[i].nflash_wave_data.p_analog_min==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_analog_min calloc failed");
//                return -1;
//            }
//            app103[i].nflash_wave_data.p_analog_coef_a = (double*)calloc(dp->wave_analog_num,sizeof(double));
//            if(app103[i].nflash_wave_data.p_analog_coef_a==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_analog_coef_a calloc failed");
//                return -1;
//            }
//            app103[i].nflash_wave_data.p_analog_coef_b = (double*)calloc(dp->wave_analog_num,sizeof(double));
//            if(app103[i].nflash_wave_data.p_analog_coef_b==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_analog_coef_b calloc failed");
//                return -1;
//            }
//            app103[i].nflash_wave_data.p_analog_buf = (double*)calloc(dp->wave_analog_num*dp->wave_nof_dot_max_num,sizeof(double));
//            if(app103[i].nflash_wave_data.p_analog_buf==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_analog_buf calloc failed");
//                return -1;
//            }
//        }
//        
//        if(dp->wave_user_bin_int16_num) 
//        { 
//            app103[i].nflash_wave_data.p_user_bin_buf = (Uint16*)calloc(dp->wave_user_bin_int16_num*dp->wave_nof_dot_max_num,sizeof(Uint16));
//            if(app103[i].nflash_wave_data.p_user_bin_buf==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_user_bin_buf calloc failed");
//                return -1;
//            }
//        }
//        
//        if(dp->wave_debug_bin_int16_num)
//        {
//            app103[i].nflash_wave_data.p_debug_bin_buf = (Uint16*)calloc(dp->wave_debug_bin_int16_num*dp->wave_nof_dot_max_num,sizeof(Uint16));
//            if(app103[i].nflash_wave_data.p_debug_bin_buf==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_debug_bin_buf calloc failed");
//                return -1;
//            }
//        }
//        
//        if(dp->all_setting_content_num)
//        {
//            app103[i].nflash_wave_data.p_set_buf = (VALUE*)calloc(dp->all_setting_content_num,sizeof(VALUE));
//            if(app103[i].nflash_wave_data.p_set_buf==NULL)
//            {
//                PRINT_ERR_IEC103("nflash_wave_data[i].p_analog_buf calloc failed");
//                return -1;
//            }
//        }
//    }
//    
//    return 0;
//}

//int externSetTimeEnable(IEC103 *dp)
//{
//    dp->extern_set_time_enable = *(dp->p_extern_set_time_enable);
//    
//    return 0;
//}

//int commTestEnable(IEC103 *dp)
//{
//    int port;
//    
//    if( *(dp->p_comm_test_enable) ) 
//    {
//        for(port=0;port<COMM_PORT_NUM;port++)
//        {
//            *(app103[port].p_sram_103_trip_addr) = dp->sram_trip_file->header.rpt_addr;
//            *(app103[port].p_sram_103_selfsuperv_addr) = dp->sram_selfsuperv_file->header.rpt_addr;
//            *(app103[port].p_sram_103_binchg_addr) = dp->sram_binchg_file->header.rpt_addr;
//            *(app103[port].p_sram_103_nof_addr) = dp->sram_wave_file->header.wave_addr;
//        }
//    }
//    
//    return 0;
//}

int telemeterThresholdInit(IEC103 *dp)
{
    int i;

    if(dp->init_start==0) return 0;

    for(i=0;i<dp->telemeter_refer_table->num;i++)
    {
        // 变化上送的时候，以norm值为基准
        dp->p_telemeter_threshold[i] = dp->telemeter_description[i]->config.d_float.norm;
    }

    return 0;
}

int getEditedSettingGroup(IEC103 *dp)
{
    int i;
    
    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        if(app103[i].edit_set_section_modified==0)
            app103[i].edit_set_section = dp->sys_to_app.p_settinggrps->current_section;
    }
    
    return 0;
}


int initCommXmlStr(IEC103 *dp)
{
    int i,refer_table_num;
    
    dp->comm_xml_str_array_num = sizeof(comm_xml_str_fixed)/sizeof(COMM_XML_STR);
    
    comm_xml_str_array = (COMM_XML_STR *)calloc(dp->comm_xml_str_array_num, sizeof(COMM_XML_STR));
    if (comm_xml_str_array==NULL)
    {
        PRINT_ERR_IEC103("malloc comm_xml_str_array failed");
        return -1;
    }
    
    memcpy(comm_xml_str_array,comm_xml_str_fixed,sizeof(comm_xml_str_fixed));
    
    for(i=0;i<dp->comm_xml_str_array_num;i++)
    {
        if (comm_xml_str_array[i].function != NULL)
        {
            refer_table_num = comm_xml_str_array[i].function(dp,i);
            if (refer_table_num<0)
            {
                return -1;
            }
            else
            {
                comm_xml_str_array[i].refer_table_num = refer_table_num;
            }
        }
        // else // 如果function == NULL则表示为分组的子组，在分组的回调函数里refer_table_num已经赋值
    }
    
//    for(i=0;i<dp->comm_xml_str_array_num;i++)
//    {
//        printf("comm_array[%d].refer_table_num = %d, type = %d, start_str = %s\n"
//        ,i
//        ,comm_xml_str_array[i].refer_table_num
//        ,comm_xml_str_array[i].type
//        ,comm_xml_str_array[i].start_str
//        );
//    }
    
    return 0;
}

int getTripReferTableNum(IEC103 *dp, int index)
{
    if (dp->trip_refer_table==NULL) return -1;
    else return dp->trip_refer_table->num;
}

int getSelfsupervReferTableNum(IEC103 *dp, int index)
{
    if (dp->selfsuperv_refer_table==NULL) return -1;
    else return dp->selfsuperv_refer_table->num;
}

int getEnableBiNum(IEC103 *dp, int index)
{
    int i,num=0;
    
    if (dp->binchg_refer_table==NULL) return -1;
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if (dp->p_binchg_bi_ctrl_value[i])
        {
            num++;
        }
    }
    
    return num;
}

int getOtherBiNum(IEC103 *dp, int index)
{
    int i,num=0;
    
    if (dp->binchg_refer_table==NULL) return -1;
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if (dp->p_binchg_bi_ctrl_value[i]==0)
        {
            num++;
        }
    }
    
    return num;
}

int getBinchgReferTableNum(IEC103 *dp, int index)
{
    if (dp->binchg_refer_table==NULL) return -1;
    else return dp->binchg_refer_table->num;
}

int getTelemeterReferTableNum(IEC103 *dp, int index)
{
    if (dp->telemeter_refer_table==NULL) return -1;
    else return dp->telemeter_refer_table->num;
}

int getTelectrlReferTableNum(IEC103 *dp, int index)
{
    if (dp->telectrl_refer_table==NULL) return -1;
    else return dp->telectrl_refer_table->num;
}

int getTeleregulateReferTableNum(IEC103 *dp, int index)
{
    if (dp->teleregulate_refer_table==NULL) return -1;
    else return dp->teleregulate_refer_table->num;
}

int getTelepulseReferTableNum(IEC103 *dp, int index)
{
    if (dp->telepulse_refer_table==NULL) return -1;
    else return dp->telepulse_refer_table->num;
}

int getTestOpReferTableNum(IEC103 *dp, int index)
{
    if (dp->test_op_zpg_refer_table==NULL) return -1;
    else return dp->test_op_zpg_refer_table->num;
}

int getTestZpgReferTableNum(IEC103 *dp, int index)
{
    if (dp->test_zpg_refer_table==NULL) return -1;
    else return dp->test_zpg_refer_table->num;
}

// XML文件里仅有软压板组，此处把所有的定值组都加入comm_xml_str_array方便以后扩展
// 在parseCommInfoFile函数处理时，会把非软压板组的跳过
int addSetGrp(IEC103 *dp, int index)
{
    int i,old_num,new_num,next_num;
    COMM_XML_STR *p_comm_xml_str;
    Uint8 vbi_group_num=0;
    
    old_num = dp->comm_xml_str_array_num;
    new_num = old_num + dp->sys_to_app.p_settinggrps->group_num - 1;
    next_num = old_num - index - 1; // 要往后移的个数
    
    p_comm_xml_str = realloc((COMM_XML_STR *)comm_xml_str_array,new_num*sizeof(COMM_XML_STR));
    if(p_comm_xml_str==NULL)
    {
        PRINT_ERR_IEC103("realloc comm_xml_str_array failed");
        return -1;
    }
    comm_xml_str_array = p_comm_xml_str;
    
    // 把index后的结构体往后移dp->sys_to_app.p_settinggrps->group_num-1个
    for(i=0;i<next_num;i++)
    {
        memmove((void *)(comm_xml_str_array+new_num-1-i), (void *)(comm_xml_str_array+old_num-1-i), sizeof(COMM_XML_STR));
    }
    
    // 插入新的dp->sys_to_app.p_settinggrps->group_num-1个子组，并且给子组的refer_table_num赋值
    for(i=0;i<dp->sys_to_app.p_settinggrps->group_num-1;i++)
    {
        comm_xml_str_setgrp.refer_table_num = dp->sys_to_app.p_settinggrps->group[i+1].group_item_num;
        memcpy(comm_xml_str_array+index+1+i,&comm_xml_str_setgrp,sizeof(COMM_XML_STR));
        
        // 此处仅判断软压板组的条目个数不能超过254，因为目前非软压板组的定值组是自动分配的，允许其多组
        if (strstr(dp->sys_to_app.p_settinggrps->group[i+1].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE]) != NULL)
        {
            if (comm_xml_str_setgrp.refer_table_num > 254)
            {
                PRINT_ERR_IEC103("settinggrps( %s ), group_item_num(%d) > 254"
                ,dp->sys_to_app.p_settinggrps->group[i+1].desc[dp->language_type]
                ,dp->sys_to_app.p_settinggrps->group[i+1].group_item_num);
                return -1;
            }
            
            vbi_group_num++;
        }
    }
    
    dp->comm_xml_str_array_num = new_num;
//    return (dp->sys_to_app.p_settinggrps->group_num-1);
    return vbi_group_num; // 仅返回软压板组的个数，以和XML文件进行匹配校验
}

int addMeasGrp(IEC103 *dp, int index)
{
    int i,old_num,new_num,next_num;
    COMM_XML_STR *p_comm_xml_str;
    
    if(dp->analog_title_refer_table==NULL) return -1;
    old_num = dp->comm_xml_str_array_num;
    new_num = old_num + dp->analog_title_refer_table->num;
    next_num = old_num - index - 1; // 要往后移的个数
    
    p_comm_xml_str = realloc((COMM_XML_STR *)comm_xml_str_array,new_num*sizeof(COMM_XML_STR));
    if(p_comm_xml_str==NULL)
    {
        PRINT_ERR_IEC103("realloc comm_xml_str_array failed");
        return -1;
    }
    comm_xml_str_array = p_comm_xml_str;
    
    // 把index后的结构体往后移dp->analog_title_refer_table->num个
    for(i=0;i<next_num;i++)
    {
        memmove((void *)(comm_xml_str_array+new_num-1-i), (void *)(comm_xml_str_array+old_num-1-i), sizeof(COMM_XML_STR));
    }
    
    // 插入新的dp->analog_title_refer_table->num个子组，并且给子组的refer_table_num赋值
    for(i=0;i<dp->analog_title_refer_table->num;i++)
    {
        comm_xml_str_measgrp.refer_table_num = dp->p_analog_each_group_num_value[i];
        memcpy(comm_xml_str_array+index+1+i,&comm_xml_str_measgrp,sizeof(COMM_XML_STR));
        
        if (comm_xml_str_measgrp.refer_table_num > 254)
        {
            PRINT_ERR_IEC103("analog_title_refer_table(%d), group_item_num(%d) > 254"
            ,i
            ,dp->p_analog_each_group_num_value[i]);
            return -1;
        }
    }
    
    dp->comm_xml_str_array_num = new_num;
    return dp->analog_title_refer_table->num;
}

int getFaultInfoReferTableNum(IEC103 *dp, int index)
{
    if (dp->fault_info_refer_table==NULL) return -1;
    else return (dp->fault_info_refer_table->num+1); // 加了一个“电网故障序号”
}

