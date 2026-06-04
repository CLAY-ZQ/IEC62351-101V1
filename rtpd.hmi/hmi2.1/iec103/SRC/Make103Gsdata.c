
// 返回组的个数（应该和引用表条目个数一致，可能是0）；出错返回-1
// 比如解析<TripGrp item_num="47">，返回值为47
int32 getXmlItemNum(const char *p_in_buf, Uint8 str_type)
{
    static char line_buf[1024];
    char *p_pos1;
    Uint8 err_flag=0;
    int item_num=0;
    
    strcpy(line_buf,p_in_buf);
    
    if (str_type==PARENT) // 如果是父组，则搜索"grp_num=\"
    {
        p_pos1 = getStringByFormat(line_buf, grp_num_str, double_quotation_str);
    }
    else // 如果无子组或者是子组，则搜索"item_num=\"
    {
        p_pos1 = getStringByFormat(line_buf, item_num_str, double_quotation_str);
    }
    
    if (p_pos1 != NULL)
    {
        item_num = atoi(p_pos1);
    }
    else
    {
        err_flag |= 0x01;
        return -1;
    }
    
    return item_num;
}

// 返回GIN号；出错返回-1；未找到返回0；
// 比如解析<DI desc="手动录波触发" sAddr="B01.Lcd.rec_manual_trig_flag" gin_grp="201" gin_idx="1"/>，返回值为51457(0xc901)
int32 getXmlItemGin(const char *p_in_buf, const char *p_start_str, const char *p_end_str, Uint16 *index)
{
    static char line_buf[1024],tmp_buf[1024];
    char *p_line_buf,*p_pos1,*p_pos2;
    Uint8 err_flag=0;
    int32 gin=0;
    Uint16 gin_h,gin_l;
    
    strcpy(line_buf,p_in_buf);
    p_line_buf = getStringByFormat(line_buf, p_start_str, p_end_str);
    if (p_line_buf != NULL)
    {
        strcpy(tmp_buf,p_line_buf);
        p_pos1 = getStringByFormat(p_line_buf, gin_grp_str, double_quotation_str);
        if (p_pos1 != NULL)
        {
            gin_l = atoi(p_pos1); // GIN组号
            if ((gin_l==0) || (gin_l>255))
            {
                err_flag |= 0x04;
            }
            p_pos2 = getStringByFormat(tmp_buf, gin_idx_str, double_quotation_str);
            if (p_pos2 != NULL)
            {
                gin_h = atoi(p_pos2); // GIN条目号
                if ((gin_h==0) || (gin_h>254))
                {
                    err_flag |= 0x08;
                }
                
                gin = ((gin_h<<8) | gin_l) & 0xFFFF;
            }
            else
            {
                err_flag |= 0x02;
            }
        }
        else
        {
            err_flag |= 0x01;
        }
    }
    
    if (err_flag)
    {
        return -1;
    }
    else // 取得索引，主要用于硬压板和其他遥信
    {
        strcpy(line_buf,p_in_buf);
        p_line_buf = getStringByFormat(line_buf, idx_str, double_quotation_str);
        if (p_line_buf != NULL)
        {
            *index = atoi(p_line_buf); // 索引
        }
        else
        {
            *index = 0xFFFF;
        }
        
        return gin;
    }
}

// 返回-1表示解析文件出错，装置输出告警；
// 返回1表示解析成功，按照COMM_INFO_CFG.XML文件配置来形成点表；
// 不能返回0；
int parseCommInfoFile(IEC103 *dp)
{
    FILE   *fp;
    static char line_buf[1024];
    Uint32 line_num,err_flag=0,local_index;
    int32  gin;
    int16 item_num;
    Uint16 i,j,di_count,parsed_index;
    Uint8  search_twice,parent_flag=0,parent_index=0,child_count=0,err_count=0,setgrp_num=0;
    
    memset(dp->gs_group_info,0,sizeof(GS_GROUP_STR)*GS_DATA_GROUP_MAX);
    memset(dp->gs_data_attr,0,sizeof(GS_ATTR_STR)*GIN_NUM_MAX);
    
    fp = fopen(fp_cfg_name,"r");
    if (fp == NULL)
    {
        PRINT_TIP_IEC103("fopen %s error",fp_cfg_name);
        return -1;
    }
    
    line_num = 0;
//    
//    // COMM_INFO_CFG.XML文件匹配性校验；校验装置类型和管理序号
//    while(!feof(fp))
//    {
//        line_num++;
//        if (myfgets(line_buf,1024,fp)==NULL)
//        {
//            PRINT_ERR_IEC103("myfgets is null, line_num = %ld",line_num);
//            fclose(fp);
//            return -1;
//        }
//        
//        p_line_buf = strstr(line_buf,device_id_str);
//        if (p_line_buf) // 找到装置类型关键字
//        {
//            strcpy(tmp_buf,p_line_buf);
//            p_pos1 = getStringByFormat(p_line_buf, double_quotation_str, double_quotation_str);
//            if (p_pos1 != NULL)
//            {
//                if (strcmp(p_pos1,dp->sys_to_app.p_devicedesc->device_type)!=0)
//                {
//                    PRINT_TIP_IEC103("device type dosen't match!");
//                    fclose(fp);
//                    return -1;
//                }
//                
//                p_line_buf = strstr(tmp_buf,subq_id_str);
//                if (p_line_buf) // 找到管理序号关键字
//                {
//                    p_pos1 = getStringByFormat(p_line_buf, double_quotation_str, double_quotation_str);
//                    if (p_pos1 != NULL)
//                    {
//                        if (strcmp(p_pos1,dp->sys_to_app.p_devicedesc->manager_no)!=0)
//                        {
//                            PRINT_TIP_IEC103("SUBQ dosen't match!");
//                            fclose(fp);
//                            return -1;
//                        }
//                        else
//                        {
//                            check_version_flg = 1;
//                        }
//                    }
//                }
//            }
//            
//            break;
//        }
//    }
//    
//    // 未找到装置类型和管理序号校验，或者校验出错，则报错返回
//    if (check_version_flg == 0)
//    {
//        PRINT_ERR_IEC103("cfg version check error, line %ld: %s",line_num,line_buf);
//        fclose(fp);
//        return -1;
//    }
    
    err_flag = 0;
    for (i=0; i<dp->comm_xml_str_array_num; i++)
    {
        // 跳过非软压板组的定值组
        if ((comm_xml_str_array[i].attr == CHILD) && (comm_xml_str_array[i].type == GSDT_SETTING))
        {
            setgrp_num++;
            if (strstr(dp->sys_to_app.p_settinggrps->group[setgrp_num].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE]) == NULL)
            {
                continue;
            }
        }
        
        local_index = 0;
        search_twice = 0;
        while(!feof(fp))    // 未到文件尾
        {
            line_num++;
            if (myfgets(line_buf,1024,fp)==NULL)
            {
                PRINT_ERR_IEC103("myfgets is null, line_num = %ld",line_num);
                fclose(fp);
                return -1;
            }
            
            // 如果是父组结束，则校验实际解析的子组个数是否与父组的子组个数相等
            if ((parent_flag == 1) && (strstr(line_buf,(const char *)(comm_xml_str_array[parent_index].end_str))))
            {
                if (child_count != comm_xml_str_array[parent_index].refer_table_num)
                {
                    err_flag |= 0x200;
                    err_count++;
                    PRINT_ERR_IEC103("num of child item (%d) != refer_table_num(%d), line %ld: %s",child_count,comm_xml_str_array[parent_index].refer_table_num,line_num,line_buf);
                }
                
                if (child_count > 250)
                {
                    err_flag |= 0x1000;
                    err_count++;
                    PRINT_ERR_IEC103("num of child item (%d) > 250, line %ld: %s",child_count,line_num,line_buf);
                }
                
                // 清父子组相关标志
                parent_flag = 0;
                parent_index = 0;
                child_count = 0;
                
                continue;
            }
            
            if (strstr(line_buf,(const char *)(comm_xml_str_array[i].start_str))) // 找到组开始关键字
            {
                // 如果曾经找到过父组，但是没找到父组结束(即本组已经不是该父组的子组)，则报错（要求父子组必须顺序排列）
                if ( (parent_flag == 1)
                  && (  (comm_xml_str_array[i].attr != CHILD)
                     || (comm_xml_str_array[i].type != comm_xml_str_array[parent_index].type)))
                {
                    err_flag |= 0x400;
                    err_count++;
                    PRINT_ERR_IEC103("can't find the end of parent group[%d], line %ld: %s",parent_index,line_num,line_buf);
                    
                    // 清父子组相关标志
                    parent_flag = 0;
                    parent_index = 0;
                    child_count = 0;
                }
                
                if (comm_xml_str_array[i].attr == PARENT) // 如果是父组，则置标志，下面会直接跳出
                {
                    parent_flag = 1;
                    parent_index = i;
                    child_count = 0;
                }
                else if (comm_xml_str_array[i].attr == CHILD) // 如果是子组，则判断是否上一个被记住的父组的子组
                {
                    if (comm_xml_str_array[i].type == comm_xml_str_array[parent_index].type)
                    {
                        child_count++;
                        
                        if (child_count>comm_xml_str_array[parent_index].refer_table_num) // 防止子组个数超出
                        {
                            err_flag |= 0x2000;
                            err_count++;
                            PRINT_ERR_IEC103("num of child item (%d) > refer_table_num(%d), line %ld: %s",child_count,comm_xml_str_array[parent_index].refer_table_num,line_num,line_buf);
                            break;
                        }
                        
                        if (comm_xml_str_array[i].type == GSDT_SETTING)
                        {
                            for(j=1;j<setgrp_num;j++)
                            {
                                local_index += dp->sys_to_app.p_settinggrps->group[j].group_item_num;
                            }
                            
                            // 此处把定值类型重新分类为：定值、软压板、参数（目前实际上只可能是软压板）
                            if(strstr(dp->sys_to_app.p_settinggrps->group[setgrp_num].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE])!=NULL)
                            {
                                comm_xml_str_array[i].type = GSDT_ENABLE_VBI;
                            }
                            else if(strstr(dp->sys_to_app.p_settinggrps->group[setgrp_num].desc[LANGUAGE_CHINESE],setting_element->desc[LANGUAGE_CHINESE])!=NULL)
                            {
                                ;//comm_xml_str_array[i].type = GSDT_SETTING;
                            }
                            else
                            {
                                comm_xml_str_array[i].type = GSDT_PARAMETER;
                            }
                        }
                        else if (comm_xml_str_array[i].type == GSDT_MEASURE)
                        {
                            for(j=1;j<child_count;j++)
                            {
                                local_index += dp->p_analog_each_group_num_value[j-1];
                            }
                        }
                    }
                    else
                    {
                        err_flag |= 0x100;
                        err_count++;
                        PRINT_ERR_IEC103("group[%d] isn't the child of group[%d], line %ld: %s",i,parent_index,line_num,line_buf);
                        break;
                    }
                }
                
                item_num = getXmlItemNum((const char *)line_buf,comm_xml_str_array[i].attr);
                if (item_num<0)
                {
                    err_flag |= 0x01;
                    err_count++;
                    PRINT_ERR_IEC103("Get item_num of \"%s\" error, line %ld: %s",comm_xml_str_array[i].start_str,line_num,line_buf);
                }
                else
                {
                    // 校验个数相等；
                    if (item_num == comm_xml_str_array[i].refer_table_num)
                    {
                        if (item_num == 0) // 如果个数是0，则直接跳出
                        {
                            break;
                        }
                        
                        if (comm_xml_str_array[i].attr == PARENT) // 如果是父组，则直接跳出
                        {
                            break;
                        }
                        
                        di_count = 0;
                        while(!feof(fp))
                        {
                            line_num++;
                            if (myfgets(line_buf,1024,fp)==NULL)
                            {
                                PRINT_ERR_IEC103("myfgets is null, line_num = %ld",line_num);
                                fclose(fp);
                                return -1;
                            }
                            
                            // 判断本组结束
                            if (  (strstr(line_buf,(const char *)(comm_xml_str_array[i].end_str)))
                               || (di_count > comm_xml_str_array[i].refer_table_num))
                            {
                                break;
                            }
                            
                            gin = getXmlItemGin((const char *)line_buf, (const char *)di_start_str, (const char *)di_end_str, &parsed_index);
                            if (gin<0)
                            {
                                err_flag |= 0x20;
                                err_count++;
                                PRINT_ERR_IEC103("Get GIN error, line %ld: %s",line_num,line_buf);
                            }
                            else if (gin>0)
                            {
                                if (dp->gs_data_attr[gin].used==0)
                                {
                                    dp->gs_data_attr[gin].used = 1;
                                    dp->gs_data_attr[gin].cfg = 1;
                                    if ( (comm_xml_str_array[i].type == GSDT_ENABLE_BI)
                                      || (comm_xml_str_array[i].type == GSDT_BINARY))
                                    {
                                        if (parsed_index != 0xFFFF)
                                        {
                                            dp->gs_data_attr[gin].index = parsed_index; // 索引，便于直接取值
                                        }
                                        else
                                        {
                                            err_flag |= 0x800;
                                            err_count++;
                                            PRINT_ERR_IEC103("cann't get index, line %ld: %s",line_num,line_buf);
                                        }
                                    }
                                    else
                                    {
                                        // 如果是固定组，则local_index=0；如果是子组，则local_index已经赋值
                                        dp->gs_data_attr[gin].index = local_index + di_count; // 索引，便于直接取值
                                    }
                                    
                                    // 如果同一GIN组号跨引用表则报错
                                    if ((dp->gs_group_info[gin&0xFF].used) && (dp->gs_group_info[gin&0xFF].type!=comm_xml_str_array[i].type))
                                    {
                                        err_flag |= 0x80;
                                        err_count++;
                                        PRINT_ERR_IEC103("GIN group num has been used, line %ld: %s",line_num,line_buf);
                                    }
                                    else
                                    {
                                        dp->gs_group_info[gin&0xFF].used = 1;
                                        dp->gs_group_info[gin&0xFF].type = comm_xml_str_array[i].type; // 组类型
                                        dp->gs_group_info[gin&0xFF].cfg = 1;
                                        dp->gs_group_info[gin&0xFF].gin_idx[dp->gs_group_info[gin&0xFF].num++] = (gin>>8)&0xFF;
                                        
                                        if ( (comm_xml_str_array[i].type == GSDT_SETTING)
                                          || (comm_xml_str_array[i].type == GSDT_PARAMETER)
                                          || (comm_xml_str_array[i].type == GSDT_ENABLE_VBI) )
                                        {
                                            dp->gs_group_info[gin&0xFF].group_index = setgrp_num;
                                            
                                            // 每个子组仅能分配一个GIN组号
                                            if ( (dp->p_setting_group_value[child_count] != 0)
                                              && (dp->p_setting_group_value[child_count] != (gin&0xFF)))
                                            {
                                                err_flag |= 0x40000;
                                                err_count++;
                                                PRINT_ERR_IEC103("setting child group[%d] has many GIN group, line %ld: %s",child_count,line_num,line_buf);
                                            }
                                            
                                            // 不能使用已经用过的组号，防止两组软压板组号一样，条目号不一样的情形
                                            for(j=1;j<child_count;j++)
                                            {
                                                if ((gin&0xFF) == dp->p_setting_group_value[j])
                                                {
                                                    err_flag |= 0x40000;
                                                    err_count++;
                                                    PRINT_ERR_IEC103("setting child group[%d] has the same GIN group with child group[%d], line %ld: %s",child_count,j,line_num,line_buf);
                                                    break;
                                                }
                                            }
                                            
                                            dp->p_setting_group_value[child_count] = gin&0xFF;
                                        }
                                        else if (comm_xml_str_array[i].type == GSDT_MEASURE)
                                        {
                                            dp->gs_group_info[gin&0xFF].group_index = child_count;
                                            
                                            // 每个子组仅能分配一个GIN组号
                                            if ( (dp->p_analog_group_value[child_count-1] != 0)
                                              && (dp->p_analog_group_value[child_count-1] != (gin&0xFF)))
                                            {
                                                err_flag |= 0x40000;
                                                err_count++;
                                                PRINT_ERR_IEC103("analog child group[%d] has many GIN group, line %ld: %s",child_count-1,line_num,line_buf);
                                            }
                                            
                                            // 不能使用已经用过的组号，防止两组模拟量组号一样，条目号不一样的情形
                                            for(j=1;j<child_count;j++)
                                            {
                                                if ((gin&0xFF) == dp->p_analog_group_value[j-1])
                                                {
                                                    err_flag |= 0x40000;
                                                    err_count++;
                                                    PRINT_ERR_IEC103("analog child group[%d] has the same GIN group with child group[%d], line %ld: %s",child_count-1,j-1,line_num,line_buf);
                                                    break;
                                                }
                                            }
                                            
                                            dp->p_analog_group_value[child_count-1] = gin&0xFF;
                                        }
                                    }
                                }
                                else // GIN号已经被占用则报错
                                {
                                    err_flag |= 0x40;
                                    err_count++;
                                    PRINT_ERR_IEC103("GIN has been used, line %ld: %s",line_num,line_buf);
                                }
                                di_count++;
                            }
                            // else if (gin==0)
                            
                            // 解析XML文件出错个数超过16个，直接返回-1
                            if (err_count>=XML_PARSE_ERR_NUM_MAX)
                            {
                                fclose(fp);
                                return -1;
                            }
                        }
                        
                        // 校验DI条目个数和装置实际相等---------
                        if (di_count != comm_xml_str_array[i].refer_table_num)
                        {
                            err_flag |= 0x10;
                            err_count++;
                            PRINT_ERR_IEC103("num of item (%d) != comm_xml_str_array[%d].refer_table_num(%d), line %ld: %s",di_count,i,comm_xml_str_array[i].refer_table_num,line_num,line_buf);
                        }
                    }
                    else
                    {
                        err_flag |= 0x08;
                        err_count++;
                        PRINT_ERR_IEC103("item_num(%d) != comm_xml_str_array[%d].refer_table_num(%d), line %ld: %s",item_num,i,comm_xml_str_array[i].refer_table_num,line_num,line_buf);
                    }
                }
                
                // 搜索本组完成，则跳出循环搜索下一组
                break;
            }
            else if (strstr(line_buf,(const char *)(comm_xml_str_array[i].end_str)))
            {
                if (comm_xml_str_array[i].attr == CHILD) // 在解析子组出错时，才会走到这里
                {
                    continue;
                }
                else // 找到组结束关键字，但是没有找到开始关键字，则报错并跳出本组搜索
                {
                    err_flag |= 0x02;
                    err_count++;
                    PRINT_ERR_IEC103("find \"%s\", but not \"%s\", line %ld: %s",comm_xml_str_array[i].end_str,comm_xml_str_array[i].start_str,line_num,line_buf);
                    break;
                }
            }
            else // 未找到组开始关键字，则继续
            {
                if (feof(fp))
                {
                    // 如果是子组，则不再找第二遍（认为其肯定在父组后面），直接报错;
                    // 如果是父组或者无子组的，到文件尾还没找到，则在超级终端告警（一般情况下按照顺序）,
                    //                                从文件开始再找一遍，第二遍还找不到，则出错返回。
                    if ((search_twice==0) && (comm_xml_str_array[i].attr != CHILD))
                    {
                        PRINT_TIP_IEC103("cann't find \"%s\", will search it from begin!",trip_grp_strart_str);
                        
                        if((fseek(fp, 0, SEEK_SET))==0)
                        {
                            line_num = 0;
                            search_twice = 1;
                        }
                        else
                        {
                            PRINT_ERR_IEC103("fseek SEEK_SET is null, line_num = %ld",line_num);
                            fclose(fp);
                            return -1;
                        }
                    }
                    else
                    {
                        err_flag |= 0x04;
                        err_count++;
                        PRINT_ERR_IEC103("can't find \"%s\", line %ld: %s",comm_xml_str_array[i].start_str,line_num,line_buf);
                        break;
                    }
                }
            }
        }
        
        // 解析XML文件出错个数超过16个，直接返回-1
        if (err_count>=XML_PARSE_ERR_NUM_MAX)
        {
            fclose(fp);
            return -1;
        }
    }
    
    fclose(fp);
    
    //  解析XML文件完毕，如有错误则返回-1
    if (err_count)
    {
        return -1;
    }
    
    return 1;
}

// 条目号生成方式特殊，按照p_section_desc_gin_h_value
// 其他参数和formGinArray一样
int formSectionDescGin(IEC103 *dp, int ctrl_num, int refer_table_num, Uint32 start_index, Uint8 *p_ctrl_value ,Uint8 gin_grp_mode, Uint16 *gin_grp, Uint8 type)
{
    Uint32 local_loop_num,local_group_num,local_last_num;
    Uint32 local_index;
    Uint16 gin,lv_gin_grp=1;
    int m,n=0,lv_ctrl_num,ctrl_flg=1;
    
    if (ctrl_num == 0)
    {
        return 0;
    }
    
    if (ctrl_num == refer_table_num)
    {
        ctrl_flg = 0;
    }
    else if (p_ctrl_value == NULL)
    {
        PRINT_ERR_IEC103("p_ctrl_value == NULL, gin_grp= %d, type = %d!",*gin_grp,type);
        return -1;
    }
    
    lv_gin_grp = *gin_grp;
    
    lv_ctrl_num = ctrl_num;
    if (type == GSDT_FAULTINFO) // 故障信息组增加电网故障序号，然后再进行分组
    {
        lv_ctrl_num++;
    }
    
    local_group_num = (lv_ctrl_num+253)/254;
    local_last_num = lv_ctrl_num%254;
    // 最后一组条目为0则认为是254,组条目为0则local_group_num等于0
    if (0 == local_last_num)
    {
        local_last_num = 254;
    }
    
    local_index = 0;
    for(m=0;m<local_group_num;m++)
    {
        if ( m==(local_group_num-1) )
        {
            local_loop_num = local_last_num;
        }
        else
            local_loop_num = 254;
        
        // 选择组号生成方式
        if (gin_grp_mode != 0)
        {
            for(n=0;n<GS_DATA_GROUP_MAX;n++) // 从当前组开始找未使用的组
            {
                if ((lv_gin_grp!=0) && (dp->gs_group_info[lv_gin_grp].used==0))
                {
                    break;
                }
                else
                {
                    if (lv_gin_grp>254)
                    {
                        lv_gin_grp = 1;
                    }
                    else
                    {
                        lv_gin_grp++;
                    }
                }
            }
            
            if (n == GS_DATA_GROUP_MAX)
            {
                PRINT_ERR_IEC103("all gin_grps have been used, type = %d!",type);
                return -1;
            }
        }
        
        n = 0;
        while((n<local_loop_num) && (local_index<refer_table_num))
        {
            if ( (ctrl_flg==0) 
              || (p_ctrl_value[local_index]))
            {
                gin = ((dp->p_section_desc_gin_h_value[local_index]+1)<<8) | (lv_gin_grp);
                dp->gs_data_attr[gin].used = 1;
                dp->gs_data_attr[gin].index = local_index + start_index; // 索引，便于直接取值
                dp->gs_group_info[lv_gin_grp].gin_idx[dp->gs_group_info[lv_gin_grp].num++] = dp->p_section_desc_gin_h_value[local_index] + 1;
                n++;
            }
            local_index++;
        }
        
        dp->gs_group_info[lv_gin_grp].used = 1;
        dp->gs_group_info[lv_gin_grp].type = type; // 组类型
        if( (lv_gin_grp+1)<GS_DATA_GROUP_MAX ) lv_gin_grp++;
    }
    
    *gin_grp = lv_gin_grp;
    
    return n;
}


// 出错返回-1；正常返回最后一组的条目个数（便于故障信息组最后增加“电网故障序号”条目）
// grp_index: 当前通用分类服务组对应的定值组(可能是多个通用分类组对应一个定值组索引)、模拟量组的组索引，其他类型该值为0
// ctrl_num = refer_table_num 时，不使用p_ctrl_value;
// gin_grp_mode=0,表示取*gin_grp值；gin_grp_mode=1,表示从组号1开始取未使用的组号，即未配置的用户信息组；gin_grp_mode=2,表示从组号221开始取未使用的组号，即调试信息组；
int formGinArray(IEC103 *dp, Uint8 grp_index, int ctrl_num, int refer_table_num, Uint32 start_index, Uint8 *p_ctrl_value, Uint8 gin_grp_mode, Uint16 *gin_grp, Uint8 type)
{
    Uint32 local_loop_num,local_group_num,local_last_num;
    Uint32 local_index;
    Uint16 gin,lv_gin_grp;
    int m,n=0,lv_ctrl_num,ctrl_flg=1;
    
    if (ctrl_num == 0)
    {
        return 0;
    }
    
    if (ctrl_num == refer_table_num)
    {
        ctrl_flg = 0;
    }
    else if (p_ctrl_value == NULL)
    {
        PRINT_ERR_IEC103("p_ctrl_value == NULL, gin_grp= %d, type = %d!",*gin_grp,type);
        return -1;
    }
    
    lv_gin_grp = *gin_grp;
    
    lv_ctrl_num = ctrl_num;
    if (type == GSDT_FAULTINFO) // 故障信息组增加电网故障序号，然后再进行分组
    {
        lv_ctrl_num++;
    }
    
    local_group_num = (lv_ctrl_num+253)/254;
    local_last_num = lv_ctrl_num%254;
    // 最后一组条目为0则认为是254,组条目为0则local_group_num等于0
    if (0 == local_last_num)
    {
        local_last_num = 254;
    }
    
    if (type == GSDT_FAULTINFO) // 故障信息的电网故障序号不在此处处理
    {
        local_last_num--;
    }

    local_index = 0;
    for(m=0;m<local_group_num;m++)
    {
        if ( m==(local_group_num-1) )
        {
            local_loop_num = local_last_num;
        }
        else
            local_loop_num = 254;
        
        // 选择组号生成方式
        if (gin_grp_mode != 0)
        {
            for(n=0;n<GS_DATA_GROUP_MAX;n++) // 从当前组开始找未使用的组
            {
                if ((lv_gin_grp!=0) && (dp->gs_group_info[lv_gin_grp].used==0))
                {
                    break;
                }
                else
                {
                    if (lv_gin_grp>254)
                    {
                        lv_gin_grp = 1;
                    }
                    else
                    {
                        lv_gin_grp++;
                    }
                }
            }
            
            if (n == GS_DATA_GROUP_MAX)
            {
                PRINT_ERR_IEC103("all gin_grps have been used, type = %d!",type);
                return -1;
            }
        }
        
        n = 0;
        while((n<local_loop_num) && (local_index<refer_table_num))
        {
            if ( (ctrl_flg==0) 
              || (p_ctrl_value[local_index]))
            {
                gin = ((n+1)<<8) | (lv_gin_grp);
                dp->gs_data_attr[gin].used = 1;
                dp->gs_data_attr[gin].index = local_index + start_index; // 索引，便于直接取值
                dp->gs_group_info[lv_gin_grp].gin_idx[dp->gs_group_info[lv_gin_grp].num++] = n + 1;
                n++;
            }
            local_index++;
        }
        
        dp->gs_group_info[lv_gin_grp].used = 1;
        dp->gs_group_info[lv_gin_grp].type = type; // 组类型
        dp->gs_group_info[lv_gin_grp].group_index = grp_index; // 定值组、模拟量组的组索引
        if( (lv_gin_grp+1)<GS_DATA_GROUP_MAX ) lv_gin_grp++;
    }
    
    *gin_grp = lv_gin_grp;
    
    return n;
}

// 对于按照COMM_INFO_CFG.XML文件配置形成点表，形成没有配置的信息点表
// 没有配置的用户级信息组，从组号1开始取未使用的组号；没有配置的调试级信息组，从组号221开始取未使用的组号；
int formUncfgGin(IEC103 *dp)
{
    Uint32 local_index=0,total_valid_num;
    Uint16 gin_grp,gin_grp_temp;
    int i,m,n,ret_num,grp_flag;
    Uint8 *p_ctrl_value,start_gin;
    
    // 如果有XML文件时定值区号组固定220（老配置下载新程序及XML文件后定值区号组会变）；如果无XML文件，定值区号组仍然顺序形成
    gin_grp = GS_GROUP_SETTING_GROUP;
    // --------------定值区号------------
    for(i=1;i<dp->sys_to_app.p_settinggrps->group_num;i++)
    {
        if(dp->sys_to_app.p_settinggrps->group[i].section_num > 1)
            break;
    }
    // 若有多区定值组才有定值区号组,否则没有该组
    if(i<dp->sys_to_app.p_settinggrps->group_num)
    {
        ret_num = formGinArray(dp, 0, SETTING_GROUP_IDX_NUM, SETTING_GROUP_IDX_NUM, 0, NULL, 1, &gin_grp, GSDT_SETTING_GROUP);
        if (ret_num<0) return -1;
    }
    
    // 其他用户级组号从1开始取未用过的组
    gin_grp = GS_GROUP_START_USER;
    // ----------------装置描述 --------------- // 一般是组号1
    ret_num = formGinArray(dp, 0, EQUIP_DESC_IDX_NUM, EQUIP_DESC_IDX_NUM, 0, NULL, 1, &gin_grp, GSDT_EQUIP_DESC);
    if (ret_num<0) return -1;
    
    //--------------定值------------ // 定值暂时不考虑在XML里配置
    for(m=1;m<dp->sys_to_app.p_settinggrps->group_num;m++)
    {
        n = 0;
        if (m==1)
            local_index = 0;
        else
            local_index += dp->sys_to_app.p_settinggrps->group[m-1].group_item_num;
        for(i=0;i<dp->sys_to_app.p_settinggrps->group[m].group_item_num;i++)
        {
            if(dp->p_setting_ctrl_value[local_index+i]) n++;
        }
        
        if(strstr(dp->sys_to_app.p_settinggrps->group[m].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE])!=NULL)
        {
            continue; // 软压板组已经在XML里配置
        }
        else
        {
            if(strstr(dp->sys_to_app.p_settinggrps->group[m].desc[LANGUAGE_CHINESE],setting_element->desc[LANGUAGE_CHINESE])!=NULL)
            {
                ret_num = formGinArray(dp, m, n, dp->sys_to_app.p_settinggrps->group[m].group_item_num, local_index, dp->p_setting_ctrl_value+local_index, 1, &gin_grp, GSDT_SETTING);
                if (ret_num<0) return -1;
            }
            else
            {
                ret_num = formGinArray(dp, m, n, dp->sys_to_app.p_settinggrps->group[m].group_item_num, local_index, dp->p_setting_ctrl_value+local_index, 1, &gin_grp, GSDT_PARAMETER);
                if (ret_num<0) return -1;
            }
        }
    }
    
    // ---------------------打印分页 (浙江103)-----------------
    if(dp->wave_pulse_refer_table->num && dp->wave_title_refer_table->num)
    {
        ret_num = formGinArray(dp, 0, dp->wave_title_refer_table->num, dp->wave_title_refer_table->num, 0, NULL, 1, &gin_grp, GSDT_PRINT_PAGE_ZJ);
        if (ret_num<0) return -1;
    }
    
    // --------------出口传动------------
    for(m=0;m<dp->export_title_refer_table->num;m++)
    {
        n = 0;
        if (m==0)
            local_index = 0;
        else
            local_index += dp->p_export_each_group_num_value[m-1];
        for(i=0;i<dp->p_export_each_group_num_value[m];i++)
        {
            if(dp->p_export_ctrl_value[local_index+i]) n++;
        }
        
        ret_num = formGinArray(dp, m+1, n, dp->p_export_each_group_num_value[m], local_index, dp->p_export_ctrl_value+local_index, 1, &gin_grp, GSDT_EXPORT);
        if (ret_num<0) return -1;
    }
    
    // --------------扩展输出功能（开机试验）------------
    n = 0;
    for(i=0;i<EXTENDED_OUTPUT_NUM;i++)
    {
        if(dp->p_extended_output_ctrl_value[i]) n++;
    }
    
    ret_num = formGinArray(dp, 0, n, EXTENDED_OUTPUT_NUM, 0, dp->p_extended_output_ctrl_value, 1, &gin_grp, GSDT_EXTENDED_OUTPUT);
    if (ret_num<0) return -1;
    
    //--------------跳闸矩阵位描述，目前仅支持1组，最多32位------------
    ret_num = formGinArray(dp, 0, dp->matrix_name_refer_table->num, dp->matrix_name_refer_table->num, 0, NULL, 1, &gin_grp, GSDT_MATRIX_DESC);
    if (ret_num<0) return -1;
    
    //--------------断面运行方式和断面方式描述，目前仅各支持1组------------
    if( (dp->section_mode_refer_table->num > 0) && (dp->section_desc_refer_table->num > 0) )
    {
        n = 0;
        for(i=0;i<dp->section_mode_refer_table->num;i++)
        {
            if(dp->p_section_mode_ctrl_value[i]) n++;
        }
        
        ret_num = formGinArray(dp, 0, n, dp->section_mode_refer_table->num, 0, dp->p_section_mode_ctrl_value, 1, &gin_grp, GSDT_SECTION_MODE_GDWK);
        if (ret_num<0) return -1;
        
        // 初始化断面方式描述组的条目号
        for(i=0,n=0,start_gin=0;i<dp->section_mode_refer_table->num;i++)
        {
            if(dp->p_section_mode_ctrl_value[i])
            {
                for(m=0;m<dp->p_section_mode_num_value[i];m++)
                {
                    dp->p_section_desc_gin_h_value[n++] = start_gin + m;
                }
                start_gin += 0x20;
            }
        }
        
        ret_num = formSectionDescGin(dp, dp->section_desc_refer_table->num, dp->section_desc_refer_table->num, 0, NULL, 1, &gin_grp, GSDT_SECTION_DESC_GDWK);
        if (ret_num<0) return -1;
    }
    
    // ---------------  扰动数据 ---------------
    // 由于《变电站通讯层应用规范》指明状态量信息也要放在扰动数据组中,
    // 因而把录波模拟量部分和状态量部分分开
    total_valid_num = dp->wave_inst_user_ctrl_num + dp->wave_inst_debug_ctrl_num;
    if (total_valid_num > 254) total_valid_num = 254;       // 模拟量通道数上限控制
    ret_num = formGinArray(dp, 0, total_valid_num, dp->wave_analog_num, 0, dp->p_wave_analog_ctrl_value, 1, &gin_grp, GSDT_DISTURB_ANA);
    if (ret_num<0) return -1;
    
    // 扰动数据状态量用户部分
    ret_num = formGinArray(dp, 0, dp->wave_bin_user_ctrl_num, dp->wave_bin_user_refer_table->num, 0, dp->p_wave_bin_ctrl_value, 1, &gin_grp, GSDT_DISTURB_BIN);
    if (ret_num<0) return -1;

    // 以下为最大化点表方案确定后的新增内容，处理原则为：按照最大化点表预分配的分布区域固定分配，假如检测有冲突则顺序分配，防止最大化点表方案本身频繁变动（主要考虑工具问题）
    gin_grp_temp = gin_grp;

    //--------------带值报告------------
    if (dp->ewd_ctrl_num > 0)
    {
        p_ctrl_value = (Uint8 *)calloc(dp->ewd_refer_table->num,sizeof(Uint8));
        if(p_ctrl_value==NULL) return -1;

        // 默认0组
        if (dp->gs_group_info[GSDT_FIX_EWD].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_COM))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_0++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_0, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        // 默认1组
        if (dp->gs_group_info[GSDT_FIX_EWD_TRP].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_TRP;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_TRP))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_1++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_1, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        // 默认2组
        if (dp->gs_group_info[GSDT_FIX_EWD_ALM].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_ALM;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_ALM))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_2++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_2, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        // 默认3组
        if (dp->gs_group_info[GSDT_FIX_EWD_CHG].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_CHG;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_CHG))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_3++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_3, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        free(p_ctrl_value);
        p_ctrl_value = NULL;
    }

    //--------------带值报告关联数据------------
    if (dp->ewd_data_ctrl_num > 0)
    {
        if (dp->gs_group_info[GSDT_FIX_EWD_DATA].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_DATA;//强制分配
        }
        ret_num = formGinArray(dp, 0, dp->ewd_data_ctrl_num, dp->ewd_data_refer_table->num, 0, dp->p_ewd_data_ctrl_value, 3, &gin_grp, GSDT_EWD_DATA);
        if (ret_num<0) return -1;
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }
    }
    
    //--------------档位信息------------
    if (dp->telestep_valid_num)
    {
        if (dp->gs_group_info[GSDT_FIX_TELESTEP].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_TELESTEP;//强制分配
        }
        ret_num = formGinArray(dp, 0, dp->telestep_valid_num, dp->telestep_refer_table->num, 0, dp->p_telestep_ctrl_value, 3, &gin_grp, GSDT_TELESTEP);
        if (ret_num<0) return -1;
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }
    }
    
    // !!! 以下数据内容仅上送UAPC_DBG客户端 !!! 
    gin_grp = GS_GROUP_START_DBG;
    // 扰动数据状态量调试级部分
    ret_num = formGinArray(dp, 0, dp->wave_bin_debug_ctrl_num, dp->wave_bin_debug_refer_table->num, dp->wave_bin_user_refer_table->num, dp->p_wave_bin_ctrl_value+dp->wave_bin_user_refer_table->num, 2, &gin_grp, GSDT_DISTURB_BIN_DBG);
    if (ret_num<0) return -1;
    
    // ---------------  运行报告 ---------------
    ret_num = formGinArray(dp, 0, dp->run_refer_table->num, dp->run_refer_table->num, 0, NULL, 2, &gin_grp, GSDT_DEVICE_LOGS);
    if (ret_num<0) return -1;
    
    // --------------通用引用表------------
    for(m=0;m<dp->common_title_refer_table->num;m++)
    {
        n = 0;
        if (m==0)
            local_index = 0;
        else
            local_index += dp->p_common_each_group_num_value[m-1];
        for(i=0;i<dp->p_common_each_group_num_value[m];i++)
        {
            if(dp->p_common_ctrl_value[local_index+i]) n++;
        }
        
        ret_num = formGinArray(dp, m+1, n, dp->p_common_each_group_num_value[m], local_index, dp->p_common_ctrl_value+local_index, 2, &gin_grp, GSDT_COMMON_APP);
        if (ret_num<0) return -1;
    }
    
    // ---------------  调试接口信息 ---------------
    ret_num = formGinArray(dp, 0, DBG_VER_IDX_NUM, DBG_VER_IDX_NUM, 0, NULL, 2, &gin_grp, GSDT_DBG_VER);
    if (ret_num<0) return -1;
    
    return 0;
}

// 老程序需要转换成接口和新程序一样：给dp->gs_data_attr和dp->gs_group_info_1赋值
// 用户级信息组，从组号1开始取未使用的组号，保持和老程序点表兼容；调试级信息组，从组号221开始取未使用的组号，不再和老程序兼容；
int formOldGin(IEC103 *dp)
{
    Uint32 local_index=0,total_valid_num;
    Uint16 gin,gin_grp,gin_grp_old,gin_grp_temp;
    int i,m,n,ret_num,grp_flag;
    Uint8 *p_ctrl_value,start_gin;
    
    gin_grp = GS_GROUP_START_USER; // 组号从1开始
    // ----------------装置描述 ---------------
    ret_num = formGinArray(dp, 0, EQUIP_DESC_IDX_NUM, EQUIP_DESC_IDX_NUM, 0, NULL, 0, &gin_grp, GSDT_EQUIP_DESC);
    if (ret_num<0) return -1;
    
    // ---------------  动作元件 ---------------
    ret_num = formGinArray(dp, 0, dp->trip_ctrl_num, dp->trip_refer_table->num, 0, dp->p_trip_ctrl_value, 0, &gin_grp, GSDT_TRIP);
    if (ret_num<0) return -1;
    
    // ---------------  浙江规约保护事件 ---------------
    if(ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) // 华东规约没有该组
    {
        ret_num = formGinArray(dp, 0, dp->trip_ctrl_num, dp->trip_refer_table->num, 0, dp->p_trip_ctrl_value, 0, &gin_grp, GSDT_TRIP_ZJ);
        if (ret_num<0) return -1;
    }
    
    // ---------------  装置自检 ---------------
    ret_num = formGinArray(dp, 0, dp->selfsuperv_ctrl_num, dp->selfsuperv_refer_table->num, 0, dp->p_selfsuperv_ctrl_value, 0, &gin_grp, GSDT_SELFSUPERV);
    if (ret_num<0) return -1;
    
    // ---------------  硬压板 ---------------
    p_ctrl_value = (Uint8 *)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
    if(p_ctrl_value==NULL) return -1;
    
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if ((dp->p_binchg_ctrl_value[i]) && (dp->p_binchg_bi_ctrl_value[i])) p_ctrl_value[i] = 1;
        else p_ctrl_value[i] = 0;
    }
    
    ret_num = formGinArray(dp, 0, dp->binchg_bi_ctrl_num, dp->binchg_refer_table->num, 0, p_ctrl_value, 0, &gin_grp, GSDT_ENABLE_BI);
    if (ret_num<0)
    {
        free(p_ctrl_value);
        return -1;
    }
    
    // ---------------  其他遥信 ---------------
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if ((dp->p_binchg_ctrl_value[i]) && (dp->p_binchg_bi_ctrl_value[i]==0)) p_ctrl_value[i] = 1;
        else p_ctrl_value[i] = 0;
    }
    
    ret_num = formGinArray(dp, 0, (dp->binchg_ctrl_num-dp->binchg_bi_ctrl_num), dp->binchg_refer_table->num, 0, p_ctrl_value, 0, &gin_grp, GSDT_BINARY);
    if (ret_num<0)
    {
        free(p_ctrl_value);
        return -1;
    }
    
    free(p_ctrl_value);
    p_ctrl_value = NULL;
    
    // ---------------  浙江规约启动变位 ---------------
    if(ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) // 华东规约没有该组
    {
        ret_num = formGinArray(dp, 0, dp->binchg_ctrl_num, dp->binchg_refer_table->num, 0, dp->p_binchg_ctrl_value, 0, &gin_grp, GSDT_PICKUP_CHG_ZJ);
        if (ret_num<0) return -1;
    }
    
    // --------------遥测------------
    ret_num = formGinArray(dp, 0, dp->telemeter_valid_num, dp->telemeter_refer_table->num, 0, dp->p_telemeter_ctrl_value, 0, &gin_grp, GSDT_TELEMETER);
    if (ret_num<0) return -1;
    
    // --------------遥控------------
    ret_num = formGinArray(dp, 0, dp->telectrl_ctrl_num, dp->telectrl_refer_table->num, 0, dp->p_telectrl_ctrl_value, 0, &gin_grp, GSDT_TELECTRL);
    if (ret_num<0) return -1;
    
    // --------------遥调------------
    ret_num = formGinArray(dp, 0, dp->teleregulate_ctrl_num, dp->teleregulate_refer_table->num, 0, dp->p_teleregulate_ctrl_value, 0, &gin_grp, GSDT_TELEREGULATE);
    if (ret_num<0) return -1;
    
    // --------------遥脉------------
    ret_num = formGinArray(dp, 0, dp->telepulse_valid_num, dp->telepulse_refer_table->num, 0, dp->p_telepulse_ctrl_value, 0, &gin_grp, GSDT_TELEPLUSE);
    if (ret_num<0) return -1;
    
    // --------------接地试跳------------
    ret_num = formGinArray(dp, 0, dp->test_op_zpg_ctrl_num, dp->test_op_zpg_refer_table->num, 0, dp->p_test_op_zpg_ctrl_value, 0, &gin_grp, GSDT_TEST_OP);
    if (ret_num<0) return -1;
    
    // --------------接地选线数据------------
    ret_num = formGinArray(dp, 0, dp->test_zpg_ctrl_num, dp->test_zpg_refer_table->num, 0, dp->p_test_zpg_ctrl_value, 0, &gin_grp, GSDT_TEST_ZPG);
    if (ret_num<0) return -1;
    
    //--------------定值------------
    for(m=1;m<dp->sys_to_app.p_settinggrps->group_num;m++)
    {
        n = 0;
        if (m==1)
            local_index = 0;
        else
            local_index += dp->sys_to_app.p_settinggrps->group[m-1].group_item_num;
        for(i=0;i<dp->sys_to_app.p_settinggrps->group[m].group_item_num;i++)
        {
            if(dp->p_setting_ctrl_value[local_index+i]) n++;
        }
        
        if(strstr(dp->sys_to_app.p_settinggrps->group[m].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE])!=NULL)
        {
            ret_num = formGinArray(dp, m, n, dp->sys_to_app.p_settinggrps->group[m].group_item_num, local_index, dp->p_setting_ctrl_value+local_index, 0, &gin_grp, GSDT_ENABLE_VBI);
            if (ret_num<0) return -1;
        }
        else
        {
            if(strstr(dp->sys_to_app.p_settinggrps->group[m].desc[LANGUAGE_CHINESE],setting_element->desc[LANGUAGE_CHINESE])!=NULL)
            {
                ret_num = formGinArray(dp, m, n, dp->sys_to_app.p_settinggrps->group[m].group_item_num, local_index, dp->p_setting_ctrl_value+local_index, 0, &gin_grp, GSDT_SETTING);
                if (ret_num<0) return -1;
            }
            else
            {
                ret_num = formGinArray(dp, m, n, dp->sys_to_app.p_settinggrps->group[m].group_item_num, local_index, dp->p_setting_ctrl_value+local_index, 0, &gin_grp, GSDT_PARAMETER);
                if (ret_num<0) return -1;
            }
        }
    }
    
    // --------------定值区号------------
    for(i=1;i<dp->sys_to_app.p_settinggrps->group_num;i++)
    {
        if(dp->sys_to_app.p_settinggrps->group[i].section_num > 1)
            break;
    }
    // 若有多区定值组才有定值区号组,否则没有该组
    if(i<dp->sys_to_app.p_settinggrps->group_num)
    {
        ret_num = formGinArray(dp, 0, SETTING_GROUP_IDX_NUM, SETTING_GROUP_IDX_NUM, 0, NULL, 0, &gin_grp, GSDT_SETTING_GROUP);
        if (ret_num<0) return -1;
    }
    
    //--------------模拟量------------
    for(m=0;m<dp->analog_title_refer_table->num;m++)
    {
        n = 0;
        if (m==0)
            local_index = 0;
        else
            local_index += dp->p_analog_each_group_num_value[m-1];
        for(i=0;i<dp->p_analog_each_group_num_value[m];i++)
        {
            if(dp->p_analog_ctrl_value[local_index+i]) n++;
        }
        
        ret_num = formGinArray(dp, m+1, n, dp->p_analog_each_group_num_value[m], local_index, dp->p_analog_ctrl_value+local_index, 0, &gin_grp, GSDT_MEASURE);
        if (ret_num<0) return -1;
    }
    
    // ---------------  故障信息（至少包含“电网故障序号”条目） ---------------
    gin_grp_old = gin_grp;
    ret_num = formGinArray(dp, 0, dp->fault_info_ctrl_num, dp->fault_info_refer_table->num, 0, dp->p_fault_info_ctrl_value, 0, &gin_grp, GSDT_FAULTINFO);
    if (ret_num<0) return -1;
    
    if (gin_grp_old == gin_grp)
    {
        dp->gs_group_info[gin_grp].used = 1;
        dp->gs_group_info[gin_grp].type = GSDT_FAULTINFO; // 组类型
        gin_grp++;
    }
    gin = ((ret_num+1)<<8) | (gin_grp-1);
    dp->gs_data_attr[gin].used = 1;
    dp->gs_data_attr[gin].index = dp->fault_info_refer_table->num; // “电网故障序号”条目特殊索引
    dp->gs_group_info[gin_grp-1].gin_idx[dp->gs_group_info[gin_grp-1].num++] = ret_num + 1;
    
    // ---------------------打印分页 (浙江103)-----------------
    if(dp->wave_pulse_refer_table->num && dp->wave_title_refer_table->num)
    {
        ret_num = formGinArray(dp, 0, dp->wave_title_refer_table->num, dp->wave_title_refer_table->num, 0, NULL, 0, &gin_grp, GSDT_PRINT_PAGE_ZJ);
        if (ret_num<0) return -1;
    }
    
    // --------------出口传动------------
    for(m=0;m<dp->export_title_refer_table->num;m++)
    {
        n = 0;
        if (m==0)
            local_index = 0;
        else
            local_index += dp->p_export_each_group_num_value[m-1];
        for(i=0;i<dp->p_export_each_group_num_value[m];i++)
        {
            if(dp->p_export_ctrl_value[local_index+i]) n++;
        }
        
        ret_num = formGinArray(dp, m+1, n, dp->p_export_each_group_num_value[m], local_index, dp->p_export_ctrl_value+local_index, 0, &gin_grp, GSDT_EXPORT);
        if (ret_num<0) return -1;
    }
    
    // --------------扩展输出功能（开机试验）------------
    n = 0;
    for(i=0;i<EXTENDED_OUTPUT_NUM;i++)
    {
        if(dp->p_extended_output_ctrl_value[i]) n++;
    }
    
    ret_num = formGinArray(dp, 0, n, EXTENDED_OUTPUT_NUM, 0, dp->p_extended_output_ctrl_value, 0, &gin_grp, GSDT_EXTENDED_OUTPUT);
    if (ret_num<0) return -1;
    
    //--------------跳闸矩阵位描述，目前仅支持1组，最多32位------------
    ret_num = formGinArray(dp, 0, dp->matrix_name_refer_table->num, dp->matrix_name_refer_table->num, 0, NULL, 0, &gin_grp, GSDT_MATRIX_DESC);
    if (ret_num<0) return -1;
    
    //--------------断面运行方式和断面方式描述，目前仅各支持1组------------
    if( (dp->section_mode_refer_table->num > 0) && (dp->section_desc_refer_table->num > 0) )
    {
        n = 0;
        for(i=0;i<dp->section_mode_refer_table->num;i++)
        {
            if(dp->p_section_mode_ctrl_value[i]) n++;
        }
        
        ret_num = formGinArray(dp, 0, n, dp->section_mode_refer_table->num, 0, dp->p_section_mode_ctrl_value, 0, &gin_grp, GSDT_SECTION_MODE_GDWK);
        if (ret_num<0) return -1;
        
        // 初始化断面方式描述组的条目号
        for(i=0,n=0,start_gin=0;i<dp->section_mode_refer_table->num;i++)
        {
            if(dp->p_section_mode_ctrl_value[i])
            {
                for(m=0;m<dp->p_section_mode_num_value[i];m++)
                {
                    dp->p_section_desc_gin_h_value[n++] = start_gin + m;
                }
                start_gin += 0x20;
            }
        }
        
        ret_num = formSectionDescGin(dp, dp->section_desc_refer_table->num, dp->section_desc_refer_table->num, 0, NULL, 0, &gin_grp, GSDT_SECTION_DESC_GDWK);
        if (ret_num<0) return -1;
    }
    
    // ---------------  扰动数据 ---------------
    // 由于《变电站通讯层应用规范》指明状态量信息也要放在扰动数据组中,
    // 因而把录波模拟量部分和状态量部分分开
    total_valid_num = dp->wave_inst_user_ctrl_num + dp->wave_inst_debug_ctrl_num;
    if (total_valid_num > 254) total_valid_num = 254;       // 模拟量通道数上限控制
    ret_num = formGinArray(dp, 0, total_valid_num, dp->wave_analog_num, 0, dp->p_wave_analog_ctrl_value, 0, &gin_grp, GSDT_DISTURB_ANA);
    if (ret_num<0) return -1;
    
    // 扰动数据状态量用户部分
    ret_num = formGinArray(dp, 0, dp->wave_bin_user_ctrl_num, dp->wave_bin_user_refer_table->num, 0, dp->p_wave_bin_ctrl_value, 0, &gin_grp, GSDT_DISTURB_BIN);
    if (ret_num<0) return -1;
    
    // 以下为最大化点表方案确定后的新增内容，处理原则为：按照最大化点表预分配的分布区域固定分配，假如检测有冲突则顺序分配，防止最大化点表方案本身频繁变动（主要考虑工具问题）
    gin_grp_temp = gin_grp;

    //--------------带值报告------------
    if (dp->ewd_ctrl_num > 0)
    {
        p_ctrl_value = (Uint8 *)calloc(dp->ewd_refer_table->num,sizeof(Uint8));
        if(p_ctrl_value==NULL) return -1;

        // 默认0组
        if (dp->gs_group_info[GSDT_FIX_EWD].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_COM))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_0++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_0, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        // 默认1组
        if (dp->gs_group_info[GSDT_FIX_EWD_TRP].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_TRP;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_TRP))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_1++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_1, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        // 默认2组
        if (dp->gs_group_info[GSDT_FIX_EWD_ALM].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_ALM;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_ALM))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_2++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_2, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        // 默认3组
        if (dp->gs_group_info[GSDT_FIX_EWD_CHG].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_CHG;//强制分配
        }
        for(i=0;i<dp->ewd_refer_table->num;i++)
        {
            if ((dp->p_ewd_ctrl_value[i]) && (dp->p_ewd_type_value[i] == EWD_TYPE_CHG))
            {
                p_ctrl_value[i] = 1;
                dp->ewd_ctrl_num_3++;
            }
            else 
            {
                p_ctrl_value[i] = 0;
            }
        }
        ret_num = formGinArray(dp, 0, dp->ewd_ctrl_num_3, dp->ewd_refer_table->num, 0, p_ctrl_value, 3, &gin_grp, GSDT_EVENT_WITH_DATA);
        if (ret_num<0)
        {
            free(p_ctrl_value);
            return -1;
        }
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }

        free(p_ctrl_value);
        p_ctrl_value = NULL;
    }

    //--------------带值报告关联数据------------
    if (dp->ewd_data_ctrl_num > 0)
    {
        if (dp->gs_group_info[GSDT_FIX_EWD_DATA].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_EWD_DATA;//强制分配
        }
        ret_num = formGinArray(dp, 0, dp->ewd_data_ctrl_num, dp->ewd_data_refer_table->num, 0, dp->p_ewd_data_ctrl_value, 3, &gin_grp, GSDT_EWD_DATA);
        if (ret_num<0) return -1;
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }
    }

    //--------------档位信息------------
    if (dp->telestep_valid_num)
    {
        if (dp->gs_group_info[GSDT_FIX_TELESTEP].used)
        {
            grp_flag = 0;//顺序分配
            gin_grp = gin_grp_temp;
        } 
        else
        {
            grp_flag = 1;
            gin_grp = GSDT_FIX_TELESTEP;//强制分配
        }
        ret_num = formGinArray(dp, 0, dp->telestep_valid_num, dp->telestep_refer_table->num, 0, dp->p_telestep_ctrl_value, 3, &gin_grp, GSDT_TELESTEP);
        if (ret_num<0) return -1;
        if (grp_flag == 0)
        {
            gin_grp_temp = gin_grp;
        }
    }
    
    // !!! 以下数据内容仅上送UAPC_DBG客户端 !!! 
    gin_grp = GS_GROUP_START_DBG;
    // 扰动数据状态量调试部分
    ret_num = formGinArray(dp, 0, dp->wave_bin_debug_ctrl_num, dp->wave_bin_debug_refer_table->num, dp->wave_bin_user_refer_table->num, dp->p_wave_bin_ctrl_value+dp->wave_bin_user_refer_table->num, 2, &gin_grp, GSDT_DISTURB_BIN_DBG);
    if (ret_num<0) return -1;
    
    // ---------------  运行报告 ---------------
    ret_num = formGinArray(dp, 0, dp->run_refer_table->num, dp->run_refer_table->num, 0, NULL, 2, &gin_grp, GSDT_DEVICE_LOGS);
    if (ret_num<0) return -1;
    
    // --------------通用引用表------------
    for(m=0;m<dp->common_title_refer_table->num;m++)
    {
        n = 0;
        if (m==0)
            local_index = 0;
        else
            local_index += dp->p_common_each_group_num_value[m-1];
        for(i=0;i<dp->p_common_each_group_num_value[m];i++)
        {
            if(dp->p_common_ctrl_value[local_index+i]) n++;
        }
        
        ret_num = formGinArray(dp, m+1, n, dp->p_common_each_group_num_value[m], local_index, dp->p_common_ctrl_value+local_index, 2, &gin_grp, GSDT_COMMON_APP);
        if (ret_num<0) return -1;
    }
    
    // ---------------  调试接口信息 ---------------
    ret_num = formGinArray(dp, 0, DBG_VER_IDX_NUM, DBG_VER_IDX_NUM, 0, NULL, 2, &gin_grp, GSDT_DBG_VER);
    if (ret_num<0) return -1;
    
    return 0;
}

//--------------------------------------------------------------------------------
//   Function: getListSettingRangeValue
//      Input: 
//     Output: 
//     Return: 
//Description: 计算列表型定值有效值域对应的列表项个数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
int getListSettingRangeValue(int16 min_val, int16 max_val, int16 list_num)
{
    int16 lv_min,lv_max,lv_uplim,lv_ret;
    
    lv_uplim = list_num > 0 ? (list_num - 1) : 0;
    
    if(min_val < 0)
    {
        lv_min = 0;
    }
    else if(min_val > lv_uplim)
    {
        lv_min = lv_uplim;
    }
    else
    {
        lv_min = min_val;
    }

    if(max_val < 0)
    {
        lv_max = 0;
    }
    else if(max_val > lv_uplim)
    {
        lv_max = lv_uplim;
    }
    else
    {
        lv_max = max_val;
    }
    
    lv_ret = lv_max > lv_min ? (lv_max - lv_min + 1) : 1;
    
    return lv_ret;    
}

//--------------------------------------------------------------------------------
//   Function: replaceDescMacro
//      Input: 
//     Output: 
//     Return: 
//Description: 遥测组标题支持宏参数
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//--------------------------------------------------------------------------------
void replaceDescMacro(IEC103 *dp,char *desc_expression)
{
	int i,local_index,find_flag=0;
	SETTING *p_setting;
	char *p,*start,*end,desc[100],expression[100];
	
	desc[0]='\0';
	p=expression;
	strcpy(p,desc_expression);
	
	while(p != NULL)
	{
		start=strchr(p,'@');
		if(start == NULL) break;
		
		end=strchr(start+1,'@');
		if(end == NULL) break;
		
		*start++='\0';
		*end++='\0';
		find_flag=1;
		
		p_setting=getSettingInfoByName(start);
		if(p_setting == NULL) break;
		
		if(p != NULL) strcat(desc,p);
		p=end;
		
		local_index=p_setting->inf;
		for(i=1;i<p_setting->grp;i++)
            local_index += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        strcat(desc,(char *)(dp->p_set_buf[local_index]));
	}
	if(find_flag && (p != NULL)) strcat(desc,p);
	if(desc[0] != '\0') strcpy(desc_expression,desc);
}

//--------------------------------------------------------------------------------
//   Function: makeGsData
//      Input: 
//     Output: 
//     Return: 
//Description: 此函数限制：定值 及当前状态 每组个数均不能超过254
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//  YanDengxue      2010-06-06 23:00    增加远方修改定值、远方控制压板、远方切区控制字
//                                      初始化其组号条目号等
//  YanDengxue      2010-06-11 20:00    修正出口传动标题组使用的错误
//  YanDengxue      2010-06-11 20:00    config中通过引用表配置的描述增加第三种语言
//                                      通过getLCDConfigDesc用英文匹配到translate.txe中找
//  YanDengxue      2010-08-09 21:30    将float型数据转换成Uint32指针指向的数据后处理103的最大最小值
//                                      以消除字节序对程序的影响
//  YanDengxue      2010-12-07 10:00    修正条目为254整数倍时最后一组条目为0的问题
//  LiDewen         2011-02-22 22:00    增加记录软压板组以遥控软压板，只要包含“软压板”关键字都为软压板组，最大不能超过8组
//  LiDewen         2011-04-14 16:00    增加华东网络103规约相关内容。华东规约和浙江103链路层一样。
//                                      动作、自检、变位组标题名字分别为“动作元件事件状态量”、“装置自检告警状态量”、“遥信开入状态量”；
//                                      通用分类总召唤和通用通用分类读实际值时和浙江103规约一样都是911；
//                                      突发主动上送时类型为203、204；不形成浙江103的“保护事件”和“启动变位”等；
//                                      华东故障信息组标题改为“故障信息故障量”，浙江为“故障信息故障参数”，两者上送数据类型一样。
//--------------------------------------------------------------------------------
//  LiDewen         2013-05-07 14:15    根据COMM_INFO_CFG.XML文件来生成GIN点表。
//                                      如果没有XML文件，则仍然按照以前老程序规则顺序形成GIN点表，同时形成COMM_INFO_ACT.XML文件模板给工具以后生成COMM_INFO_CFG.XML文件使用；
//                                      如果存在XML文件，但是内容或点号无效，则输出告警，同时按照以前老程序规则顺序形成GIN点表:
//                                      如果存在XML文件，内容及点号有效，则按照该文件形成点表，规则如下:
//                                      (1)识别组关键字，对应引用表，校核总数相等、无跨引用表组号、无重复GIN号。有错误则超级终端报错，输出告警；
//                                      (2)对于"装置描述"、“定值区号”、用户级“扰动数据”等XML文件不存在的用户组，则从组号1开始按照未使用的组号顺序生成。
//                                      (3)对于调试级“扰动数据”等XML文件不存在的调试组，则固定从组号221开始按照未使用的组号顺序生成。
//                                      (4)定值区号组一般固定组号为220
//--------------------------------------------------------------------------------
int makeGsData(IEC103 *dp)
{
    Uint32 k_start,k,local_and_value;
    DESCRIPTION *p_signal_desc;
    float step_value,local_float_value;
    int i,j,m,n,local_int_value,str8_size,bit_str_flag,list_flag,find_flag,count_temp=0;
    Uint16 local_gin,gin_grp;
    char *p_desc,*p_value,local_buf[64],tmp_buf[64],mm=0,nn=0,*p_char,*p_char_end,local_gin_valid;
    char chs_buf[64],eng_buf[64],uart_buf[64],name[NAME_STRING_LEN];
    char *local_desc_str;
    LIST_ITEM *p_list_item=NULL;
    Uint32 const *lv_p_data;
    char *p_char_value;
    double *p_local_double_value;
    Uint8 gin_idx;
    char *trip_state_str = "事件状态量";
    char *protect_trip_str = "保护事件";
    char *pickup_chg_str = "启动变位"; //GSDT_TRIP
    char *binary_state_str = "开入状态量"; //GSDT_TRIP_ZJ
    char *bi_gdwk_str = "开入信号";
    char *fault_parameter_str = "故障参数";// 浙江103用
    char *fault_parameter_hd_str = "故障量";// 华东103用
    char *analog_str = "模拟量";
    char *supervison_str = "告警状态量";
    char *fault_parameter_gdwk_str = "动作信息";    // 广东稳控103用
    char *measure_gdwk_str = "电气量";              // 广东稳控103用
    char *selfsuperv_gdwk_str = "异常告警";         // 广东稳控103用
    char *common_chs_str = "_调试级变量";
    char *common_eng_str = "_debugVar";
    SETTING const *lv_p_setting;
    char  lv_char_buffer[NAME_STRING_LEN];
    Uint32 lv_remote_modify_set_index=0;
    Uint32 lv_remote_control_vlink_index=0;
    Uint32 lv_remote_control_setno_index=0;
    Uint32 lv_setting_setno_index=0;
    int list_min_int,list_max_int;
    float list_min_float,list_max_float;
    Uint8 ewd_type_flag=0;
    
    // 在new之后,init之前,由于dp->langugae_type参数languageTypeChangedProcess会被调用,但描述等信息只有在init之后才能获得
    if(dp->init_start==0) return 0;
    
    if (dp->gin_from_file == 1) // 按照配置文件形成点表时，补充没有配置的点号
    {
        for(i=0;i<GS_DATA_GROUP_MAX;i++)
        {
            if (dp->gs_group_info[i].cfg == 0)
            {
                memset(&(dp->gs_group_info[i]),0,sizeof(GS_GROUP_STR)); // 把未配置的信息组结构体清0
            }
        }
        for(i=0;i<GIN_NUM_MAX;i++)
        {
            if (dp->gs_data_attr[i].cfg == 0)
            {
                memset(&(dp->gs_data_attr[i]),0,sizeof(GS_ATTR_STR)); // 把未配置的信息结构体清0
            }
        }
        
        if (formUncfgGin(dp)<0)
        {
            PRINT_ERR_IEC103("formUncfgGin failed");
            return -1;
        }
    }
    else // 如果无COMM_INFO_CFG.XML文件或者该文件内容无效，则按照原来的方式顺序形成点表
    {
        memset(dp->gs_group_info,0,sizeof(GS_GROUP_STR)*GS_DATA_GROUP_MAX); // 把未配置的信息组结构体清0
        memset(dp->gs_data_attr,0,sizeof(GS_ATTR_STR)*GIN_NUM_MAX); // 把未配置的信息结构体清0
        
        if (formOldGin(dp)<0)
        {
            PRINT_ERR_IEC103("formOldGin failed");
            return -1;
        }
    }
    
    memset(dp->gs_data_103,0,sizeof(GS_DATA_STR)*GS_DATA_SIZE_MAX);
    
    dp->history_report_gin = 0xffff;
    
    // 远方修改定值所在的索引
    snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.Iec103.remote_modify_set", mcpu_address);
    lv_p_setting = getSettingInfoByName(lv_char_buffer);
    if ((lv_p_setting != NULL) && (lv_p_setting->grp != 0))
    {
        for(i=1;i<lv_p_setting->grp;i++)
        {
            lv_remote_modify_set_index += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        }
        lv_remote_modify_set_index += lv_p_setting->inf;
    }
    else
    {
        lv_remote_modify_set_index = 0xffffffff;
    }
    
    // 远方控制压板所在的索引
    snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.Iec103.remote_control_goose", mcpu_address);
    lv_p_setting = getSettingInfoByName(lv_char_buffer);
    if ((lv_p_setting != NULL) && (lv_p_setting->grp != 0))
    {
        for(i=1;i<lv_p_setting->grp;i++)
        {
            lv_remote_control_vlink_index += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        }
        lv_remote_control_vlink_index += lv_p_setting->inf;
    }
    else
    {
        lv_remote_control_vlink_index = 0xffffffff;
    }

    // 远方控制定值区所在的索引
    snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.Iec103.remote_control_setno", mcpu_address);
    lv_p_setting = getSettingInfoByName(lv_char_buffer);
    if ((lv_p_setting != NULL) && (lv_p_setting->grp != 0))
    {
        for(i=1;i<lv_p_setting->grp;i++)
        {
            lv_remote_control_setno_index += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        }
        lv_remote_control_setno_index += lv_p_setting->inf;
    }
    else
    {
        lv_remote_control_setno_index = 0xffffffff;
    }

    // 远方控制定值区所在的索引
    snprintf(lv_char_buffer, NAME_STRING_LEN, "B%02d.MACRO_SECTION", mcpu_address);
    lv_p_setting = getSettingInfoByName(lv_char_buffer);
    if ((lv_p_setting != NULL) && (lv_p_setting->grp != 0))
    {
        for(i=1;i<lv_p_setting->grp;i++)
        {
            lv_setting_setno_index += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
        }
        lv_setting_setno_index += lv_p_setting->inf;
    }
    else
    {
        lv_setting_setno_index = 0xffffffff;
    }

    // 远方修改定值、远方控制压板、远方控制定值区组号条目号初始化为-1
    dp->remote_modify_set_gin    = 0xffff;
    dp->remote_control_vlink_gin = 0xffff;
    dp->remote_control_setno_gin = 0xffff;
    dp->setting_setno_gin        = 0xffff;
    
    // 形成gsdata
    // 按照gin顺序解析
    k = 0;
    k_start = 0;
    for(gin_grp=0;gin_grp<GS_DATA_GROUP_MAX;gin_grp++)
    {
        if (dp->gs_group_info[gin_grp].used == 0) continue;
        
        // 新组开始初始化参数
        k = k_start+2; // 先跳过组标题的实际值和描述
        n = 0;
        
        switch(dp->gs_group_info[gin_grp].type)
        {
            case GSDT_EQUIP_DESC: // 装置描述
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if (dp->gs_data_attr[local_gin].used)
                    {
                        local_gin_valid = 1;
                        if(dp->gs_data_attr[local_gin].index==0)
                        {
                            p_desc = (char*)equip_name->desc[dp->language_type];
                            p_value = dp->sys_to_app.p_devicedesc->device_name[dp->language_type];
                        }
                        else if(dp->gs_data_attr[local_gin].index==1)
                        {
                            p_desc = (char*)equip_type->desc[dp->language_type];
                            p_value = dp->sys_to_app.p_devicedesc->device_type;
                        }
                        else if(dp->gs_data_attr[local_gin].index==2)
                        {
                            p_desc = (char*)instance_name->desc[dp->language_type];
                            p_value = dp->sys_to_app.p_devicedesc->instan_name[dp->language_type];
                        }
                        else if(dp->gs_data_attr[local_gin].index==3)
                        {
                            p_desc = (char*)program_version_str->desc[dp->language_type];
                            p_value = dp->sys_to_app.p_devicedesc->main_version;
                        }
                        else if(dp->gs_data_attr[local_gin].index==4)
                        {
                            p_desc = (char*)prog_time->desc[dp->language_type];
                            strcpy(local_buf,dp->sys_to_app.p_devicedesc->date);
                            strcat(local_buf," ");
                            strcat(local_buf,dp->sys_to_app.p_devicedesc->time);
                            p_value = local_buf;
                        }
                        else if(dp->gs_data_attr[local_gin].index==5)
                        {
                            p_desc = (char*)prog_chksum->desc[dp->language_type];
                            p_value = dp->sys_to_app.p_devicedesc->prog_crc;
                        }
                        else if(dp->gs_data_attr[local_gin].index==6)
                        {
                            p_desc = (char*)subq_no_str->desc[dp->language_type];
                            if(dp->sys_to_app.p_devicedesc->manager_no[0]!=0)
                            {
                                p_value = dp->sys_to_app.p_devicedesc->manager_no;
                            }
                            else
                            {
                                local_gin_valid = 0; 
                                p_value = NULL;
                            }
                        }
                        else if(dp->gs_data_attr[local_gin].index==7)
                        {
                            p_desc = (char*)develop_no_str->desc[dp->language_type];
                            if(dp->sys_to_app.p_devicedesc->develop_no[0]!=0)
                            {
                                p_value = dp->sys_to_app.p_devicedesc->develop_no;
                            }
                            else
                            {
                                local_gin_valid = 0; 
                                p_value = NULL;
                            }
                        }
                        else
                        {
                            if (dp->gs_data_attr[local_gin].index>=EQUIP_DESC_IDX_NUM)
                            {
                                PRINT_ERR_IEC103("GSDT_EQUIP_DESC index(%d) >= EQUIP_DESC_IDX_NUM(%d)!",dp->gs_data_attr[local_gin].index,EQUIP_DESC_IDX_NUM);
                                return -1;
                            }
                            
                            local_gin_valid = 0;
                            p_desc = NULL;
                            p_value = NULL;
                        }
                        
                        if(local_gin_valid)
                        {
                            // 实际值
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x01;             
                            dp->gs_data_103[k].type = 0x01;
                            dp->gs_data_103[k].size = strlen(p_value);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_value);
                            k++;
                            
                            // 描述
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x0a;
                            dp->gs_data_103[k].type = 0x01;
                            dp->gs_data_103[k].size = strlen(p_desc);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_desc);
                            k++;
                            
                            n++;
                        }
                    }
                }
                break;
            case GSDT_TRIP: // 动作元件
            case GSDT_TRIP_ZJ: // 浙江规约保护事件
                if (dp->gs_group_info[gin_grp].type == GSDT_TRIP_ZJ) // 非浙江规约不形成GSDT_TRIP_ZJ组
                {
                    if (ethernet_protocol != ETHERNET_PROTOCOL_ZJ_103) break;
                }
                
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_trip_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        if((ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)|| (ethernet_protocol==ETHERNET_PROTOCOL_HD_103))
                        {
                            // 用于主动上送，仅浙江规约主动上送类型，华东规约为GSDT_TRIP
                            if(dp->gs_group_info[gin_grp].type == GSDT_TRIP_ZJ)
                            {
                                dp->gs_data_103[k].type = 0x17;
                                dp->gs_data_103[k].size = sizeof(ZJ_TRIP_DATATYPE23);
                            }
                            // 用于通用分类服务读取，总召唤由程序重新写类型。浙江规约和华东规约类型
                            else
                            {
                                dp->gs_data_103[k].type = 9;
                                dp->gs_data_103[k].size = 1;
                            }
                        }
                        else
                        {
                            if(time_103==1)
                            {
                                dp->gs_data_103[k].type = 204;
                                dp->gs_data_103[k].size = 13;
                            }
                            else
                            {
                                dp->gs_data_103[k].type = 19;
                                dp->gs_data_103[k].size = 10;
                            }
                        }
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 功能类型和信息序号
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x13;
                        dp->gs_data_103[k].type = 0x11;  // 功能类型和信息序号
                        dp->gs_data_103[k].size = 2;
                        dp->gs_data_103[k].num = 0x01;
                        dp->gs_data_103[k].value[0] = dp->p_trip_fun_value[dp->gs_data_attr[local_gin].index];
                        dp->gs_data_103[k].value[1] = dp->p_trip_inf_value[dp->gs_data_attr[local_gin].index];
                        k++;
                        
                        if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)   // 广东稳控103专用
                        {
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0xd9;          // kod=217 动作类型
                            dp->gs_data_103[k].type = 0x03;
                            dp->gs_data_103[k].size = 0x01;
                            dp->gs_data_103[k].num = 0x01;
                            if(dp->p_trip_item_attribute[dp->gs_data_attr[local_gin].index] & 0x04)   // 判断是否为动作出口报文(包含发令)
                            {
                                dp->gs_data_103[k].value[0] = 1;
                            }
                            else
                            {
                                dp->gs_data_103[k].value[0] = 0;
                            }
                            k++;
                        }
                    
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->trip_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("trip_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        if (dp->gs_group_info[gin_grp].type == GSDT_TRIP_ZJ)
                        {
                            dp->p_protect_trip_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        }
                        else
                        {
                            dp->p_trip_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                            
                            if(getSignalName(dp->trip_refer_table->item[dp->gs_data_attr[local_gin].index],name)<0)
                                PRINT_ERR_IEC103("getSignalName of trip_refer_table->item[%d] failed",dp->gs_data_attr[local_gin].index);
                            if( strstr(name,"Iec103.history_wave_report") )
                            {
                                dp->history_report_gin = local_gin;
                            }
                        }
                        n++;
                    }
                }
                break;
            case GSDT_SELFSUPERV: // 装置自检
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_selfsuperv_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        // 通用分类服务读取，浙江103、华东103固定用9；标准一般用18
                        if((ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)|| (ethernet_protocol==ETHERNET_PROTOCOL_HD_103))
                        {
                            dp->gs_data_103[k].type = 9;
                            dp->gs_data_103[k].size = 1;
                        }
                        else if(time_103==1)
                        {
                            dp->gs_data_103[k].type = 203;
                            dp->gs_data_103[k].size = 9;
                        }
                        else
                        {
                            dp->gs_data_103[k].type = 18;
                            dp->gs_data_103[k].size = 6;
                        }
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                                                   
                        // 功能类型和信息序号
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x13;
                        dp->gs_data_103[k].type = 0x11;  // 功能类型和信息序号
                        dp->gs_data_103[k].size = 2;
                        dp->gs_data_103[k].num = 0x01;
                        dp->gs_data_103[k].value[0] = dp->p_selfsuperv_fun_value[dp->gs_data_attr[local_gin].index];
                        dp->gs_data_103[k].value[1] = dp->p_selfsuperv_inf_value[dp->gs_data_attr[local_gin].index];
                        k++;
                        
                        if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)   // 广东稳控103专用
                        {
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0xd8;          // kod=216 具体异常类型
                            dp->gs_data_103[k].type = 0x03;
                            dp->gs_data_103[k].size = 0x01;
                            dp->gs_data_103[k].num = 0x01;
                            dp->gs_data_103[k].value[0] = dp->p_selfsuperv_type_value[dp->gs_data_attr[local_gin].index];
                            k++;
                        }
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->selfsuperv_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("selfsuperv_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_selfsuperv_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_ENABLE_BI: // 硬压板
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ( (dp->gs_data_attr[local_gin].used) 
                      && (dp->p_binchg_ctrl_value[dp->gs_data_attr[local_gin].index])
                      && (dp->p_binchg_bi_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103) )
                        {
                            // 用于通用分类服务读取，总召唤由程序重新写类型
                            dp->gs_data_103[k].type = 9;
                            dp->gs_data_103[k].size = 1;
                        }
                        else
                        {
                            if(time_103==1)
                            {
                                dp->gs_data_103[k].type = 203;
                                dp->gs_data_103[k].size = 9;
                            }
                            else
                            {
                                dp->gs_data_103[k].type = 18;
                                dp->gs_data_103[k].size = 6;
                            }
                        }
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 功能类型和信息序号
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x13;
                        dp->gs_data_103[k].type = 0x11;  // 功能类型和信息序号
                        dp->gs_data_103[k].size = 2;
                        dp->gs_data_103[k].num = 0x01;
                        dp->gs_data_103[k].value[0] = dp->p_binchg_fun_value[dp->gs_data_attr[local_gin].index];
                        dp->gs_data_103[k].value[1] = dp->p_binchg_inf_value[dp->gs_data_attr[local_gin].index];
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->binchg_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("yyb binchg_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_binchg_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_BINARY: // 遥信
            case GSDT_PICKUP_CHG_ZJ: // 浙江规约启动变位
                 if (dp->gs_group_info[gin_grp].type == GSDT_PICKUP_CHG_ZJ) // 非浙江规约不形成GSDT_PICKUP_CHG_ZJ组
                {
                    if (ethernet_protocol != ETHERNET_PROTOCOL_ZJ_103) break;
                }
                
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ( (dp->gs_data_attr[local_gin].used) && (dp->p_binchg_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 非“启动变位”去除硬压板
                        if(  ((dp->gs_group_info[gin_grp].type == GSDT_BINARY) && (dp->p_binchg_bi_ctrl_value[dp->gs_data_attr[local_gin].index]==0))
                          || (dp->gs_group_info[gin_grp].type == GSDT_PICKUP_CHG_ZJ) )
                        {
                            // 实际值
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x01;             
                            if((ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)|| (ethernet_protocol==ETHERNET_PROTOCOL_HD_103))
                            {
                                // 用于主动上送，仅浙江规约主动上送类型，华东规约GSDT_BINARY
                                if(dp->gs_group_info[gin_grp].type == GSDT_PICKUP_CHG_ZJ)
                                {
                                    dp->gs_data_103[k].type = 0x17;
                                    dp->gs_data_103[k].size = sizeof(ZJ_PICKUP_CHG_DATATYPE23);
                                }
                                // 用于通用分类服务读取，总召唤由程序重新写类型
                                else
                                {
                                    dp->gs_data_103[k].type = 9;
                                    dp->gs_data_103[k].size = 1;
                                }
                            }
                            else
                            {
                                if(time_103==1)
                                {
                                    dp->gs_data_103[k].type = 203;
                                    dp->gs_data_103[k].size = 9;
                                }
                                else
                                {
                                    dp->gs_data_103[k].type = 18;
                                    dp->gs_data_103[k].size = 6;
                                }
                            }
                            dp->gs_data_103[k].num = 0x01;
                            k++;
                        
                            // 功能类型和信息序号
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x13;
                            dp->gs_data_103[k].type = 0x11;  // 功能类型和信息序号
                            dp->gs_data_103[k].size = 2;
                            dp->gs_data_103[k].num = 0x01;
                            dp->gs_data_103[k].value[0] = dp->p_binchg_fun_value[dp->gs_data_attr[local_gin].index];
                            dp->gs_data_103[k].value[1] = dp->p_binchg_inf_value[dp->gs_data_attr[local_gin].index];
                            k++;
                                        
                            // 描述
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x0a;
                            dp->gs_data_103[k].type = 0x01;
                            local_desc_str = descDesc(dp->binchg_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                            if(local_desc_str==NULL)
                            {
                                PRINT_ERR_IEC103("yx binchg_description descDesc failed");
                                return -1;
                            }
                            dp->gs_data_103[k].size = strlen(local_desc_str);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,local_desc_str);
                            k++;
                            
                            if (dp->gs_group_info[gin_grp].type == GSDT_PICKUP_CHG_ZJ)
                                dp->p_pickup_binchg_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                            else
                                dp->p_binchg_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                            n++;
                        }
                    }
                }
                break;
            case GSDT_TELEMETER: // 遥测
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_telemeter_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        
                        p_signal_desc = dp->telemeter_description[dp->gs_data_attr[local_gin].index];
                        if(dp->telemeter_format==0)
                        {
                            dp->gs_data_103[k].type = 12;
                            dp->gs_data_103[k].size = 2;
                        }
                        else
                        {
                            dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                            dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        }
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        if( (((p_signal_desc->type == INT8_TYPE) 
                           || (p_signal_desc->type == INT16_TYPE)
                           || (p_signal_desc->type == INT32_TYPE))
                          && strchr(p_signal_desc->format,'f')) 
                         || (p_signal_desc->type == FLOAT_TYPE) )
                        {
                            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                            dp->gs_data_103[k].value[0] = mm;
                            dp->gs_data_103[k].value[1] = nn;
                        }
                        else
                        {
                            dp->gs_data_103[k].value[0] = dp->gs_data_103[k].size;
                            dp->gs_data_103[k].value[1] = 0;
                        }
                        k++;
                        
                        // 量纲
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->telemeter_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("telemeter_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        // 只读
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0d;
                        dp->gs_data_103[k].type = 0;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0;
                        k++;
                        
                        dp->p_telemeter_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_TELECTRL: // 遥控
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_telectrl_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
//                        // 实际值(由于type不定,由后台决定(9或206),因而此时不形成,也不上送通用分类服务读)
//                        dp->gs_data_103[k].gin = local_gin;
//                        dp->gs_data_103[k].kod = 0x01;             
//                        
//                        p_signal_desc = dp->telectrl_description[dp->gs_data_attr[local_gin].index];
//                        if(dp->comm_telectrl_format==0)
//                            dp->gs_data_103[k].type = 9;
//                        else
//                            dp->gs_data_103[k].type = 206;
//                        dp->gs_data_103[k].size = 1;
//                        dp->gs_data_103[k].num = 0x01;
//                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->telectrl_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("telectrl_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_telectrl_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_TELEREGULATE: // 遥调
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_teleregulate_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
//                        // 实际值(由于type不定,由后台决定,因而此时不形成,也不上送通用分类服务读)
//                        dp->gs_data_103[k].gin = local_gin;
//                        dp->gs_data_103[k].kod = 0x01;             
//                        
//                        p_signal_desc = dp->teleregulate_description[dp->gs_data_attr[local_gin].index];
//                        dp->gs_data_103[k].type = 6;
//                        dp->gs_data_103[k].size = 2;
//                        dp->gs_data_103[k].num = 0x01;
//                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->teleregulate_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("teleregulate_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_teleregulate_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_TELEPLUSE: // 遥脉
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_telepulse_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;
                        dp->gs_data_103[k].type = 0xC9;
                        dp->gs_data_103[k].size = 0x05;
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->telepulse_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("telepulse_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_telepulse_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_TEST_OP: // 接地试跳
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_test_op_zpg_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值不形成,只写不可以读实际值
                        //                 // 功能类型和信息序号
                        //                 dp->gs_data_103[k].gin = local_gin;
                        //                 dp->gs_data_103[k].kod = 0x13;
                        //                 dp->gs_data_103[k].type = 0x11;
                        //                 dp->gs_data_103[k].size = 0x02;
                        //                 dp->gs_data_103[k].num = 0x01;
                        //                 dp->gs_data_103[k].value[0] = dp->p_test_op_zpg_fun_value[dp->gs_data_attr[local_gin].index];
                        //                 dp->gs_data_103[k].value[1] = dp->p_test_op_zpg_inf_value[dp->gs_data_attr[local_gin].index];
                        //                 k++;
                        // 只写
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0e;
                        dp->gs_data_103[k].type = 0;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->test_op_zpg_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("test_op_zpg_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_test_op_zpg_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_TEST_ZPG: // 接地选线数据
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_test_zpg_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        p_signal_desc = dp->test_zpg_description[dp->gs_data_attr[local_gin].index];
                        
                        // 实际值
                        if(dp->p_test_zpg_factor[dp->gs_data_attr[local_gin].index]) //状态量没有因子值
                        {
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x01;
                            dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                            dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                            dp->gs_data_103[k].num = 0x01;
                            k++;
                        
                            // 因子值
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x06;
                            dp->gs_data_103[k].type = 0x07;
                            dp->gs_data_103[k].size = 0x04;
                            dp->gs_data_103[k].num = 0x01;
                            lv_p_data = (Uint32 const *)&dp->p_test_zpg_factor[dp->gs_data_attr[local_gin].index];
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                            count_temp++;
                            k++;
                        
                            // 精度 m.n
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x05;                       
                            dp->gs_data_103[k].type = 0x03;
                            dp->gs_data_103[k].size = 0x01;
                            dp->gs_data_103[k].num = 0x02;
                            if((p_signal_desc->type == FLOAT_TYPE)
                                || (p_signal_desc->type == FLOAT_LIST_TYPE)
                                || (((p_signal_desc->type == INT8_TYPE)
                                || (p_signal_desc->type == INT16_TYPE)
                                || (p_signal_desc->type == INT32_TYPE))
                                && strchr(p_signal_desc->format,'f')) )
                            {
                                getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                                dp->gs_data_103[k].value[0] = mm;
                                dp->gs_data_103[k].value[1] = nn;
                            }
                            else
                            {
                                dp->gs_data_103[k].value[0] = dp->gs_data_103[k].size;
                                dp->gs_data_103[k].value[1] = 0;
                            }
                            count_temp++;
                            k++;
                        }
                        else
                        {
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x01;
                            dp->gs_data_103[k].type = 0x09;
                            dp->gs_data_103[k].size = 0x01;
                            dp->gs_data_103[k].num = 0x01;
                            k++;
                        }
                        
                        // 只读
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0d;
                        dp->gs_data_103[k].type = 0;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->test_zpg_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("test_zpg_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_test_zpg_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_SETTING: // 定值
            case GSDT_ENABLE_VBI: // 软压板
            case GSDT_PARAMETER: // 参数定值
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_setting_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        list_flag = 0;
                        bit_str_flag = 0; // 位串标志
                        
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;
                        
                        p_signal_desc = dp->setting_description[dp->gs_data_attr[local_gin].index];
                        //如果远方写软压板类型为311则认定为写定值方式(默认)；如为911单点，则可能为遥控方式，也可能是修改定值，根据inf=250时ngd是否为0区别回复
                        //软压板默认上送类型为311，华东和浙江规约默认上送911
                        if (dp->gs_group_info[gin_grp].type == GSDT_ENABLE_VBI)
                        {
                            if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103) )
                            {
                                dp->gs_data_103[k].type = 9;
                            }
                            else
                            {
                                dp->gs_data_103[k].type = 3;
                            }
                            dp->gs_data_103[k].size = 1;
                        }
                        else
                        {
                            dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                            dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        }
                        
                        if( dp->gs_data_103[k].type==0x02 ) // 成组8位串
                        {
                            bit_str_flag = 1;
                        }
                        
                        // 指向共享内存的定值的值
                        p_local_double_value = getCurentSectionSettingInPool(pIec103->sys_to_app.p_settinggrps,dp->gs_data_attr[local_gin].index,pIec103->p_set_buf[dp->gs_data_attr[local_gin].index]);
                        if (p_local_double_value == NULL)
                        {                            
                            PRINT_ERR_IEC103("getCurentSectionSettingInPool failed");
                            return -1;
                        }
                        if((p_signal_desc->list_num > 0) && ((int)(*p_local_double_value) < p_signal_desc->list_num))
                        {
                            p_list_item = getDeviceSettingList(p_signal_desc->list_no);
                            if(p_list_item!=NULL)
                                p_char_value = p_list_item[(int)(*p_local_double_value)].str_list_value[dp->language_type];
                            else
                                p_char_value = (char *)p_local_double_value;
                            
                            list_flag = 1;
                        }
                        else
                            p_char_value = (char *)p_local_double_value;
                        
                        // 若为字符串类型，则需要根据实际值修改size
                        if(p_signal_desc->type==STRING_TYPE) 
                            dp->gs_data_103[k].size = strlen(p_char_value);
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 量程(最小,最大,步长)
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x03;
                        if (bit_str_flag) // 成组8位串
                        {
                            dp->gs_data_103[k].type = 3;   // 无符号整数
                            if(p_signal_desc->type == INT8_TYPE)
                                dp->gs_data_103[k].size = 1;
                            if(p_signal_desc->type == INT16_TYPE)
                                dp->gs_data_103[k].size = 2;
                            if(p_signal_desc->type == INT32_TYPE)
                                dp->gs_data_103[k].size = 4;
                        }
                        else
                        {
                            dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                            dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        }
                        dp->gs_data_103[k].num = 0x03;
                        
                        if(dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[gin_grp].group_index].multi_set&SETGROUP_REMOTE_MODIFY)
                        {
                            // 显示量程
                            dp->gs_data_103[k].attr = 0x00;
                        }
                        else
                        {
                            // 普通客户端不显示量程
                            dp->gs_data_103[k].attr = 0x01;
                        }
                        
                        // 下面的步长只对浮点数据有效(由getPrecisionFromFormat决定)
                        getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                        // 根据实际值重新调整小数位数和精度
                        if(p_signal_desc->type == FLOAT_LIST_TYPE)
                        {
                            if(p_list_item!=NULL)
                                getDigitFromStrValue(p_list_item[0].str_list_value[dp->language_type],&nn);
                        }
                        step_value = 1.0;
                        for(j=0;j<nn;j++) step_value /= 10;
                        if( (p_signal_desc->type == FLOAT_TYPE)
                        || (((p_signal_desc->type == INT8_TYPE)
                          || (p_signal_desc->type == INT16_TYPE)
                          || (p_signal_desc->type == INT32_TYPE))
                          && strchr(p_signal_desc->format,'f')) )
                        {
                            // 最小值
                            local_float_value = p_signal_desc->config.d_float.min;
                            if( strcmp(p_signal_desc->unit,mS_str)==0 )
                                local_float_value /= 1000.0;
                            lv_p_data = (Uint32 const *)&local_float_value;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[0*dp->gs_data_103[k].size+j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                            // 最大值
                            local_float_value = p_signal_desc->config.d_float.max;
                            if( strcmp(p_signal_desc->unit,mS_str)==0 )
                                local_float_value /= 1000.0;
                            lv_p_data = (Uint32 const *)&local_float_value;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[1*dp->gs_data_103[k].size+j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                            // 步长
                            local_float_value = step_value;
//                            if( strcmp(p_signal_desc->unit,mS_str)==0 )
//                                local_float_value /= 1000.0;
                            lv_p_data = (Uint32 const *)&local_float_value;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[2*dp->gs_data_103[k].size+j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                        }
                        else if( p_signal_desc->type == FLOAT_LIST_TYPE)
                        {
                            list_min_float = 0.00;
                            list_max_float = 0.00;
                            if ((p_list_item!=NULL)&&(p_signal_desc->list_num))
                            {
                                for (j=0; j<p_signal_desc->list_num; j++)
                                {
                                    sscanf(p_list_item[j].str_list_value[dp->language_type],"%f",&local_float_value);
                                    if (j==0)
                                    {
                                        list_max_float = local_float_value;
                                        list_min_float = local_float_value;
                                    }
                                    else
                                    {
                                        if(local_float_value>list_max_float)
                                            list_max_float = local_float_value;
                                        if(local_float_value<list_min_float)
                                            list_min_float = local_float_value; 
                                    }
                                }
                            }
                            
                            // 最小值
                            lv_p_data = (Uint32 const *)&list_min_float;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[0*dp->gs_data_103[k].size+j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                            // 最大值
                            lv_p_data = (Uint32 const *)&list_max_float;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[1*dp->gs_data_103[k].size+j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                            // 步长
                            local_float_value = step_value;
                            lv_p_data = (Uint32 const *)&local_float_value;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                dp->gs_data_103[k].value[2*dp->gs_data_103[k].size+j] = (*lv_p_data >> (j * 8)) & 0xff;
                            }
                        }
                        else if( p_signal_desc->type == INT32_LIST_TYPE)
                        {
                            list_min_int = 0;
                            list_max_int = 0;
                            
                            if ((p_list_item!=NULL)&&(p_signal_desc->list_num))
                            {
                                for (j=0; j<p_signal_desc->list_num; j++)
                                {
                                    sscanf(p_list_item[j].str_list_value[dp->language_type],"%d",&local_int_value);
                                    if (j==0)
                                    {
                                        list_max_int = local_int_value;
                                        list_min_int = local_int_value;
                                    }
                                    else
                                    {
                                        if(local_int_value>list_max_int)
                                            list_max_int = local_int_value;
                                        if(local_int_value<list_min_int)
                                            list_min_int = local_int_value; 
                                    }  
                                }
                            }
                            
                            // 最小值
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                                dp->gs_data_103[k].value[0*dp->gs_data_103[k].size+j] = ((int)list_min_int>>j*8)&0xff;
                            // 最大值
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                                dp->gs_data_103[k].value[1*dp->gs_data_103[k].size+j] = ((int)list_max_int>>j*8)&0xff;
                            // 步长
                            step_value = 1.0;
                            local_int_value = step_value;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                                dp->gs_data_103[k].value[2*dp->gs_data_103[k].size+j] = ((int)local_int_value>>j*8)&0xff;
                        }
                        else
                        {
                            // 整型值精度处理
                            if(p_signal_desc->type == INT8_TYPE)
                            {
                                mm = 3;
                                nn = 0;
                            }
                            else if(p_signal_desc->type == INT16_TYPE)
                            {
                                mm = 5;
                                nn = 0;
                            }
                            else if(p_signal_desc->type == INT32_TYPE)
                            {
                                mm = 10;
                                nn = 0;
                            }
                            else
                            {
                                mm = 5;
                                nn = 0;
                            }
                            
                            // 最小值
                            local_int_value = (int)p_signal_desc->config.d_float.min;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                            {
                                if( p_signal_desc->is_unsigned
                                 || strchr((const char*)p_signal_desc->format,'u')
                                 || strchr((const char*)p_signal_desc->format,'x')
                                 || strchr((const char*)p_signal_desc->format,'X')
                                 || strchr((const char*)p_signal_desc->format,'o')
                                 || strchr((const char*)p_signal_desc->format,'b') )
                                    dp->gs_data_103[k].value[0*dp->gs_data_103[k].size+j] = ((Uint32)local_int_value>>j*8)&0xff;
                                else
                                    dp->gs_data_103[k].value[0*dp->gs_data_103[k].size+j] = ((int)local_int_value>>j*8)&0xff;
                            }
                            // 最大值
                            if( p_signal_desc->is_unsigned
                             || strchr((const char*)p_signal_desc->format,'u')
                             || strchr((const char*)p_signal_desc->format,'x')
                             || strchr((const char*)p_signal_desc->format,'X')
                             || strchr((const char*)p_signal_desc->format,'o')
                             || strchr((const char*)p_signal_desc->format,'b') )
                            {
                                // 最大值受限，只能为31位bit，因d_float.max精度最大值为7FFFFFFF
                                Uint32 tmp = (Uint32)rintf(p_signal_desc->config.d_float.max);
                                if(tmp>0x7FFFFFFF) local_int_value = 0x7FFFFFFF;
                                else local_int_value = tmp;
                            }
//                            else if( p_signal_desc->type == NET_ADDR_TYPE) // 已经是字符串上送，不需要最大值。量产程序需要升级
//                  
//                                local_int_value = (Uint32)p_signal_desc->config.d_float.max;
//                            }
                            else
                                local_int_value = (int)p_signal_desc->config.d_float.max;
                    
                            // %b，则只最大值受限
                            if( strchr((const char*)p_signal_desc->format,'b') ) 
                            {
                                str8_size = getFormatbValue(p_signal_desc);
                    
                                local_and_value = 0;
                                for(j=0;j<str8_size;j++)
                                    local_and_value |= (1<<j);
                                local_int_value &= local_and_value;
                            }
                    
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                                dp->gs_data_103[k].value[1*dp->gs_data_103[k].size+j] = ((int)local_int_value>>j*8)&0xff;
                            // 步长
                            step_value = 1.0;
                            local_int_value = step_value;
                            for(j=0;j<dp->gs_data_103[k].size;j++)
                                dp->gs_data_103[k].value[2*dp->gs_data_103[k].size+j] = ((int)local_int_value>>j*8)&0xff;
                        }
                        k++;
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
//                      getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                        dp->gs_data_103[k].value[0] = mm;
                        dp->gs_data_103[k].value[1] = nn;
                        k++;
                        
                        // 量纲
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        if( strcmp(p_signal_desc->unit,mS_str)!=0 )
                        {
                            dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                        }
                        else
                        {
                            dp->gs_data_103[k].size = 1;
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,"s");
                        }
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(p_signal_desc,dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("setting descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        if (list_flag)
                        {
                            // 列表的文本阵列，存储字符串
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x15;
                            dp->gs_data_103[k].type = 1;
                            // 设置列表型定值的实际可选项个数
                            dp->gs_data_103[k].num = getListSettingRangeValue(rintf(p_signal_desc->config.d_float.min),
                                                                                rintf(p_signal_desc->config.d_float.max),
                                                                                p_signal_desc->list_num); 
                            if(dp->gs_data_103[k].num>8)// 一个列表最多8个值
                                dp->gs_data_103[k].num = 8;
                            dp->gs_data_103[k].size = 120/dp->gs_data_103[k].num;// 固定总长度120字节
                            k++;
                            
                            // 列表的值阵列，存储实际值（一定要紧挨着列表的文本阵列，下面用到k-1）
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x16;
                            dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                            dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                            
                            // 设置列表型定值的实际可选项个数
                            dp->gs_data_103[k].num = dp->gs_data_103[k-1].num;
                            
                            if(dp->gs_data_103[k].num>8)// 一个列表最多8个值
                                dp->gs_data_103[k].num = 8;
                            if(dp->gs_data_103[k].type==1)// 若为字符串类型，则需要根据实际值修改size
                                dp->gs_data_103[k].size = 120/dp->gs_data_103[k].num;// 固定总长度120字节
                            k++;
                        }
                        
                        // 相关联的条目，主要用于跳闸矩阵定值位描述; 如果是位串定值，则认为是跳闸矩阵
                        if (bit_str_flag) // 成组8位串
                        {
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x17;
                            dp->gs_data_103[k].type = 0x03;
                            dp->gs_data_103[k].size = 0x02;
                            if(dp->matrix_name_refer_table->num>32) // 最多32位
                                dp->gs_data_103[k].num = 32;
                            else
                                dp->gs_data_103[k].num = dp->matrix_name_refer_table->num;
                            k++;
                        }
                        
                        // 远方控制软压板、远方修改定值、远方控制切区的组号条目号初始化
                        if (lv_remote_control_vlink_index == dp->gs_data_attr[local_gin].index)
                        {
                            dp->remote_control_vlink_gin = local_gin;
                        }
                        else if (lv_remote_control_setno_index == dp->gs_data_attr[local_gin].index)
                        {
                            dp->remote_control_setno_gin = local_gin;
                        }
                        else if (lv_remote_modify_set_index == dp->gs_data_attr[local_gin].index)
                        {
                            dp->remote_modify_set_gin = local_gin;
                        }
                        else if (lv_setting_setno_index == dp->gs_data_attr[local_gin].index)
                        {
                            dp->setting_setno_gin = local_gin;
                        }
                        
                        dp->p_setting_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_SETTING_GROUP: // 定值区号
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if (dp->gs_data_attr[local_gin].used)
                    {
                        if (dp->gs_data_attr[local_gin].index>=SETTING_GROUP_IDX_NUM)
                        {
                            PRINT_ERR_IEC103("GSDT_SETTING_GROUP index(%d) >= SETTING_GROUP_IDX_NUM(%d)!",dp->gs_data_attr[local_gin].index,SETTING_GROUP_IDX_NUM);
                            return -1;
                        }
                        
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 量程(最小,最大,步长)
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x03;
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x03;
                        dp->gs_data_103[k].value[0] = 0x1;
                        
                        for(j=1;j<dp->sys_to_app.p_settinggrps->group_num;j++)
                        {
                            if(dp->sys_to_app.p_settinggrps->group[j].section_num > 1)
                                break;
                        }
                        if(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)
                            dp->gs_data_103[k].value[1] = dp->sys_to_app.p_settinggrps->group[j].section_num-1;
                        else
                            dp->gs_data_103[k].value[1] = dp->sys_to_app.p_settinggrps->group[j].section_num;
                        dp->gs_data_103[k].value[2] = 0x1;
                        k++;
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        dp->gs_data_103[k].value[0] = 2;
                        dp->gs_data_103[k].value[1] = 0;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        dp->gs_data_103[k].num = 0x01;
                        if(dp->gs_data_attr[local_gin].index == RUN_SETTING_GROUP_IDX) // 定值区号（运行定值区）
                        {
                            dp->gs_data_103[k].size = strlen(run_setting_group_str->desc[dp->language_type]);
                            strcpy(dp->gs_data_103[k].value,run_setting_group_str->desc[dp->language_type]);
                            dp->run_setting_group_gin = local_gin; // 用于突发报文上送填写
                        }
                        else // 定值区号（编辑定值区）
                        {
                            dp->gs_data_103[k].size = strlen(edit_setting_group_str->desc[dp->language_type]);
                            strcpy(dp->gs_data_103[k].value,edit_setting_group_str->desc[dp->language_type]);
                        }
                        k++;
                        
                        n++;
                    }
                }
                break;
            case GSDT_MEASURE: // 测量
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_analog_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        
                        p_signal_desc = dp->analog_description[dp->gs_data_attr[local_gin].index];
                        if(p_signal_desc==NULL)
                        {
                            PRINT_ERR_IEC103("p_signal_desc is NULL");
                            return -1;
                        }
                        dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                        dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        if((p_signal_desc->type == FLOAT_TYPE)
                        || (p_signal_desc->type == FLOAT_LIST_TYPE)
                        || (((p_signal_desc->type == INT8_TYPE)
                          || (p_signal_desc->type == INT16_TYPE)
                          || (p_signal_desc->type == INT32_TYPE))
                          && strchr(p_signal_desc->format,'f')) )
                        {
                            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                            dp->gs_data_103[k].value[0] = mm;
                            dp->gs_data_103[k].value[1] = nn;
                        }
                        else
                        {
                            dp->gs_data_103[k].value[0] = dp->gs_data_103[k].size;
                            dp->gs_data_103[k].value[1] = 0;
                        }
                        k++;
                        
                        // 量纲
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        if( strcmp(p_signal_desc->unit,mS_str)!=0 )
                        {
                            dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                        }
                        else
                        {
                            dp->gs_data_103[k].size = 1;
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,"s");
                        }
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->analog_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("analog_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        // 只读
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0d;
                        dp->gs_data_103[k].type = 0;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0;
                        k++;
                        
                        dp->p_analog_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_FAULTINFO: // 故障信息
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->gs_data_attr[local_gin].index >= dp->fault_info_refer_table->num)) // 电网故障序号
                    {
                        // 增加 电网故障序号 条目；描述不再固定用中文，可用固定中文组标题控制字控制
                        dp->fault_info_nof_fan_gin = local_gin; // 用于突发报文上送填写

                        // 量纲(与其它故障信息匹配，保证PCSXXX.TXT中可正确输出“电网故障号”的单位)
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0x01;
                        dp->gs_data_103[k].value[0] = '\0';
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin =  local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        dp->gs_data_103[k].size = strlen(fault_info_nof_str->desc[dp->language_type]);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,fault_info_nof_str->desc[dp->language_type]);
                        
                        // 固定中文nof描述
                        dp->gs_nof_chs = dp->gs_data_103[k];
                        dp->gs_nof_chs.size = strlen(fault_info_nof_str->desc[LANGUAGE_CHINESE]);
                        strcpy(dp->gs_nof_chs.value,fault_info_nof_str->desc[LANGUAGE_CHINESE]);
                        // 固定英文nof描述
                        dp->gs_nof_eng = dp->gs_data_103[k];
                        dp->gs_nof_eng.size = strlen(fault_info_nof_str->desc[LANGUAGE_ENGLISH]);
                        strcpy(dp->gs_nof_eng.value,fault_info_nof_str->desc[LANGUAGE_ENGLISH]);
                        k++;
                        
                        n++;
                    }
                    else if ((dp->gs_data_attr[local_gin].used) && (dp->p_fault_info_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        p_signal_desc = dp->fault_info_description[dp->gs_data_attr[local_gin].index];
                        
                        // 实际值(由于type不定,因而在实际上送时决定)
//                        dp->gs_data_103[k].gin = local_gin;
//                        dp->gs_data_103[k].kod = 0x01;             
//                        dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
//                        dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
//                        dp->gs_data_103[k].num = 0x01;
//                        k++;
                        
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        if((p_signal_desc->type == FLOAT_TYPE)
                        || (p_signal_desc->type == FLOAT_LIST_TYPE)
                        || (((p_signal_desc->type == INT8_TYPE)
                          || (p_signal_desc->type == INT16_TYPE)
                          || (p_signal_desc->type == INT32_TYPE))
                          && strchr(p_signal_desc->format,'f')) )
                        {
                            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                            dp->gs_data_103[k].value[0] = mm;
                            dp->gs_data_103[k].value[1] = nn;
                        }
                        else
                        {
                            dp->gs_data_103[k].value[0] = dp->gs_data_103[k].size;
                            dp->gs_data_103[k].value[1] = 0;
                        }
                        k++;
                        
                        // 量纲
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->fault_info_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("fault_info_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_fault_info_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_PRINT_PAGE_ZJ: // 浙江打印分页
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if (dp->gs_data_attr[local_gin].used)
                    {
                        // 0x0A 描述
                        if( (dp->language_type==LANGUAGE_CHINESE) )
                        {
                            strcpy(local_buf,dp->wave_title_refer_table->item[dp->gs_data_attr[local_gin].index]);
                            p_char = strchr(local_buf,':');
                            if(p_char) *p_char = '\0';
                        }
                        else
                        {
                            strcpy(tmp_buf,dp->wave_title_refer_table->item[dp->gs_data_attr[local_gin].index]);
                            p_char = strchr(tmp_buf,':');// 使用临时缓存，防止原有数组内容被破坏，by houxd 20161019
                            if(p_char)
                            {
                                p_char++;
                                p_char_end = strchr(p_char,':');
                                if(p_char_end) *p_char_end = '\0';
                                if (dp->language_type==LANGUAGE_ENGLISH)
                                {
                                    strcpy(local_buf,p_char);
                                }
                                else
                                {
                                    p_char = getLCDConfigDesc(p_char);
                                    strcpy(local_buf, p_char);
                                }
                            }
                            else sprintf(local_buf,"Print Page%02d",dp->gs_data_attr[local_gin].index);
                        }
                        
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        dp->gs_data_103[k].size = strlen(local_buf);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_buf);
                        k++;
                        
                        dp->p_print_page_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_EXPORT: // 出口传动
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_export_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;
                        
                        p_signal_desc = dp->export_description[dp->gs_data_attr[local_gin].index];
                        if(p_signal_desc==NULL) 
                        {
                            PRINT_ERR_IEC103("p_signal_desc is NULL");
                            return -1;
                        }
                        dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                        dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 量程(最小,最大,步长)
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x03;
                        dp->gs_data_103[k].type = 3;
                        dp->gs_data_103[k].size = 1;
                        dp->gs_data_103[k].num = 0x03;
                        dp->gs_data_103[k].value[0] = 0; // 最小值
                        dp->gs_data_103[k].value[1] = 1; // 最大值
                        dp->gs_data_103[k].value[2] = 1; // 步长
                        k++;
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        dp->gs_data_103[k].value[0] = 1;
                        dp->gs_data_103[k].value[1] = 0;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->export_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("export_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        n++;
                    }
                }
                break;
            case GSDT_EXTENDED_OUTPUT: // 扩展输出功能
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_extended_output_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->extended_output_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("extended_output_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        n++;
                    }
                }
                break;
            case GSDT_MATRIX_DESC: // 跳闸矩阵位描述
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if (dp->gs_data_attr[local_gin].used)
                    {
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        
                        find_flag = 0;
                        local_buf[0] = '\0';
                        
                        if(getSignalName(dp->matrix_name_refer_table->item[dp->gs_data_attr[local_gin].index],tmp_buf)<0)
                        {
                            PRINT_ERR_IEC103("descDesc of matrix_name_refer_table failed");
                        }
                        else
                        {
                            if( (tmp_buf[0] == 'B') && (tmp_buf[3] == '.') )      // 若为定值短地址则将其实际值作为矩阵描述内容
                            {
                                lv_p_setting = getSettingInfoByName(tmp_buf);
                                if(lv_p_setting == NULL)
                                {
//                                	PRINT_ERR_IEC103("getSettingInfoByName \"%s\" is NULL",tmp_buf);
                                }
                                else
                                {
                                    p_local_double_value = getDeviceSettingValuePtr(lv_p_setting->grp,lv_p_setting->section,lv_p_setting->inf);
                                    if(strlen((char *)p_local_double_value) < NAME_STRING_LEN)
                                    {
                                        strcpy(local_buf, (char *)p_local_double_value);
                                        find_flag = 1;
                                    }
                                }
                            }
                            
                            if(find_flag == 0)
                            {
                                if(dp->language_type==LANGUAGE_CHINESE)
                                {
                                    if(getSignalName(dp->matrix_name_refer_table->item[dp->gs_data_attr[local_gin].index],local_buf)<0)
                                    {
                                        PRINT_ERR_IEC103("CN descDesc of matrix_name_refer_table failed");
                                    }
                                    else
                                    {
                                        find_flag = 1;
                                    }
                                }
                                else if(dp->language_type==LANGUAGE_ENGLISH)
                                {
                                    if(getSignalAttribute(dp->matrix_name_refer_table->item[dp->gs_data_attr[local_gin].index],1,local_buf)<0)
                                    {
                                        PRINT_ERR_IEC103("EN descDesc of matrix_name_refer_table failed");
                                    }
                                    else
                                    {
                                        find_flag = 1;
                                    }
                                }
                                else
                                {
                                    if(getSignalAttribute(dp->matrix_name_refer_table->item[dp->gs_data_attr[local_gin].index],1,tmp_buf)<0)
                                    {
                                        PRINT_ERR_IEC103("Default descDesc of matrix_name_refer_table failed");
                                    }
                                    else
                                    {    
                                        p_desc = getLCDConfigDesc(tmp_buf);
                                        if(p_desc != NULL)
                                        {
                                            strcpy(local_buf, p_desc);
                                            find_flag = 1;
                                        }
                                    }
                                }
                            }
                        }
                        
                        if(find_flag == 0)
                        {
                            strcpy(local_buf, "??????");
                        }
                        replaceDescMacro(dp,local_buf);
                        
                        local_desc_str = local_buf;
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_matrix_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_SECTION_MODE_GDWK: // 断面运行方式
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_section_mode_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        
                        p_signal_desc = dp->section_mode_description[dp->gs_data_attr[local_gin].index];
                        if(p_signal_desc==NULL) 
                        {
                            PRINT_ERR_IEC103("p_signal_desc is NULL");
                            return -1;
                        }
                        dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                        dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->section_mode_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("section_mode_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_section_mode_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_SECTION_DESC_GDWK: // 断面方式描述
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if (dp->gs_data_attr[local_gin].used)
                    {
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;            
                        if(dp->language_type==LANGUAGE_CHINESE)
                        {
                            if(getSignalName(dp->section_desc_refer_table->item[dp->gs_data_attr[local_gin].index],local_buf)<0)
                            {
                                PRINT_ERR_IEC103("CN descDesc of section_desc_refer_table failed");
                            }
                        }
                        else if(dp->language_type==LANGUAGE_ENGLISH)
                        {
                            if(getSignalAttribute(dp->section_desc_refer_table->item[dp->gs_data_attr[local_gin].index],1,local_buf)<0)
                            {
                                PRINT_ERR_IEC103("EN descDesc of section_desc_refer_table failed");
                            }
                        }
                        else
                        {
                            if(getSignalAttribute(dp->section_desc_refer_table->item[dp->gs_data_attr[local_gin].index],1,tmp_buf)<0)
                            {
                                PRINT_ERR_IEC103("Default descDesc of section_desc_refer_table failed");
                            }
                            p_desc = getLCDConfigDesc(tmp_buf);
                            if(p_desc!=NULL) strcpy(local_buf, p_desc);
                            else strcpy(local_buf, "XXXXXX");
                        }            
                        local_desc_str = local_buf;
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        n++;
                    }
                }
                break;
            case GSDT_DISTURB_ANA: // 扰动数据模拟量
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                   if ((dp->gs_data_attr[local_gin].used) && (dp->p_wave_analog_ctrl_value[dp->gs_data_attr[local_gin].index]))
                   {
                       // 实际值
                       dp->gs_data_103[k].gin = local_gin;
                       dp->gs_data_103[k].kod = 0x01;             
                       
                       p_signal_desc = dp->wave_analog_description[dp->gs_data_attr[local_gin].index];
                       dp->gs_data_103[k].type = 3;
                       dp->gs_data_103[k].size = 1;
                       dp->gs_data_103[k].num = 0x01;
                       dp->gs_data_103[k].value[0] = dp->acc_number[n];
                       k++;
                       
                       // 精度 m.n
                       dp->gs_data_103[k].gin = local_gin;
                       dp->gs_data_103[k].kod = 0x05;
                       dp->gs_data_103[k].type = 0x03;
                       dp->gs_data_103[k].size = 0x01;
                       dp->gs_data_103[k].num = 0x02;
                       if(p_signal_desc->type == FLOAT_TYPE)
                       {
                           getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                           dp->gs_data_103[k].value[0] = mm;
                           dp->gs_data_103[k].value[1] = nn;
                       }
                       else
                       {
                           dp->gs_data_103[k].value[0] = dp->gs_data_103[k-1].size;
                           dp->gs_data_103[k].value[1] = 0;
                       }
                       k++;
                       
                       // 量纲
                       dp->gs_data_103[k].gin = local_gin;
                       dp->gs_data_103[k].kod = 0x09;
                       dp->gs_data_103[k].type = 0x01;
                       dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                       dp->gs_data_103[k].num = 0x01;
                       strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                       k++;
                       
                       // 描述
                       dp->gs_data_103[k].gin = local_gin;
                       dp->gs_data_103[k].kod = 0x0a;
                       dp->gs_data_103[k].type = 0x01;
                       local_desc_str = descDesc(p_signal_desc,dp->language_type);
                       if(local_desc_str==NULL)
                       {
                           PRINT_ERR_IEC103("disturb analog descDesc failed");
                           return -1;
                       }
                       dp->gs_data_103[k].size = strlen(local_desc_str);
                       dp->gs_data_103[k].num = 0x01;
                       strcpy(dp->gs_data_103[k].value,local_desc_str);
                       k++;
                       
                       // 只读
                       dp->gs_data_103[k].gin = local_gin;
                       dp->gs_data_103[k].kod = 0x0d;
                       dp->gs_data_103[k].type = 3;
                       dp->gs_data_103[k].size = 1;
                       dp->gs_data_103[k].num = 1;
                       if (dp->gs_data_attr[local_gin].index<dp->wave_inst_user_refer_table->num)
                           dp->gs_data_103[k].value[0] = 0;
                       else
                           dp->gs_data_103[k].value[0] = 1;
                       k++;
                       
                       n++;
                   }
                }
                break;
            case GSDT_DISTURB_BIN: // 扰动数据开关量
            case GSDT_DISTURB_BIN_DBG: // 扰动数据开关量调试级
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_wave_bin_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;
                        dp->gs_data_103[k].type = 17;   // 功能类型和信息序号
                        dp->gs_data_103[k].size = 2;
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 功能类型和信息序号
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x13;
                        dp->gs_data_103[k].type = 0x11;  // 功能类型和信息序号
                        dp->gs_data_103[k].size = 2;
                        dp->gs_data_103[k].num = 0x01;
                        dp->gs_data_103[k].value[0] = dp->p_wave_bin_fun_value[dp->gs_data_attr[local_gin].index];
                        dp->gs_data_103[k].value[1] = dp->p_wave_bin_inf_value[dp->gs_data_attr[local_gin].index];
                        k++;
                        
                        // 只读
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0d;
                        dp->gs_data_103[k].type = 3;
                        dp->gs_data_103[k].size = 1;
                        dp->gs_data_103[k].num = 1;
                        dp->gs_data_103[k].value[0] = 0;
                        k++;
                        
                        // 描述
                        p_signal_desc = dp->wave_bin_description[dp->gs_data_attr[local_gin].index];
                        
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(p_signal_desc,dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("disturb userbin descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_wave_bin_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_EVENT_WITH_DATA: // 带值报告
                ewd_type_flag = 0;
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;

                    if ( (dp->gs_data_attr[local_gin].used) 
                        && (dp->p_ewd_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        ewd_type_flag |= 1<<dp->p_ewd_type_value[dp->gs_data_attr[local_gin].index];
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103) )
                        {
                            // 用于通用分类服务读取，总召唤由程序重新写类型
                            dp->gs_data_103[k].type = 9;
                            dp->gs_data_103[k].size = 1;
                        }
                        else
                        {
                            //if (dp->p_ewd_type_value[dp->gs_data_attr[local_gin].index] == EWD_TYPE_TRP)
                            //{
                            //    if(time_103==1)
                            //    {
                            //        dp->gs_data_103[k].type = 204;
                            //        dp->gs_data_103[k].size = 13;
                            //    }
                            //    else
                            //    {
                            //        dp->gs_data_103[k].type = 19;
                            //        dp->gs_data_103[k].size = 10;
                            //    }
                            //} 
                            //else
                            //{
                                if(time_103==1)
                                {
                                    dp->gs_data_103[k].type = 203;
                                    dp->gs_data_103[k].size = 9;
                                }
                                else
                                {
                                    dp->gs_data_103[k].type = 18;
                                    dp->gs_data_103[k].size = 6;
                                }
                            //}
                        }
                        dp->gs_data_103[k].num = 0x01;
                        k++;

                        // 功能类型和信息序号
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x13;
                        dp->gs_data_103[k].type = 0x11;  // 功能类型和信息序号
                        dp->gs_data_103[k].size = 2;
                        dp->gs_data_103[k].num = 0x01;
                        dp->gs_data_103[k].value[0] = dp->p_ewd_fun_value[dp->gs_data_attr[local_gin].index];
                        dp->gs_data_103[k].value[1] = dp->p_ewd_inf_value[dp->gs_data_attr[local_gin].index];
                        k++;

                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->ewd_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("ewd_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;

                        dp->p_ewd_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_EWD_DATA: // 带值报告关联数据
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;

                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_ewd_data_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             

                        p_signal_desc = dp->p_ewd_data_desc[dp->gs_data_attr[local_gin].index];
                        if(p_signal_desc==NULL) 
                        {
                            PRINT_ERR_IEC103("p_signal_desc is NULL");
                            return -1;
                        }
                        dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                        dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        dp->gs_data_103[k].num = 0x01;
                        dp->p_ewd_data_gs_data_103_index[dp->gs_data_attr[local_gin].index] = k;
                        k++;

                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        if((p_signal_desc->type == FLOAT_TYPE)
                            || (p_signal_desc->type == FLOAT_LIST_TYPE)
                            || (((p_signal_desc->type == INT8_TYPE)
                            || (p_signal_desc->type == INT16_TYPE)
                            || (p_signal_desc->type == INT32_TYPE))
                            && strchr(p_signal_desc->format,'f')) )
                        {
                            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                            dp->gs_data_103[k].value[0] = mm;
                            dp->gs_data_103[k].value[1] = nn;
                        }
                        else
                        {
                            dp->gs_data_103[k].value[0] = dp->gs_data_103[k].size;
                            dp->gs_data_103[k].value[1] = 0;
                        }
                        k++;

                        // 量纲
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        if( strcmp(p_signal_desc->unit,mS_str)!=0 )
                        {
                            dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                        }
                        else
                        {
                            dp->gs_data_103[k].size = 1;
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,"s");
                        }
                        k++;

                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->p_ewd_data_desc[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("p_ewd_data_desc descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;

                        // 只读
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0d;
                        dp->gs_data_103[k].type = 0;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0;
                        k++;

                        dp->p_ewd_data_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_DEVICE_LOGS: // 装置日志
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_run_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        dp->gs_data_103[k].type = 3;
                        dp->gs_data_103[k].size = 1;
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->run_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("run_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        dp->p_run_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            case GSDT_COMMON_APP: // 通用引用表
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_common_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        
                        p_signal_desc = dp->common_description[dp->gs_data_attr[local_gin].index];
                        if(p_signal_desc==NULL) 
                        {
                            PRINT_ERR_IEC103("p_signal_desc is NULL");
                            return -1;
                        }
                        dp->gs_data_103[k].type = chgEnumTypeTo103Type(p_signal_desc);
                        dp->gs_data_103[k].size = getEnumTypeSize(p_signal_desc);
                        dp->gs_data_103[k].num = 0x01;
                        k++;
                        
                        // 精度 m.n
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x05;                       
                        dp->gs_data_103[k].type = 0x03;
                        dp->gs_data_103[k].size = 0x01;
                        dp->gs_data_103[k].num = 0x02;
                        if((p_signal_desc->type == FLOAT_TYPE)
                            || (p_signal_desc->type == FLOAT_LIST_TYPE)
                            || (((p_signal_desc->type == INT8_TYPE)
                            || (p_signal_desc->type == INT16_TYPE)
                            || (p_signal_desc->type == INT32_TYPE))
                            && strchr(p_signal_desc->format,'f')) )
                        {
                            getPrecisionFromFormat(p_signal_desc,&mm,&nn);
                            dp->gs_data_103[k].value[0] = mm;
                            dp->gs_data_103[k].value[1] = nn;
                        }
                        else
                        {
                            dp->gs_data_103[k].value[0] = dp->gs_data_103[k].size;
                            dp->gs_data_103[k].value[1] = 0;
                        }
                        k++;
                        
                        // 量纲
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x09;
                        dp->gs_data_103[k].type = 0x01;
                        if( strcmp(p_signal_desc->unit,mS_str)!=0 )
                        {
                            dp->gs_data_103[k].size = strlen(p_signal_desc->unit);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_signal_desc->unit);
                        }
                        else
                        {
                            dp->gs_data_103[k].size = 1;
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,"s");
                        }
                        k++;
                        
                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->common_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("common_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;
                        
                        // 只读
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0d;
                        dp->gs_data_103[k].type = 0;
                        dp->gs_data_103[k].size = 0;
                        dp->gs_data_103[k].num = 0;
                        k++;
                        
                        n++;
                    }
                }
                break;
            case GSDT_DBG_VER: // 调试接口信息
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;
                    
                    if (dp->gs_data_attr[local_gin].used)
                    {
                        local_gin_valid = 1;
                        if(dp->gs_data_attr[local_gin].index==0)
                        {
                            p_desc = (char*)debug_func_ver_str->desc[dp->language_type];
                        }
                        else
                        {
                            if (dp->gs_data_attr[local_gin].index>=DBG_VER_IDX_NUM)
                            {
                                PRINT_ERR_IEC103("GSDT_DBG_VER index(%d) >= DBG_VER_IDX_NUM(%d)!",dp->gs_data_attr[local_gin].index,DBG_VER_IDX_NUM);
                                return -1;
                            }
                            
                            local_gin_valid = 0;
                            p_desc = NULL;
                        }
                        
                        if(local_gin_valid)
                        {
                            // 实际值
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x01;             
                            dp->gs_data_103[k].type = 1;
                            dp->gs_data_103[k].size = strlen(IEC103_DEBUG_VERSION);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value, IEC103_DEBUG_VERSION);
                            k++;
                            
                            // 描述
                            dp->gs_data_103[k].gin = local_gin;
                            dp->gs_data_103[k].kod = 0x0a;
                            dp->gs_data_103[k].type = 0x01;
                            dp->gs_data_103[k].size = strlen(p_desc);
                            dp->gs_data_103[k].num = 0x01;
                            strcpy(dp->gs_data_103[k].value,p_desc);
                            k++;
                            
                            n++;
                        }
                    }
                }
                break;
            case GSDT_TELESTEP: // 档位
                for(m=0;m<dp->gs_group_info[gin_grp].num;m++)
                {
                    gin_idx = dp->gs_group_info[gin_grp].gin_idx[m];
                    local_gin = (gin_idx<<8) | gin_grp;

                    if ((dp->gs_data_attr[local_gin].used) && (dp->p_telestep_ctrl_value[dp->gs_data_attr[local_gin].index]))
                    {
                        // 实际值
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x01;             
                        dp->gs_data_103[k].type = 0xCA;
                        dp->gs_data_103[k].size = 0x08;
                        dp->gs_data_103[k].num = 0x01;
                        k++;

                        // 描述
                        dp->gs_data_103[k].gin = local_gin;
                        dp->gs_data_103[k].kod = 0x0a;
                        dp->gs_data_103[k].type = 0x01;
                        local_desc_str = descDesc(dp->telestep_description[dp->gs_data_attr[local_gin].index],dp->language_type);
                        if(local_desc_str==NULL)
                        {
                            PRINT_ERR_IEC103("telestep_description descDesc failed");
                            return -1;
                        }
                        dp->gs_data_103[k].size = strlen(local_desc_str);
                        dp->gs_data_103[k].num = 0x01;
                        strcpy(dp->gs_data_103[k].value,local_desc_str);
                        k++;

                        dp->p_telestep_gin_value[dp->gs_data_attr[local_gin].index] = local_gin;
                        n++;
                    }
                }
                break;
            default:
                break;
        }
        
        // 组结束时，处理组标题等
        if (n!=0)
        {
            dp->gs_group_info[gin_grp].valid = 1; // 组里包含有效条目
            dp->gs_group_info[gin_grp].gs_start_index = k_start; // 本组在gs_data_103开始索引
            dp->gs_group_info[gin_grp].gs_end_index = k; // 本组在gs_data_103结束索引（实际应该-1）
            
            // 0x01 实际值
            dp->gs_data_103[k_start].gin = gin_grp;
            dp->gs_data_103[k_start].kod = 0x01;
            dp->gs_data_103[k_start].type = 0x03;
            dp->gs_data_103[k_start].size = 0x01;
            dp->gs_data_103[k_start].num = 0x01;
            dp->gs_data_103[k_start].value[0] = n+1; // +1为标题
            
            // 0x0A 描述
            dp->gs_data_103[k_start+1].gin = gin_grp;
            dp->gs_data_103[k_start+1].kod = 0x0a;
            dp->gs_data_103[k_start+1].type = 0x01;
            
            switch(dp->gs_group_info[gin_grp].type)
            {
                case GSDT_EQUIP_DESC: // 装置描述
                    strcpy(local_buf,equip_desc_str->desc[dp->language_type]);
                    strcpy(chs_buf,equip_desc_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,equip_desc_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_TRIP: // 动作元件
                case GSDT_TRIP_ZJ: // 浙江规约保护事件
                    if (dp->gs_group_info[gin_grp].type == GSDT_TRIP_ZJ) // 非浙江规约不形成GSDT_TRIP_ZJ组
                    {
                        if (ethernet_protocol != ETHERNET_PROTOCOL_ZJ_103) break;
                    }
                    
                    sprintf(local_buf,"%s",trip_element_str->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",trip_element_str->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",trip_element_str->desc[LANGUAGE_ENGLISH]);
                    
                    if( ( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103) ) 
                     && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        if(dp->gs_group_info[gin_grp].type == GSDT_TRIP_ZJ)
                            strcpy(local_buf,protect_trip_str);
                        else
                            strcat(local_buf,trip_state_str);
                        strcpy(chs_buf,local_buf);
                    }
                    break;
                case GSDT_SELFSUPERV: // 装置自检
                    sprintf(local_buf,"%s",device_selfsupverv->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",device_selfsupverv->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",device_selfsupverv->desc[LANGUAGE_ENGLISH]);
                    
                    if( ( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103) )
                     && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcat(local_buf,supervison_str);
                        strcpy(chs_buf,local_buf);
                    }
                    else if( (ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103) && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcat(local_buf,selfsuperv_gdwk_str);
                        strcpy(chs_buf,local_buf);
                    }
                    break;
                case GSDT_ENABLE_BI: // 硬压板
                    sprintf(local_buf,"%s",enable_bi_str->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",enable_bi_str->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",enable_bi_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_BINARY: // 遥信
                case GSDT_PICKUP_CHG_ZJ: // 浙江规约启动变位
                     if (dp->gs_group_info[gin_grp].type == GSDT_PICKUP_CHG_ZJ) // 非浙江规约不形成GSDT_PICKUP_CHG_ZJ组
                    {
                        if (ethernet_protocol != ETHERNET_PROTOCOL_ZJ_103) break;
                    }
                    
                    sprintf(local_buf,"%s",binchg_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",binchg_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",binchg_element->desc[LANGUAGE_ENGLISH]);
                    if( ( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103) || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103) )
                     && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        if(dp->gs_group_info[gin_grp].type == GSDT_PICKUP_CHG_ZJ)
                            strcpy(local_buf,pickup_chg_str);
                        else
                            strcat(local_buf,binary_state_str);
                        strcpy(chs_buf,local_buf);
                    }
                    else if( (ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103) && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcat(local_buf,bi_gdwk_str);
                        strcpy(chs_buf,local_buf);
                    }
                    break;
                case GSDT_TELEMETER: // 遥测
                    sprintf(local_buf,"%s",telemeter_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",telemeter_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",telemeter_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_TELECTRL: // 遥控
                    sprintf(local_buf,"%s",telectrl_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",telectrl_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",telectrl_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_TELEREGULATE: // 遥调
                    sprintf(local_buf,"%s",teleregulate_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",teleregulate_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",teleregulate_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_TELEPLUSE: // 遥脉
                    sprintf(local_buf,"%s",teleplus_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",teleplus_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",teleplus_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_TEST_OP: // 接地试跳
                    sprintf(local_buf,"%s",test_op_zgp_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",test_op_zgp_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",test_op_zgp_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_TEST_ZPG: // 接地选线数据
                    sprintf(local_buf,"%s",test_zpg_element->desc[dp->language_type]);
                    sprintf(chs_buf,"%s",test_zpg_element->desc[LANGUAGE_CHINESE]);
                    sprintf(eng_buf,"%s",test_zpg_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_SETTING: // 定值
                case GSDT_ENABLE_VBI: // 软压板
                case GSDT_PARAMETER: // 参数定值
                    strcpy(local_buf,dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[gin_grp].group_index].desc[dp->language_type]);
                    strcpy(chs_buf,dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[gin_grp].group_index].desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[gin_grp].group_index].desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_SETTING_GROUP: // 定值区号
                    strcpy(local_buf,setting_grp_no->desc[dp->language_type]);
                    strcpy(chs_buf,setting_grp_no->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,setting_grp_no->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_MEASURE: // 测量
                    if( (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcpy(local_buf,dp->analog_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                        p_char = strchr(local_buf,':');
                        if(p_char) *p_char = '\0';
                        if(ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)// 华东规约没有该组
                            strcat(local_buf,analog_str);
                        else if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)
                            strcat(local_buf,measure_gdwk_str);
                    }
                    else
                    {
                        strcpy(tmp_buf,dp->analog_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                        p_char = strchr(tmp_buf,':');
                        if(p_char)
                        {
                            p_char++;
                            p_char_end = strchr(p_char,':');
                            if(p_char_end) *p_char_end = '\0';
                            if (dp->language_type==LANGUAGE_ENGLISH)
                            {
                                strcpy(local_buf,p_char);
                            }
                            else
                            {
                                p_char = getLCDConfigDesc(p_char);
                                strcpy(local_buf, p_char);
                            }
                        }
                        else sprintf(local_buf,"Measurement");
                    }
                    // 固定中文组标题
                    strcpy(chs_buf,dp->analog_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                    p_char = strchr(chs_buf,':');
                    if(p_char) *p_char = '\0';
                    if(ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)// 华东规约没有该组
                        strcat(chs_buf,analog_str);
                    // 固定英文组标题
                    strcpy(tmp_buf,dp->analog_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                    p_char = strchr(tmp_buf,':');
                    if(p_char)
                    {
                        p_char++;
                        p_char_end = strchr(p_char,':');
                        if(p_char_end) *p_char_end = '\0';
                        strcpy(eng_buf,p_char);
                    }
                    else sprintf(eng_buf,"Measurement");
                    
                    // 如果配置了固定串口组标题，则串口通讯利用该组标题；如果不配置或者配置了0或者1则仍然用原来的组标题
                    if(getSignalAttribute(dp->analog_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1],REFER_ANALOG_UART_INDEX,uart_buf)<0)
                    {
                        strcpy(uart_buf,chs_buf);
                    }
                    else
                    {
                        if((strcmp(uart_buf,"0")==0) || (strcmp(uart_buf,"1")==0))
                        {
                            strcpy(uart_buf,chs_buf);
                        }
                    }
                    
                    // 标题支持宏参数替换
                    replaceDescMacro(dp,local_buf);
                    replaceDescMacro(dp,chs_buf);
                    replaceDescMacro(dp,eng_buf);
                    replaceDescMacro(dp,uart_buf);
                    
                    // 串口组标题描述
                    dp->gs_title_uart[gin_grp] = dp->gs_data_103[k_start+1];
                    dp->gs_title_uart[gin_grp].size = strlen(uart_buf);
                    dp->gs_title_uart[gin_grp].num = 0x01;
                    strcpy(dp->gs_title_uart[gin_grp].value,uart_buf);
                    
                    break;
                case GSDT_FAULTINFO: // 故障信息
                    strcpy(local_buf,fault_info_str->desc[dp->language_type]);
                    strcpy(chs_buf,fault_info_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,fault_info_str->desc[LANGUAGE_ENGLISH]);
                    if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)
                     && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcat(local_buf,fault_parameter_str);
                        strcat(chs_buf,fault_parameter_str);
                    }
                    if( (ethernet_protocol==ETHERNET_PROTOCOL_HD_103)
                     && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcat(local_buf,fault_parameter_hd_str);
                        strcat(chs_buf,fault_parameter_hd_str);
                    }
                    if( (ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)
                     && (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcat(local_buf,fault_parameter_gdwk_str);
                        strcat(chs_buf,fault_parameter_gdwk_str);
                    }
                    break;
                case GSDT_PRINT_PAGE_ZJ: // 浙江打印分页
                    strcpy(local_buf,print_page_str->desc[dp->language_type]);
                    strcpy(chs_buf,print_page_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,print_page_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_EXPORT: // 出口传动
                    if( (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcpy(tmp_buf,dp->export_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                        p_char = strchr(tmp_buf,':');
                        if(p_char) *p_char = '\0';
                        strcpy(local_buf,export_element->desc[dp->language_type]);
                        strcat(local_buf,tmp_buf);
                    }
                    else
                    {
                        strcpy(tmp_buf,dp->export_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                        p_char = strchr(tmp_buf,':');
                        if(p_char)
                        {
                            p_char++;
                            p_char_end = strchr(p_char,':');
                            if(p_char_end) *p_char_end = '\0';
                            if (dp->language_type==LANGUAGE_ENGLISH)
                            {
                                strcpy(tmp_buf,p_char);
                            }
                            else
                            {
                                p_char = getLCDConfigDesc(p_char);
                                strcpy(tmp_buf, p_char);
                            }
                            strcpy(local_buf,export_element->desc[dp->language_type]);
                            strcat(local_buf," ");
                            strcat(local_buf,tmp_buf);
                        }
                        else sprintf(local_buf,"Test Mode");
                    }
                    // 固定中文组标题
                    strcpy(tmp_buf,dp->export_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                    p_char = strchr(tmp_buf,':');
                    if(p_char) *p_char = '\0';
                    strcpy(chs_buf,export_element->desc[LANGUAGE_CHINESE]);
                    strcat(chs_buf,tmp_buf);
                    // 固定英文组标题
                    strcpy(tmp_buf,dp->export_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                    p_char = strchr(tmp_buf,':');
                    if(p_char)
                    {
                        p_char++;
                        p_char_end = strchr(p_char,':');
                        if(p_char_end) *p_char_end = '\0';
                        strcpy(tmp_buf,p_char);
                        strcpy(eng_buf,export_element->desc[LANGUAGE_ENGLISH]);
                        strcat(eng_buf," ");
                        strcat(eng_buf,tmp_buf);
                    }
                    else sprintf(eng_buf,"Test Mode");
                    break;
                case GSDT_EXTENDED_OUTPUT: // 扩展输出功能
                    strcpy(local_buf,extended_output_str->desc[dp->language_type]);
                    strcpy(chs_buf,extended_output_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,extended_output_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_MATRIX_DESC: // 跳闸矩阵位描述
                    strcpy(local_buf,matrix_element->desc[dp->language_type]);
                    strcpy(chs_buf,matrix_element->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,matrix_element->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_SECTION_MODE_GDWK: // 断面运行方式
                    strcpy(local_buf,section_mode_str->desc[dp->language_type]);
                    strcpy(chs_buf,section_mode_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,section_mode_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_SECTION_DESC_GDWK: // 断面方式描述
                    strcpy(local_buf,section_desc_str->desc[dp->language_type]);
                    strcpy(chs_buf,section_desc_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,section_desc_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_DISTURB_ANA: // 扰动数据模拟量
                case GSDT_DISTURB_BIN: // 扰动数据开关量
                    strcpy(local_buf,disturb_info_list_str->desc[dp->language_type]);
                    strcpy(chs_buf,disturb_info_list_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,disturb_info_list_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_DISTURB_BIN_DBG: // 扰动数据开关量
                    strcpy(local_buf,disturb_info_list_str->desc[dp->language_type]);
                    strcpy(chs_buf,disturb_info_list_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,disturb_info_list_str->desc[LANGUAGE_ENGLISH]);
                    dp->gs_group_info[gin_grp].debug = 1;
                    break;
                case GSDT_EVENT_WITH_DATA: // 带值报告
                    if (ewd_type_flag == (1<<EWD_TYPE_TRP))
                    {
                        strcpy(local_buf,event_with_data_trp_str->desc[dp->language_type]);
                        strcpy(chs_buf,event_with_data_trp_str->desc[LANGUAGE_CHINESE]);
                        strcpy(eng_buf,event_with_data_trp_str->desc[LANGUAGE_ENGLISH]);
                        dp->gs_group_info[gin_grp].ewd = EWD_TYPE_TRP;

                    } 
                    else if (ewd_type_flag == (1<<EWD_TYPE_ALM))
                    {
                        strcpy(local_buf,event_with_data_alm_str->desc[dp->language_type]);
                        strcpy(chs_buf,event_with_data_alm_str->desc[LANGUAGE_CHINESE]);
                        strcpy(eng_buf,event_with_data_alm_str->desc[LANGUAGE_ENGLISH]);
                        dp->gs_group_info[gin_grp].ewd = EWD_TYPE_ALM;
                    } 
                    else if (ewd_type_flag == (1<<EWD_TYPE_CHG))
                    {
                        strcpy(local_buf,event_with_data_chg_str->desc[dp->language_type]);
                        strcpy(chs_buf,event_with_data_chg_str->desc[LANGUAGE_CHINESE]);
                        strcpy(eng_buf,event_with_data_chg_str->desc[LANGUAGE_ENGLISH]);
                        dp->gs_group_info[gin_grp].ewd = EWD_TYPE_CHG;
                    } 
                    else // 假如一个组内类型配置不统一，则该组的组标题为带值报告
                    {
                        strcpy(local_buf,event_with_data_str->desc[dp->language_type]);
                        strcpy(chs_buf,event_with_data_str->desc[LANGUAGE_CHINESE]);
                        strcpy(eng_buf,event_with_data_str->desc[LANGUAGE_ENGLISH]);
                        dp->gs_group_info[gin_grp].ewd = EWD_TYPE_COM;
                    }
                    break;
                case GSDT_EWD_DATA: // 带值报告关联数据
                    strcpy(local_buf,ewd_data_str->desc[dp->language_type]);
                    strcpy(chs_buf,ewd_data_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,ewd_data_str->desc[LANGUAGE_ENGLISH]);
                    break;
                case GSDT_DEVICE_LOGS: // 装置日志
                    strcpy(local_buf,ctrl_rpt_str->desc[dp->language_type]);
                    strcpy(chs_buf,ctrl_rpt_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,ctrl_rpt_str->desc[LANGUAGE_ENGLISH]);
                    dp->gs_group_info[gin_grp].debug = 1;
                    break;
                case GSDT_COMMON_APP: // 通用引用表
                    if( (dp->language_type==LANGUAGE_CHINESE) )
                    {
                        strcpy(local_buf,dp->common_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                        p_char = strchr(local_buf,':');
                        if(p_char) *p_char = '\0';
                        strcat(local_buf,common_chs_str);
                    }
                    else
                    {
                        strcpy(tmp_buf,dp->common_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                        p_char = strchr(tmp_buf,':');
                        if(p_char)
                        {
                            p_char++;
                            p_char_end = strchr(p_char,':');
                            if(p_char_end) *p_char_end = '\0';
                            if (dp->language_type==LANGUAGE_ENGLISH)
                            {
                                strcpy(local_buf,p_char);
                            }
                            else
                            {
                                p_char = getLCDConfigDesc(p_char);
                                strcpy(local_buf, p_char);
                            }
                            strcat(local_buf,common_eng_str);
                        }
                        else sprintf(local_buf,common_eng_str);
                    }
                    
                    // 固定中文组标题
                    strcpy(tmp_buf,dp->common_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                    p_char = strchr(tmp_buf,':');
                    if(p_char) *p_char = '\0';
                    strcpy(chs_buf,tmp_buf);
                    strcat(chs_buf,common_chs_str);
                    // 固定英文组标题
                    strcpy(tmp_buf,dp->common_title_refer_table->item[dp->gs_group_info[gin_grp].group_index-1]);
                    p_char = strchr(tmp_buf,':');
                    if(p_char)
                    {
                        p_char++;
                        p_char_end = strchr(p_char,':');
                        if(p_char_end) *p_char_end = '\0';
                        strcpy(eng_buf,p_char);
                        strcat(eng_buf,common_eng_str);
                    }
                    else sprintf(eng_buf,common_eng_str);
                    
                    // 标题支持宏参数替换
                    replaceDescMacro(dp,local_buf);
                    replaceDescMacro(dp,chs_buf);
                    replaceDescMacro(dp,eng_buf);
                    dp->gs_group_info[gin_grp].debug = 1;
                    break;
                case GSDT_DBG_VER: // 调试接口信息
                    strcpy(local_buf,debug_interface_str->desc[dp->language_type]);
                    strcpy(chs_buf,debug_interface_str->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,debug_interface_str->desc[LANGUAGE_ENGLISH]);
                    dp->gs_group_info[gin_grp].debug = 1;
                    break;
                case GSDT_TELESTEP: // 档位
                    strcpy(local_buf,telestep_element->desc[dp->language_type]);
                    strcpy(chs_buf,telestep_element->desc[LANGUAGE_CHINESE]);
                    strcpy(eng_buf,telestep_element->desc[LANGUAGE_ENGLISH]);
                    break;
                default:
                    break;
            }
            
            dp->gs_data_103[k_start+1].size = strlen(local_buf);
            dp->gs_data_103[k_start+1].num = 0x01;
            strcpy(dp->gs_data_103[k_start+1].value,local_buf);
            // 固定中文描述
            dp->gs_title_chs[gin_grp] = dp->gs_data_103[k_start+1];
            dp->gs_title_chs[gin_grp].size = strlen(chs_buf);
            strcpy(dp->gs_title_chs[gin_grp].value,chs_buf);
            // 固定英文描述
            dp->gs_title_eng[gin_grp] = dp->gs_data_103[k_start+1];
            dp->gs_title_eng[gin_grp].size = strlen(eng_buf);
            strcpy(dp->gs_title_eng[gin_grp].value,eng_buf);
            
            k_start = k;
            // 超出固定分配内存大小
            if (k>GS_DATA_SIZE_MAX)
            {
                PRINT_ERR_IEC103("dp->gs_data_103 overflow, k=%ld, gin_grp=%d!",k,gin_grp);
                return -1;
            }
        }
    }
    
    // 形成各点表文件
    formPCSXXXFile(dp);
    form103ProtocolFile(dp);
    //formCommInfoFile(dp);
    
//    printf("$点表信息如下述\n");
//    for(i=50000;i<k;i++)
//    {
//        printf("dp->gs_data_103[%d].gin=0x%x\n",i,dp->gs_data_103[i].gin);
//    }
    
    
    return 0;
}


//--------------------------------------------------------------------------------
//   Function: fprintfNationalToUtf8
//      Input: WAVE *dp :
//             char const *file_name
//     Output: WAVE *dp
//     Return: int
//Description: 各国语言编码转成UTF-8编码，字符个数限制在MAX_FPRINTF_BUFF_LENGTH=1024内
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   Lidewen     2011-02-16 15:30              creat
//--------------------------------------------------------------------------------
static int fprintfNationalToUtf8(IEC103 *dp, Uint8 language_type, FILE* fp, const char *fmt, ...)
{
#define MAX_FPRINTF_IN_BUFF_LENGTH 1024
#define MAX_FPRINTF_OUT_BUFF_LENGTH 1536                // 考虑汉字在GB码和UTF8编码的空间占用比是2:3
    char tmp_buf[MAX_FPRINTF_IN_BUFF_LENGTH],utf8_str[MAX_FPRINTF_OUT_BUFF_LENGTH];
    int ret_val;
    va_list args;

    va_start(args, fmt);
    ret_val = vsnprintf(tmp_buf, MAX_FPRINTF_IN_BUFF_LENGTH, fmt, args);
    va_end(args);
    
    if((ret_val < 0) || (ret_val >= MAX_FPRINTF_IN_BUFF_LENGTH))
    {
        PRINT_ERR_IEC103("call fail, ret_val = %d", ret_val);
        return NORMAL_ERROR;
    }

    if((dp->language_type==LANGUAGE_CHINESE)||(dp->language_type==LANGUAGE_ENGLISH))
    {
        strcpy(utf8_str, tmp_buf);	    // 中英文不需转换
    }
    else
    {
        if(language_type==LANGUAGE_CHINESE)
        {
            ChineseToUtf8(tmp_buf,utf8_str);	    // 可以通过外部决定强制转换
        }
        else if(dp->sys_to_app.p_devicedesc->language_type==RUSSIAN)
        {
            RussianToUtf8(tmp_buf,utf8_str);	// 俄文转UTF8格式
        }
        else if(dp->sys_to_app.p_devicedesc->language_type==FRENCH)
        {
            FrenchToUtf8(tmp_buf,utf8_str);	    // 法文转UTF8格式
        }
        else if(dp->sys_to_app.p_devicedesc->language_type==SPANISH)
        {
            FrenchToUtf8(tmp_buf,utf8_str);	    // 西文转UTF8格式
        }
        else
        {
            strcpy(utf8_str, tmp_buf);          // 其他转UTF8格式
        }
    }


    if (NULL == fp)
    {
        PRINT_ERR_IEC103("file pointer is null");
        return NORMAL_ERROR;
    }
    else
    {
        fputs(utf8_str,fp);
    }
    return NORMAL_SUCCESS;
}

//--------------------------------PCSXXX.txt------------------------    
int formPCSXXXFile(IEC103 *dp)
{
    FILE *fp;
    int i,j,k,m;
    DESCRIPTION *p_signal_desc;
    Uint8 const lv_utf8_bom[3]  = {0xEF, 0xBB, 0xBF};
    
    //zynq
    //fp = fopen("PCSXXX.txt","w+");
    fp = fopen("comm103_eth.txt","w+");
    if(fp==NULL)
    {
        //PRINT_ERR_IEC103("open PCSXXX.txt failed");
        PRINT_ERR_IEC103("open comm103_eth.txt failed");
        return 0;
    }
    if(dp->language_type==LANGUAGE_OTHER)
    {
        // 写入UTF-8 bom头
        for(i=0;i<3;i++)
        {
            putc(lv_utf8_bom[i],fp);
        }
    }
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[名称]\r\n");
    fprintfNationalToUtf8(dp,dp->language_type,fp,"comm103_eth\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[类型]\r\n");
    fprintfNationalToUtf8(dp,dp->language_type,fp,"%s\r\n",device_type_str->desc[dp->language_type]);

    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[硬压板]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_ENABLE_BI) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[硬压板]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,bi_close_str->desc[dp->language_type],bi_open_str->desc[dp->language_type]);
                }
            }
        }
    }


    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥信]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_BINARY) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥信]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,bin_close_str->desc[dp->language_type],bin_open_str->desc[dp->language_type]);
                }
            }
        }
    }

    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥测]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_TELEMETER) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥测]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,%s,5,,\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,dp->gs_data_103[i-1].value);
                }
            }
        }
    }
    
    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥控]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_TELECTRL) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥控]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,ctrl_close_str->desc[dp->language_type],ctrl_trip_str->desc[dp->language_type]);
                }
            }
        }
    }
    
    // 接地试跳
    if(dp->test_op_zpg_refer_table->num)
    {
        fprintf(fp,"\r\n");
        fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥控]\r\n");
        k=0;
        m=0;
        for(j=0;j<GS_DATA_GROUP_MAX;j++)
        {
            if ((dp->gs_group_info[j].type == GSDT_TEST_OP) && (dp->gs_group_info[j].valid == 1))
            {
                if (m)
                {
                    fprintf(fp,"\r\n");
                    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥控]\r\n");
                }
                k=0;
                m++;
                for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
                {
                    if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                    {
                        fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                        ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,ctrl_close_str->desc[dp->language_type],ctrl_trip_str->desc[dp->language_type]);
                    }
                }
            }
        }
    }

    // 软压板遥控组
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_ENABLE_VBI) && (dp->gs_group_info[j].valid == 1))
        {
            fprintf(fp,"\r\n");
            fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥控]\r\n");
            k=0;
            
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    // PCSXXX遥控列表中不显示远方控制那三个软压板
                    if ((dp->gs_data_103[i].gin==dp->remote_control_setno_gin)||(dp->gs_data_103[i].gin==dp->remote_control_vlink_gin)||(dp->gs_data_103[i].gin==dp->remote_modify_set_gin))
                    {
                        continue;
                    }
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,vbi_close_str->desc[dp->language_type],vbi_open_str->desc[dp->language_type]);
                }
            }
        }
    }
    
    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥调]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_TELEREGULATE) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥调]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,,\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value);
                }
            }
        }
    }

    // 遥脉
    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥脉]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_TELEPLUSE) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥脉]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    p_signal_desc = dp->telepulse_description[dp->gs_data_attr[dp->gs_data_103[i].gin].index];
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,%s,5,,\n"
                        ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,p_signal_desc->unit);
                }
            }
        }
    }

    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[档位]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_TELESTEP) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[档位]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,%s,5,,\r\n"
                        ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,dp->gs_data_103[i-1].value);
                }
            }
        }
    }
    
    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[动作元件]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_TRIP) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[动作元件]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,trip_act_str->desc[dp->language_type],trip_rec_str->desc[dp->language_type]);
                }
            }
        }
    }

    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[运行告警]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_SELFSUPERV) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[运行告警]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,supv_alm_str->desc[dp->language_type],supv_inalm_str->desc[dp->language_type]);
                }
            }
        }
    }

    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[保护测量]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_MEASURE) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[保护测量]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,%s,5,,\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,dp->gs_data_103[i-1].value);
                }
            }
        }
    }

    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[故障信息]\r\n");
    k=0;
    m=0;
    for(j=0;j<GS_DATA_GROUP_MAX;j++)
    {
        if ((dp->gs_group_info[j].type == GSDT_FAULTINFO) && (dp->gs_group_info[j].valid == 1))
        {
            if (m)
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[故障信息]\r\n");
            }
            k=0;
            m++;
            for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
            {
                if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                {
                    fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,%s,5,,\r\n"
                    ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,dp->gs_data_103[i-1].value);
                }
            }
        }
    }

    if (dp->ewd_ctrl_num > 0)
    {
        for(j=0;j<GS_DATA_GROUP_MAX;j++)
        {
            if ((dp->gs_group_info[j].type == GSDT_EVENT_WITH_DATA) && (dp->gs_group_info[j].valid == 1))
            {
                fprintf(fp,"\r\n");
                if (dp->gs_group_info[j].ewd == EWD_TYPE_TRP)
                {
                    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[动作元件带值报告]\r\n");
                } 
                else if (dp->gs_group_info[j].ewd == EWD_TYPE_ALM)
                {
                    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[运行告警带值报告]\r\n");
                } 
                else if (dp->gs_group_info[j].ewd == EWD_TYPE_CHG)
                {
                    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[遥信带值报告]\r\n");
                }
                else
                {
                    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[带值报告]\r\n");
                }
                k=0;
                m++;
                for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
                {
                    if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                    {
                        fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,,5,%s,%s\r\n"
                            ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,ewd_open_str->desc[dp->language_type],ewd_close_str->desc[dp->language_type]);
                    }
                }
            }
        }
    }

    if (dp->ewd_data_ctrl_num > 0)
    {
        for(j=0;j<GS_DATA_GROUP_MAX;j++)
        {
            if ((dp->gs_group_info[j].type == GSDT_EWD_DATA) && (dp->gs_group_info[j].valid == 1))
            {
                fprintf(fp,"\r\n");
                fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[关联数据]\r\n");
                k=0;
                m++;
                for(i=dp->gs_group_info[j].gs_start_index;i<dp->gs_group_info[j].gs_end_index;i++)
                {
                    if((dp->gs_data_103[i].kod==0x0a)&&MSB(dp->gs_data_103[i].gin))
                    {
                        fprintfNationalToUtf8(dp,dp->language_type,fp,"%d,%d,%d,%s,%s,5,,\r\n"
                            ,(int)++k,LSB(dp->gs_data_103[i].gin),MSB(dp->gs_data_103[i].gin),dp->gs_data_103[i].value,dp->gs_data_103[i-1].value);
                    }
                }
            }
        }
    }
    
    
    fprintf(fp,"\r\n");
    fprintfNationalToUtf8(dp,LANGUAGE_CHINESE,fp,"[特殊遥信]\r\n");
    fprintfNationalToUtf8(dp,dp->language_type,fp,"1,255,1,%s1,,5,%s,%s\r\n",net_stat_str->desc[dp->language_type],net_close_str->desc[dp->language_type],net_open_str->desc[dp->language_type]);
    fprintfNationalToUtf8(dp,dp->language_type,fp,"2,255,2,%s2,,5,%s,%s\r\n",net_stat_str->desc[dp->language_type],net_close_str->desc[dp->language_type],net_open_str->desc[dp->language_type]);

    fprintf(fp,"\r\n\r\n\r\n\r\n");
    
    fclose(fp);

    return 0;
}

int output103FunInf(IEC103 *dp, FILE *fp, int refer_table_num, DESCRIPTION **p_signal_desc, Uint8 *p_ctrl_value, Uint8 *p_fun_value, Uint8 *p_inf_value)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    

    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
//    const unsigned char pos_end=113;     // 末端打印位置
    
    char *buf_ptr,*local_desc_str;
    char line_buf[256],str_buf[256];
    int i,j,item_no,desc_len;
    
    item_no = 0;    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    for (i=0;i<refer_table_num;i++)
    {
        if(p_ctrl_value[i] == 0) continue;
        local_desc_str = descDesc(p_signal_desc[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        
        item_no++;
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            if(item_no<1000)
            {
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            }
            else
            {
                for(j=0; j<4; j++) buf_ptr[j] = str_buf[j];
            }
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", p_fun_value[i]);
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", p_inf_value[i]);
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            if(item_no<1000)
            {
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            }
            else
            {
                for(j=0; j<4; j++) buf_ptr[j] = str_buf[j];
            }
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", p_fun_value[i]);
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", p_inf_value[i]);
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }
    
    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);

    
    return 0;
}

const char thailand_set_grp[] = {SETGRP1_INF,SETGRP2_INF,SETGRP3_INF,SETGRP4_INF};
int output103MoniblkFunInf(IEC103 *dp,FILE *fp, Uint8 moniblk_flag)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    

    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
//    const unsigned char pos_end=113;     // 末端打印位置
    
    char *buf_ptr;
    char line_buf[256],str_buf[256];
    Uint32 i;
    int j,desc_len;
     
    if(moniblk_flag == 1)
    {
        memcpy(line_buf, line_content, strlen(line_content));   // 更新数据行字符串缓存
        line_buf[strlen(line_content)] = '\0';
    
        sprintf(str_buf, "%03d", 1);
        buf_ptr = line_buf + pos1_no;
        for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
        
        desc_len = strlen(block_comm_str->desc[dp->language_type]);
        buf_ptr = line_buf + pos1_name;
        for(j=0; j<desc_len; j++) buf_ptr[j] = block_comm_str->desc[dp->language_type][j];
        
        sprintf(str_buf, "%03d", dp->main_function_type);
        buf_ptr = line_buf + pos1_fun;
        for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
                            
        sprintf(str_buf, "%03d", dp->mon_block_inf);
        buf_ptr = line_buf + pos1_inf;
        for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
        
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 打印数据行字符串
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    }
    else if(moniblk_flag == 2)          //信号复归点号
    {
        memcpy(line_buf, line_content, strlen(line_content));   // 更新数据行字符串缓存
        line_buf[strlen(line_content)] = '\0';
    
        sprintf(str_buf, "%03d", 1);
        buf_ptr = line_buf + pos1_no;
        for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
        
        desc_len = strlen(signal_rst_str->desc[dp->language_type]);
        buf_ptr = line_buf + pos1_name;
        for(j=0; j<desc_len; j++) buf_ptr[j] = signal_rst_str->desc[dp->language_type][j];
        
        sprintf(str_buf, "%03d", dp->main_function_type);
        buf_ptr = line_buf + pos1_fun;
        for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
        
        sprintf(str_buf, "%03d", COMM_RST_INF);
        buf_ptr = line_buf + pos1_inf;
        for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
        
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 打印数据行字符串
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    }
    else                                //泰国103定值区号点号
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
        for (i=0;i<4;i++)
        {
            if (i%2 == 0)
            {             
                memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
                line_buf[strlen(line_content)] = '\0';   

                sprintf(str_buf, "%03ld", i+1);
                buf_ptr = line_buf + pos1_no;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

                desc_len = strlen(setting_grp_no->desc[dp->language_type]);
                buf_ptr = line_buf + pos1_name;
                for(j=0; j<desc_len; j++) buf_ptr[j] = setting_grp_no->desc[dp->language_type][j];
                buf_ptr[desc_len] = i + '1';

                sprintf(str_buf, "%03d", dp->main_function_type);
                buf_ptr = line_buf + pos1_fun;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

                sprintf(str_buf, "%03d", thailand_set_grp[i]);
                buf_ptr = line_buf + pos1_inf;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];   
            }
            else
            {
                sprintf(str_buf, "%03ld", i+1);
                buf_ptr = line_buf + pos2_no;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

                desc_len = strlen(setting_grp_no->desc[dp->language_type]);
                buf_ptr = line_buf + pos2_name;
                for(j=0; j<desc_len; j++) buf_ptr[j] = setting_grp_no->desc[dp->language_type][j];
                buf_ptr[desc_len] = i + '1';

                sprintf(str_buf, "%03d", dp->main_function_type);
                buf_ptr = line_buf + pos2_fun;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

                sprintf(str_buf, "%03d", thailand_set_grp[i]);
                buf_ptr = line_buf + pos2_inf;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];   

                fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 第二列处理结束打印数据行字符串                
            }
        }
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);

    }
    
    return 0;
}

int output103Acc(IEC103 *dp,FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :              |     |                                  :              |\n";    

    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_acc=47;     // ACC的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_acc=103;    // ACC的打印位置2
    
    char *buf_ptr,*local_desc_str;
    char line_buf[256],str_buf[256],acc_no;
    int i,j,item_no,desc_len;
    
    item_no = 0;
    acc_no = 0;

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    for (i=0; i<dp->wave_inst_user_refer_table->num; i++)
    {
        if (dp->p_wave_analog_ctrl_value[i] == 0) continue;
        
        local_desc_str = descDesc(dp->wave_analog_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        
        acc_no = dp->acc_number[item_no];
        
        item_no++;
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", acc_no);
            buf_ptr = line_buf + pos1_acc;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];                
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];

            sprintf(str_buf, "%03d", acc_no);
            buf_ptr = line_buf + pos2_acc;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j]; 

            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 第二列处理结束打印数据行字符串                
        }
		
        if(item_no>=254)
        {
			item_no = 0;
            break;
        }
    }
    
    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }
    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    return 0;
}

int output103GSGroup(IEC103 *dp, FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :              |     |                                  :              |\n";    

    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_grpno=47;   // 组号的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_grpno=103;  // 组号的打印位置2
    
    char *buf_ptr;
    char line_buf[256],str_buf[256],group_no;
    Uint32 gs_data_index;
    int k,j,item_no,desc_len;
    
    item_no = 0;    

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);

    for(k=0; k<GS_DATA_GROUP_MAX; k++)
    {
        if ((dp->gs_group_info[k].used==0) || (dp->gs_group_info[k].valid==0) || (dp->gs_group_info[k].debug)) continue;
        
        gs_data_index = dp->gs_group_info[k].gs_start_index + 1;
        
        if (dp->gs_data_103[gs_data_index].kod == 0x0a)     // 输出描述信息
        {
            item_no++;
    
            desc_len = dp->gs_data_103[gs_data_index].num*dp->gs_data_103[gs_data_index].size;
            if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
            group_no = LSB(dp->gs_data_103[gs_data_index].gin);
    
            if (item_no&0x1)
            {
                memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
                line_buf[strlen(line_content)] = '\0';
                
                sprintf(str_buf, "%03d", item_no);
                buf_ptr = line_buf + pos1_no;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
                
                buf_ptr = line_buf + pos1_name;
                for(j=0; j<desc_len; j++) buf_ptr[j] = dp->gs_data_103[gs_data_index].value[j];
                
                sprintf(str_buf, "%03d", group_no);
                buf_ptr = line_buf + pos1_grpno;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];                
            }
            else
            {
                sprintf(str_buf, "%03d", item_no);
                buf_ptr = line_buf + pos2_no;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
                
                buf_ptr = line_buf + pos2_name;
                for(j=0; j<desc_len; j++) buf_ptr[j] = dp->gs_data_103[gs_data_index].value[j];

                sprintf(str_buf, "%03d", group_no);
                buf_ptr = line_buf + pos2_grpno;
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j]; 

                fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 第二列处理结束打印数据行字符串
            }
        }        
    }
    
    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }
    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);    
    
    return 0;
}

int outputYaoC103FunInf(IEC103 *dp,FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    
    
    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
    //    const unsigned char pos_end=113;     // 末端打印位置
    
    char *buf_ptr;
    char *local_desc_str;
    char line_buf[256],str_buf[256];
    int i,j,item_no,desc_len,fun_flag=0;
    
    item_no = 0;    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);

    for (i=0;i<dp->telemeter_refer_table->num;i++)                  // 遍历看是否需要使用默认点号，此处的策略是只识别第一个有效条目的点号，不考虑其他情况
    {
        if(dp->p_telemeter_ctrl_value[i] == 0) continue;
        if(dp->p_telemeter_fun_value[i])
        {
            fun_flag = 1;
        }
        else
        {
            fun_flag = 0;
        }
        break;
    }
    
    for (i=0;i<dp->telemeter_refer_table->num;i++)
    {
        if(dp->p_telemeter_ctrl_value[i] == 0) continue;
        local_desc_str = descDesc(dp->telemeter_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        item_no++;
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            if(item_no<1000)
            {
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            }
            else
            {
                for(j=0; j<4; j++) buf_ptr[j] = str_buf[j];
            }
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telemeter_fun_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x01+(item_no-1+0x5c)/256)&0xff);
            }
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telemeter_inf_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x5c+item_no-1)&0xff);
            }
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            if(item_no<1000)
            {
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            }
            else
            {
                for(j=0; j<4; j++) buf_ptr[j] = str_buf[j];
            }
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telemeter_fun_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x01+(item_no-1+0x5c)/256)&0xff);
            }
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telemeter_inf_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x5c+item_no-1)&0xff);
            }
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }
    
    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    return 0;
}

int outputYaoK103FunInf(IEC103 *dp,FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    
    
    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
    //    const unsigned char pos_end=113;     // 末端打印位置
    
    char *buf_ptr;
    char line_buf[256],str_buf[256];
    int i,j,item_no,desc_len;
    char *local_desc_str;
    
    item_no = 0;    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    for (i=0; i<dp->telectrl_refer_table->num; i++)
    {
        if (dp->p_telectrl_ctrl_value[i] == 0) continue;
        if (dp->p_telectrl_fun_value[i] == 0) continue;
        
        local_desc_str = descDesc(dp->telectrl_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        item_no++;            
            
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            if(item_no<1000)
            {
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            }
            else
            {
                for(j=0; j<4; j++) buf_ptr[j] = str_buf[j];
            }
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_fun_value[i]);
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_inf_value[i]);
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            if(item_no<1000)
            {
                for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            }
            else
            {
                for(j=0; j<4; j++) buf_ptr[j] = str_buf[j];
            }
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_fun_value[i]);
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_inf_value[i]);
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }
    
    for (i=0; i<dp->telectrl_virtual_link_refer_table->num; i++)
    {
        if (dp->p_telectrl_virtual_link_ctrl_value[i] == 0) continue;
        if (dp->p_telectrl_virtual_link_fun_value[i] == 0) continue;
        
        local_desc_str = descDesc(dp->telectrl_virtual_link_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        item_no++;            
        
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_virtual_link_fun_value[i]);
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_virtual_link_inf_value[i]);
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_virtual_link_fun_value[i]);
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", dp->p_telectrl_virtual_link_inf_value[i]);
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }

    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    return 0;
}

int outputZpg103FunInf(IEC103 *dp,FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    
    
    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
    //    const unsigned char pos_end=113;     // 末端打印位置
    
    char *buf_ptr;
    char line_buf[256],str_buf[256];
    int i,j,item_no,desc_len;
    char *local_desc_str;
    
    item_no = 0;    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    for (i=0; i<dp->test_op_zpg_refer_table->num; i++)
    {
        if (dp->p_test_op_zpg_ctrl_value[i] == 0) continue;
        if (dp->p_test_op_zpg_fun_value[i] == 0) continue;
        
        local_desc_str = descDesc(dp->test_op_zpg_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        item_no++;            
        
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", dp->p_test_op_zpg_fun_value[i]);
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", dp->p_test_op_zpg_inf_value[i]);
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            sprintf(str_buf, "%03d", dp->p_test_op_zpg_fun_value[i]);
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            sprintf(str_buf, "%03d", dp->p_test_op_zpg_inf_value[i]);
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
                fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }
    
    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    return 0;
}

int outputYaoM103FunInf(IEC103 *dp,FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    
    
    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
    //    const unsigned char pos_end=113;     // 末端打印位置
    
    char *buf_ptr;
    char *local_desc_str;
    char line_buf[256],str_buf[256];
    int i,j,item_no,desc_len,fun_flag=0;
    
    item_no = 0;    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    for (i=0;i<dp->telepulse_refer_table->num;i++)                  // 遍历看是否需要使用默认点号，此处的策略是只识别第一个有效条目的点号，不考虑其他情况
    {
        if(dp->p_telepulse_ctrl_value[i] == 0) continue;
        if(dp->p_telepulse_fun_value[i])
        {
            fun_flag = 1;
        } 
        else
        {
            fun_flag = 0;
        }
        break;
    }

    for (i=0;i<dp->telepulse_refer_table->num;i++)
    {
        if(dp->p_telepulse_ctrl_value[i] == 0) continue;
        local_desc_str = descDesc(dp->telepulse_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        item_no++;
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';
            
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telepulse_fun_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x01+(item_no-1+6)/256)&0xff);
            }
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telepulse_inf_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x06+item_no-1)&0xff);
            }
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telepulse_fun_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x01+(item_no-1+6)/256)&0xff);
            }
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            if(fun_flag)
            {
                sprintf(str_buf, "%03d", dp->p_telepulse_inf_value[i]);
            } 
            else
            {
                sprintf(str_buf, "%03d", (0x06+item_no-1)&0xff);
            }
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];
            
            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }
    
    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
    
    return 0;
}

int outputStep103FunInf(IEC103 *dp,FILE *fp)
{
    const char *line_tab     = "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    const char *line_content = "|     |                                  :      --      |     |                                  :      --      |\n";    

    const unsigned char pos1_no=2;       // 序号的打印位置1
    const unsigned char pos1_name=9;     // 名称的打印位置1
    const unsigned char pos1_fun=44;     // FUN的打印位置1
    const unsigned char pos1_inf=51;     // INF的打印位置1
    const unsigned char pos2_no=58;      // 序号的打印位置2
    const unsigned char pos2_name=65;    // 名称的打印位置2
    const unsigned char pos2_fun=100;    // FUN的打印位置2
    const unsigned char pos2_inf=107;    // INF的打印位置2
    //    const unsigned char pos_end=113;     // 末端打印位置

    char *buf_ptr;
    char *local_desc_str;
    char line_buf[256],str_buf[256];
    int i,j,item_no,desc_len;

    item_no = 0;    
    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);

    for (i=0;i<dp->telestep_refer_table->num;i++)
    {
        if(dp->p_telestep_ctrl_value[i] == 0) continue;
        local_desc_str = descDesc(dp->telestep_description[i],dp->language_type);
        if(local_desc_str==NULL)
        {
            PRINT_ERR_IEC103("descDesc failed");
            return -1;
        }
        desc_len = strlen(local_desc_str);
        if (desc_len > 32) desc_len = 32;                           // 控制描述字符长度上限
        item_no++;
        if (item_no&0x1)
        {
            memcpy(line_buf, line_content, strlen(line_content));   // 处理第一列前更新数据行字符串缓存
            line_buf[strlen(line_content)] = '\0';

            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos1_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

            buf_ptr = line_buf + pos1_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];

            sprintf(str_buf, "%03d", dp->p_telestep_fun_value[i]);
            buf_ptr = line_buf + pos1_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

            sprintf(str_buf, "%03d", dp->p_telestep_inf_value[i]);
            buf_ptr = line_buf + pos1_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];  
        }
        else
        {
            sprintf(str_buf, "%03d", item_no);
            buf_ptr = line_buf + pos2_no;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

            buf_ptr = line_buf + pos2_name;
            for(j=0; j<desc_len; j++) buf_ptr[j] = local_desc_str[j];

            sprintf(str_buf, "%03d", dp->p_telestep_fun_value[i]);
            buf_ptr = line_buf + pos2_fun;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

            sprintf(str_buf, "%03d", dp->p_telestep_inf_value[i]);
            buf_ptr = line_buf + pos2_inf;
            for(j=0; j<3; j++) buf_ptr[j] = str_buf[j];

            fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 第二列处理结束打印数据行字符串
        }
    }

    if (item_no&0x1)
    {
        fprintfNationalToUtf8(dp,dp->language_type,fp,"%s", line_buf);      // 最后一行仅有第一列时补打数据行字符串
    }

    fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);

    return 0;
}

int tabAddDesc(char *fv_ptr_dest, Uint8 fv_length, char *fv_ptr_src)
{
    Uint8  lv_str_length;

    lv_str_length = strlen(fv_ptr_src);
    if (lv_str_length > fv_length)//字符串长度太长则不拷贝
    {
        PRINT_ERR_IEC103("Description (%s) is too long, shouldn't more than %d!", fv_ptr_src,fv_length);
        return -1;
    }

    //居中拷贝
    fv_ptr_dest += ((fv_length - lv_str_length) >> 1);
    memcpy(fv_ptr_dest, fv_ptr_src, lv_str_length);

    return 0;
}

int output103GSDataHeader(IEC103 *dp, FILE *fp, Uint8 grp_index)
{
    Uint32 i,start,end;
    Uint16 j,first_gin,item_num;
    Uint8 desc_len,readonly_flag,multizone_flag;
    char grp_name[65];
    LANGUAGE_NODE *p_type_str;
    
    item_num = 0;
    start = dp->gs_group_info[grp_index].gs_start_index;
    end = start+16;
    first_gin = dp->gs_data_103[start].gin;
    for(i=start; i<end; i++)
    {
        if (dp->gs_data_103[i].gin != first_gin) break;
        
        if (dp->gs_data_103[i].kod == 0x01)     // 实际值属性获取GDD信息
        {
            item_num = dp->gs_data_103[i].value[0];
            
            if (dp->gs_group_info[grp_index].type == GSDT_DISTURB_ANA)      // 扰动数据模拟量组包含了调试级模拟量因而需要特殊处理 
            {
                item_num = (dp->wave_inst_user_ctrl_num > 254) ? 255 : (dp->wave_inst_user_ctrl_num+1);    
            }
        }
        else if (dp->gs_data_103[i].kod == 0x0a)     // 输出描述信息
        {
            desc_len = dp->gs_data_103[i].num*dp->gs_data_103[i].size;
            if (desc_len > NAME_STRING_LEN) desc_len = NAME_STRING_LEN;        // 控制描述字符长度上限
            for(j=0; j<desc_len; j++) grp_name[j] = dp->gs_data_103[i].value[j];
            grp_name[desc_len] = '\0';
        }
    }
    if(i == end) return NORMAL_ERROR;
        
    switch(dp->gs_group_info[grp_index].type)
    {
        case GSDT_UNDEF:
            p_type_str = undef_element;
            break;
        case GSDT_TRIP:
            p_type_str = trip_element_str;
            break;
        case GSDT_SELFSUPERV:
            p_type_str = device_selfsupverv;
            break;
        case GSDT_BINARY:
        case GSDT_ENABLE_BI:
            p_type_str = binchg_element;
            break;
        case GSDT_TELEMETER:
            p_type_str = telemeter_element;
            break;
        case GSDT_TELECTRL:
            p_type_str = telectrl_element;
            break;
        case GSDT_TELEREGULATE:
            p_type_str = teleregulate_element;
            break;
        case GSDT_TELESTEP:
            p_type_str = telestep_element;
            break;
        case GSDT_ENABLE_VBI:
            p_type_str = virtual_enable_bi_str;
            break;
        case GSDT_MEASURE:
            p_type_str = measure_element;
            break;
        case GSDT_SETTING:
            p_type_str = setting_element;
            break;
        case GSDT_PARAMETER:
            p_type_str = parameter_element;
            break;
        case GSDT_FAULTINFO:
            p_type_str = fault_info_str;
            break;
        case GSDT_SETTING_GROUP:
            p_type_str = setting_grp_no;
            break;
        case GSDT_DISTURB_ANA:
            p_type_str = disturb_info_analog_str;
            break;
        case GSDT_DISTURB_BIN:
//        case GSDT_DISTURB_BIN_DBG:
            p_type_str = disturb_info_bin_str;
            break;
        case GSDT_EXPORT:
            p_type_str = export_element;
            break;
        case GSDT_EQUIP_DESC: 
            p_type_str = equip_desc_str;
            break;
        case GSDT_EXTENDED_OUTPUT: 
            p_type_str = extended_output_str;
            break;
        case GSDT_TELEPLUSE: 
            p_type_str = teleplus_element;
            break;
        case GSDT_TEST_OP: 
            p_type_str = test_op_zgp_element;
            break;
        case GSDT_TEST_ZPG: 
            p_type_str = test_zpg_element;
            break;
        case GSDT_EVENT_WITH_DATA: 
            {
                if (dp->gs_group_info[grp_index].ewd == EWD_TYPE_TRP)
                {
                    p_type_str = event_with_data_trp_str;
                } 
                else if (dp->gs_group_info[grp_index].ewd == EWD_TYPE_ALM)
                {
                    p_type_str = event_with_data_alm_str;
                } 
                else if (dp->gs_group_info[grp_index].ewd == EWD_TYPE_CHG)
                {
                    p_type_str = event_with_data_chg_str;
                } 
                else
                {
                    p_type_str = event_with_data_str;
                }
            }
            break;
        case GSDT_EWD_DATA: 
            p_type_str = ewd_data_str;
            break;
        default:
            p_type_str = undef_element;
            break;            
    }
            
    fprintfNationalToUtf8(dp,dp->language_type,fp,"[");
    fprintfNationalToUtf8(dp,dp->language_type,fp,"NAME=%s NUM=%d TYPE=%s"
                ,grp_name
                ,item_num
                ,p_type_str->desc[dp->language_type]);
    
    if ((dp->gs_group_info[grp_index].type == GSDT_SETTING)
     || (dp->gs_group_info[grp_index].type == GSDT_PARAMETER))
//     || (dp->gs_group_info[grp_index].type == GSDT_ENABLE_VBI))    
    {
        if (dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[grp_index].group_index].multi_set & 0x01)        // 判断定值组是否为多区
        {
            multizone_flag = 1;
        }
        else
        {
            multizone_flag = 0;
        }
        
//        if (dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[grp_index].group_index].multi_set & 0x02)        // 判断定值组变化是否复位DSP，目前被徐东方屏蔽，暂时不用
//        {
//            reset_flag = 1;
//        }
//        else
//        {
//            reset_flag = 0;
//        }
        
        if (dp->sys_to_app.p_settinggrps->group[dp->gs_group_info[grp_index].group_index].multi_set & 0x04)        // 判断定值组是否被远方通讯修改
        {
            readonly_flag = 0;
        }
        else
        {
            readonly_flag = 1;
        }
        
        fprintfNationalToUtf8(dp,dp->language_type,fp," READONLY=%d MULTIZONE=%d"
                    ,readonly_flag
                    ,multizone_flag);
    }    
    
    fprintfNationalToUtf8(dp,dp->language_type,fp,"]\n");
    
    return NORMAL_SUCCESS;
}

int output103GSData(IEC103 *dp, FILE *fp)
{
    char line_tab_gs_data[MAX_LANGUAGE_TYPE_NUM][128] = 
                              {"| GIN  |              描述              | 单位 |类型|宽度|数目|精度|                |                |            |\n",
                               "| GIN  |           Description          | Unit |Type|Size|Num |Prec|                |                |            |\n",
                               "| GIN  |           Description          | Unit |Type|Size|Num |Prec|                |                |            |\n"};
    const char *line_content = "|      |                                |      |    |    |    |    |                |                |            |\n"; 
    const char *line_tab     = "*------*--------------------------------*------*----*----*----*----*----------------*----------------*------------*\n";
 

    const unsigned char pos_gin=1;        // GIN的打印位置
    const unsigned char pos_name=9;       // 名称的打印位置
    const unsigned char pos_unit=41;      // 单位的打印位置
    const unsigned char pos_type=48;      // 类型的打印位置
    const unsigned char pos_size=53;      // 宽度的打印位置
    const unsigned char pos_num=58;       // 数目的打印位置
    const unsigned char pos_prec=63;      // 精度的打印位置
    const unsigned char pos_info1=68;     // 信息1的打印位置
    const unsigned char pos_info2=85;     // 信息2的打印位置
    const unsigned char pos_info3=102;    // 信息3的打印位置
    
    const unsigned char width_desc=31;    // 描述的宽度上限
    const unsigned char width_unit=6;     // 单位的宽度上限
    const unsigned char width_type=4;     // 类型的宽度上限
    const unsigned char width_size=4;     // 宽度的宽度上限
    const unsigned char width_num=4;      // 数目的宽度上限
    const unsigned char width_prec=4;     // 精度的宽度上限
    const unsigned char width_info1=16;   // 信息1的宽度上限
    const unsigned char width_info2=16;   // 信息2的宽度上限
    const unsigned char width_info3=12;   // 信息3的宽度上限
    
    char *buf_ptr,gdd_type=0,info_flag=0; // 消除cgel not used告警
    char line_buf[256],gin_str[10],unit_str[10],prec_str[10],format_str[10],type_str[10],size_str[10],num_str[10],info1_str[32],info2_str[32],info3_str[32];
    Uint32 i;
    IN_VALUE info1,info2,info3;
    int k,j,m,desc_len,curr_gin,wave_inst_user_ctrl_count;
    
    curr_gin = 0xffff;
    //gs_group_no = 0xff; // 消除cgel not used告警
    wave_inst_user_ctrl_count = 0;
    for(m=0;m<10;m++)
    {
        gin_str[m] = 0;      // 初始化gin_str字符串
    }
    
    for(m=0;m<MAX_LANGUAGE_TYPE_NUM;m++)
    {
        tabAddDesc(&line_tab_gs_data[m][pos_name], width_desc, description_str->desc[m]);
    }
    
    for(k=0; k<GS_DATA_GROUP_MAX; k++)
    {
        if ((dp->gs_group_info[k].used==0) || (dp->gs_group_info[k].valid==0) || (dp->gs_group_info[k].debug)) continue;
        
        output103GSDataHeader(dp, fp, k);
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
        
        memcpy(line_buf, line_tab_gs_data[dp->language_type], strlen(line_tab_gs_data[dp->language_type]));
        line_buf[strlen(line_tab_gs_data[dp->language_type])] = '\0';
                        
        switch(dp->gs_group_info[k].type)
        {
            case GSDT_TRIP:
            case GSDT_SELFSUPERV:
            case GSDT_BINARY:
            case GSDT_ENABLE_BI:
            case GSDT_DISTURB_BIN:
            case GSDT_EVENT_WITH_DATA:
//            case GSDT_DISTURB_BIN_DBG:
                tabAddDesc(&line_buf[pos_info1], width_info1, fun_code_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info2], width_info2, inf_code_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info3], width_info3, reserve_str->desc[dp->language_type]);
                break;
                            
            case GSDT_SETTING:
            case GSDT_PARAMETER:
            case GSDT_ENABLE_VBI:
            case GSDT_SETTING_GROUP:
                tabAddDesc(&line_buf[pos_info1], width_info1, min_value_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info2], width_info2, max_value_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info3], width_info3, step_value_str->desc[dp->language_type]);
                break;
                
            case GSDT_DISTURB_ANA:
                tabAddDesc(&line_buf[pos_info1], width_info1, acc_value_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info2], width_info2, reserve_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info3], width_info3, reserve_str->desc[dp->language_type]); 
                break;
                                
            default:
                tabAddDesc(&line_buf[pos_info1], width_info1, reserve_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info2], width_info2, reserve_str->desc[dp->language_type]);
                tabAddDesc(&line_buf[pos_info3], width_info3, reserve_str->desc[dp->language_type]);
                break;
        }
        fprintfNationalToUtf8(dp,dp->language_type,fp, "%s", line_buf);
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
        
        for(i=dp->gs_group_info[k].gs_start_index; i<dp->gs_group_info[k].gs_end_index; i++)
        {
            if (curr_gin != dp->gs_data_103[i].gin)
            {
                curr_gin = dp->gs_data_103[i].gin;
                //gs_group_no = LSB(curr_gin); // 消除cgel not used告警
                
                sprintf(gin_str, "0x%04X", curr_gin);
                unit_str[0] = '\0';
                prec_str[0] = '\0';
                format_str[0] = '\0';
                type_str[0] = '\0';
                size_str[0] = '\0';
                num_str[0] = '\0';
                info1_str[0] = '\0';
                info2_str[0] = '\0';
                info3_str[0] = '\0';
                info_flag = 0;
                gdd_type = 0;
            }
            
            if (dp->gs_data_103[i].kod == 0x01)     // 实际值属性获取GDD信息
            {
                gdd_type = dp->gs_data_103[i].type;
                
                sprintf(type_str, "%d", dp->gs_data_103[i].type);
                sprintf(size_str, "%d", dp->gs_data_103[i].size);
                sprintf(num_str, "%d", dp->gs_data_103[i].num);
                
                if ((dp->gs_group_info[k].type == GSDT_DISTURB_ANA) && (curr_gin&0xff00))
                {
                    info_flag = 0x01;
                    sprintf(info1_str, "%03d", dp->gs_data_103[i].value[0]);
                }
            }
            else if (dp->gs_data_103[i].kod == 0x03)     // 量程属性
            {
                if (dp->gs_data_103[i].attr&0x01)
                {
                    continue;
                }
                info_flag = 0x07;
                
                info1.l_value = 0;
                info2.l_value = 0;
                info3.l_value = 0;
                
                switch(dp->gs_data_103[i].type)
                {
                    case 0x02:                              // 二进制位串
                        if(dp->gs_data_103[i].size == 1)
                        {
                            info1.l_value = 0x01;
                            info2.l_value = 0xff;
                            info3.l_value = 0x01;
                        }
                        else if(dp->gs_data_103[i].size == 2)
                        {
                            info1.l_value = 0x01;
                            info2.l_value = 0xffff;
                            info3.l_value = 0x01;
                        }
                        else if(dp->gs_data_103[i].size == 4)
                        {
                            info1.l_value = 0x01;
                            info2.l_value = 0xffffffff;
                            info3.l_value = 0x01;
                        }
                        break;
                    case 0x04:                              // 有符号整数
                        for(j=0;j<dp->gs_data_103[i].size;j++)
                            info1.l_value |= dp->gs_data_103[i].value[j]<<(j*8);
                            
                        // 符号扩展
                        if ((j > 0) && (0 != (dp->gs_data_103[i].value[j - 1] & 0x80)))
                        {
                            for (; j < sizeof(info1.l_value); j++)
                            {
                                info1.l_value |= 0xff << (j * 8);
                            }
                        }
                        
                        for(j=0;j<dp->gs_data_103[i].size;j++)
                            info2.l_value |= dp->gs_data_103[i].value[j+dp->gs_data_103[i].size]<<(j*8);
                        // 符号扩展
                        if ((j > 0) && (0 != (dp->gs_data_103[i].value[j + dp->gs_data_103[i].size - 1] & 0x80)))
                        {
                            for (; j < sizeof(info2.l_value); j++)
                            {
                                info2.l_value |= 0xff << (j * 8);
                            }
                        }
                        
                        for(j=0;j<dp->gs_data_103[i].size;j++)
                            info3.l_value |= dp->gs_data_103[i].value[j+dp->gs_data_103[i].size*2]<<(j*8);
                        // 符号扩展
                        if ((j > 0) && (0 != (dp->gs_data_103[i].value[j + dp->gs_data_103[i].size*2 - 1] & 0x80)))
                        {
                            for (; j < sizeof(info3.l_value); j++)
                            {
                                info3.l_value |= 0xff << (j * 8);
                            }
                        }
                        
                        break;
                    case 0x03:                              // 无符号整数
                    case 0x07:                              // R32.23短实数
                        for(j=0;j<dp->gs_data_103[i].size;j++)
                            info1.l_value |= dp->gs_data_103[i].value[j]<<(j*8);
                        for(j=0;j<dp->gs_data_103[i].size;j++)
                            info2.l_value |= dp->gs_data_103[i].value[j+dp->gs_data_103[i].size]<<(j*8);
                        for(j=0;j<dp->gs_data_103[i].size;j++)
                            info3.l_value |= dp->gs_data_103[i].value[j+dp->gs_data_103[i].size*2]<<(j*8);
                        break;
                    case 0x09:                              // 双点信息
                    case 0x0a:                              // 单点信息
                    case 206:                               // 控制命令
                        info1.i_value = dp->gs_data_103[i].value[0];
                        info2.i_value = dp->gs_data_103[i].value[1];
                        info3.i_value = dp->gs_data_103[i].value[2];
                        break;
                    default:
                        break;
                }
            }
            else if (dp->gs_data_103[i].kod == 0x05)     // 获取精度信息
            {
                if(dp->gs_data_103[i].value[1] == 0) continue;
                
                sprintf(prec_str, "%d.%d"
                      ,dp->gs_data_103[i].value[0]
                      ,dp->gs_data_103[i].value[1]);
                sprintf(format_str, "%%%d.%df"
                      ,dp->gs_data_103[i].value[0]+dp->gs_data_103[i].value[1]+1
                      ,dp->gs_data_103[i].value[1]);                      
            }
            else if (dp->gs_data_103[i].kod == 0x09)     // 获取量纲信息
            {
                desc_len = dp->gs_data_103[i].num*dp->gs_data_103[i].size;
                if (desc_len > 6) desc_len = 6;
                for(j=0; j<desc_len; j++) unit_str[j] = dp->gs_data_103[i].value[j];
                unit_str[desc_len] = '\0';
            }
            else if (dp->gs_data_103[i].kod == 0x13)     // 获取FUN&INF信息
            {
                info_flag = 0x03;
                
                sprintf(info1_str, "%03d", dp->gs_data_103[i].value[0]);
                sprintf(info2_str, "%03d", dp->gs_data_103[i].value[1]);
            }
            else if (dp->gs_data_103[i].kod == 0x0a)     // 输出描述信息
            {
                if ((dp->gs_group_info[k].type == GSDT_DISTURB_ANA))       // 仅输出用户级模拟量通道信息
                {
                    if (wave_inst_user_ctrl_count >= dp->wave_inst_user_ctrl_num) break;
                    if (MSB(curr_gin)) wave_inst_user_ctrl_count++;         // 仅统计数据条目，不包括剔除组标题
                }

                if(info_flag == 0x07)       // 仅量程信息需要使用三个info，分别标识最小值、最大值和步长
                {
                    // 由于每个条目的精度属性排在量程属性之后，因而此处才处理量程字符串
                    switch(gdd_type)
                    {
                        case 0x01:                              // 字符串
                            info1_str[0] = '\0';
                            info2_str[0] = '\0';
                            info3_str[0] = '\0';
                            break;
                        case 0x02:                              // 二进制位串
                            sprintf(info1_str, "%lXH", info1.l_value);
                            sprintf(info2_str, "%lXH", info2.l_value);
                            sprintf(info3_str, "%lXH", info3.l_value);
                            break;
                        case 0x03:                              // 无符号整数
                            sprintf(info1_str, "%ld", info1.l_value);
                            sprintf(info2_str, "%ld", info2.l_value);
                            sprintf(info3_str, "%ld", info3.l_value);
                            break;
                        case 0x04:                              // 有符号整数
                            sprintf(info1_str, "%ld", (int32)info1.l_value);
                            sprintf(info2_str, "%ld", (int32)info2.l_value);
                            sprintf(info3_str, "%ld", (int32)info3.l_value);
                            break;
                        case 0x07:                              // R32.23短实数
                            if(format_str[0] == '\0') strcpy(format_str,"%3.2f");
                            sprintf(info1_str, format_str, info1.f_value);
                            sprintf(info2_str, format_str, info2.f_value);
                            sprintf(info3_str, format_str, info3.f_value);
                            break;
                        case 0x09:                              // 双点信息
                        case 0x0a:                              // 单点信息
                        case 206:                               // 控制命令
                            sprintf(info1_str, "%d", info1.c_value);
                            sprintf(info2_str, "%d", info2.c_value);
                            sprintf(info3_str, "%d", info3.c_value);
                            break;
                        default:
                            break;
                    }
                }
                
                desc_len = dp->gs_data_103[i].num*dp->gs_data_103[i].size;
                if (desc_len > width_desc) desc_len = width_desc;        // 控制描述字符长度上限
        
                memcpy(line_buf, line_content, strlen(line_content));
                line_buf[strlen(line_content)] = '\0';
                
                buf_ptr = line_buf + pos_gin;
                for(j=0; j<6; j++) buf_ptr[j] = gin_str[j];
                
                buf_ptr = line_buf + pos_name;
                for(j=0; j<desc_len; j++) buf_ptr[j] = dp->gs_data_103[i].value[j];

                tabAddDesc(&line_buf[pos_unit], width_unit, unit_str);
                tabAddDesc(&line_buf[pos_type], width_type, type_str);
                tabAddDesc(&line_buf[pos_size], width_size, size_str);
                tabAddDesc(&line_buf[pos_num],  width_num,  num_str);
                tabAddDesc(&line_buf[pos_prec], width_prec, prec_str);
                
                // 显示附加信息值
                if(info_flag & 0x01)
                {
                    for(j=0;j<strlen(info1_str);j++)
                    {
                        if(*(info1_str+j) != ' ') break;      // 剔除前导空格
                    }
                    tabAddDesc(&line_buf[pos_info1],  width_info1,  info1_str+j);
                }
                else
                {
                    tabAddDesc(&line_buf[pos_info1], width_info1, "-");
                }
                
                if(info_flag & 0x02)
                {
                    for(j=0;j<strlen(info2_str);j++)
                    {
                        if(*(info2_str+j) != ' ') break;
                    }
                    tabAddDesc(&line_buf[pos_info2],  width_info2,  info2_str+j);
                }
                else
                {
                    tabAddDesc(&line_buf[pos_info2], width_info2, "-");
                }

                if(info_flag & 0x04)
                {                                    
                    for(j=0;j<strlen(info3_str);j++)
                    {
                        if(*(info3_str+j) != ' ') break;
                    }                    
                    tabAddDesc(&line_buf[pos_info3], width_info3, info3_str+j);
                }
                else
                {
                    tabAddDesc(&line_buf[pos_info3], width_info3, "-");
                }
            
                fprintfNationalToUtf8(dp,dp->language_type,fp,"%s",line_buf);
            }
        }
        
        fprintfNationalToUtf8(dp,dp->language_type,fp, line_tab);
        fprintfNationalToUtf8(dp,dp->language_type,fp, "\n");
    }
    
    return 0;
}

//--------------------------------103INFO.txt------------------------    
int form103ProtocolFile(IEC103 *dp)
{
    FILE *fp;
    char* file_name[MAX_LANGUAGE_TYPE_NUM] = {"comm103_cn.txt","comm103_en.txt","comm103_3rd.txt"};   
    const char *line_tab =             "*-----*-------------------------------------------------*-----*-------------------------------------------------*\n";
    char line_tab_fun_inf[MAX_LANGUAGE_TYPE_NUM][128] = 
                                      {"|     |                                  :功能号--信息号|     |                                  :功能号--信息号|\n",
                                       "|     |                                  :  FUN -- INF  |     |                                  :  FUN -- INF  |\n",
                                       "|     |                                  :  FUN -- INF  |     |                                  :  FUN -- INF  |\n"};
    char line_tab_acc_no[MAX_LANGUAGE_TYPE_NUM][128] =   
                                      {"|     |                                  :    通道号    |     |                                  :    通道号    |\n",
                                       "|     |                                  :     ACC      |     |                                  :     ACC      |\n",
                                       "|     |                                  :     ACC      |     |                                  :     ACC      |\n"};
    char line_tab_gs_no[MAX_LANGUAGE_TYPE_NUM][128] =    
                                      {"|     |                                  :     组号     |     |                                  :     组号     |\n",
                                       "|     |                                  :   Group No.  |     |                                  :   Group No.  |\n",
                                       "|     |                                  :   Group No.  |     |                                  :   Group No.  |\n"};
    int m;
    Uint8 const lv_utf8_bom[3]  = {0xEF, 0xBB, 0xBF};
    Uint8 *p_ctrl_value;

    for(m=0;m<MAX_LANGUAGE_TYPE_NUM;m++)
    {
        tabAddDesc(&line_tab_fun_inf[m][2],4,serial_no_str->desc[m]);
        tabAddDesc(&line_tab_fun_inf[m][8],32,description_str->desc[m]);
        tabAddDesc(&line_tab_fun_inf[m][58],4,serial_no_str->desc[m]);
        tabAddDesc(&line_tab_fun_inf[m][64],32,description_str->desc[m]);

        tabAddDesc(&line_tab_acc_no[m][2],4,serial_no_str->desc[m]);
        tabAddDesc(&line_tab_acc_no[m][8],32,description_str->desc[m]);
        tabAddDesc(&line_tab_acc_no[m][58],4,serial_no_str->desc[m]);
        tabAddDesc(&line_tab_acc_no[m][64],32,description_str->desc[m]);
        
        tabAddDesc(&line_tab_gs_no[m][2],4,serial_no_str->desc[m]);
        tabAddDesc(&line_tab_gs_no[m][8],32,description_str->desc[m]);
        tabAddDesc(&line_tab_gs_no[m][58],4,serial_no_str->desc[m]);
        tabAddDesc(&line_tab_gs_no[m][64],32,description_str->desc[m]);
    }

    // 先删除所有已存在的文件
    for(m=0;m<MAX_LANGUAGE_TYPE_NUM;m++)
    {
        unlink(file_name[m]);
    }
    
    fp = fopen(file_name[dp->language_type],"w+");
    if(fp==NULL)
    {
        PRINT_ERR_IEC103("open %s failed",file_name[dp->language_type]);
        return 0;
    }

    if(dp->language_type==LANGUAGE_OTHER)
    {
        // 写入UTF-8 bom头
        for(m=0;m<3;m++)
        {
            putc(lv_utf8_bom[m],fp);
        }
        // 如果makegsdata规则改变，则增加该版本号
        fprintfNationalToUtf8(dp, dp->language_type, fp, "<version=\"1.00\" encoding=\"UTF-8\">\n");
    }
    else
        fprintfNationalToUtf8(dp, dp->language_type, fp, "<version=\"1.00\" encoding=\"GB18030\">\n");

    fprintf(fp,"\n");   
    if(dp->language_type != LANGUAGE_CHINESE)
    {
        fprintfNationalToUtf8(dp,dp->language_type, fp,"                                       IEC60870-5-103 Protocol Information                 \n");
    }
    else
    {
        fprintfNationalToUtf8(dp,dp->language_type, fp,"                                         IEC60870-5-103通讯规约信息说明                    \n");
    }
    fprintfNationalToUtf8(dp,dp->language_type, fp," ________________________________________________________________________________________________________________\n");
    fprintfNationalToUtf8(dp,dp->language_type, fp,"\n");

    fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s\n", (char*)equip_name->desc[dp->language_type], dp->sys_to_app.p_devicedesc->device_name[dp->language_type]);
    fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s\n", (char*)equip_type->desc[dp->language_type], dp->sys_to_app.p_devicedesc->device_type);
    fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s\n", (char*)program_version_str->desc[dp->language_type], dp->sys_to_app.p_devicedesc->main_version);
    fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s %s\n",(char*)prog_time->desc[dp->language_type], dp->sys_to_app.p_devicedesc->date, dp->sys_to_app.p_devicedesc->time);
    
    //zynq
    /*
    fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s\n", (char*)prog_chksum->desc[dp->language_type], dp->sys_to_app.p_devicedesc->prog_crc);
    if(dp->sys_to_app.p_devicedesc->manager_no[0]!=0)
    {
        fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s\n", (char*)subq_no_str->desc[dp->language_type], dp->sys_to_app.p_devicedesc->manager_no);
    }
    if(dp->sys_to_app.p_devicedesc->develop_no[0]!=0)
    {
        fprintfNationalToUtf8(dp,dp->language_type, fp,"  %s: %s\n", (char*)develop_no_str->desc[dp->language_type], dp->sys_to_app.p_devicedesc->develop_no);
    }
    */
    
    // 不能改动（PRINT进程使用），打印点表的时候此行及以前的不再打印
    fprintfNationalToUtf8(dp,dp->language_type, fp,"\n[SUMMARY]\n");
 
 
    // 输出监视方向闭锁点号
    fprintfNationalToUtf8(dp,dp->language_type,fp,"\n %s:\n",block_comm_str->desc[dp->language_type]);
    fprintfNationalToUtf8(dp,dp->language_type,fp,line_tab);
    fprintfNationalToUtf8(dp,dp->language_type,fp,line_tab_fun_inf[dp->language_type]);
    output103MoniblkFunInf(dp, fp, 1);    

    if (dp->is_thailand_103)
    {
        // 输出信号复归FUN-INF号
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",signal_rst_str->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        output103MoniblkFunInf(dp, fp, 2);    

        // 输出泰国103定值区号FUN-INF号
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",setting_grp_no->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        output103MoniblkFunInf(dp, fp, 3);    
    }

    
    // 输出动作报文点表
    fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",trip_element_str->desc[dp->language_type]);    
    fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
    fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
    output103FunInf(dp, fp, dp->trip_refer_table->num, dp->trip_description, dp->p_trip_ctrl_value, dp->p_trip_fun_value, dp->p_trip_inf_value);

    // 输出自检报文点表    
    fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",device_selfsupverv->desc[dp->language_type]);
    fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
    fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
    output103FunInf(dp, fp, dp->selfsuperv_refer_table->num, dp->selfsuperv_description, dp->p_selfsuperv_ctrl_value, dp->p_selfsuperv_fun_value, dp->p_selfsuperv_inf_value);

    if (dp->binchg_refer_table->num)
    {
        // 输出硬压板报文点表     
        p_ctrl_value = (Uint8 *)calloc(dp->binchg_refer_table->num,sizeof(Uint8));
        if(p_ctrl_value==NULL)
        {
            fclose(fp);
            return -1;
        }
        for(m=0;m<dp->binchg_refer_table->num;m++)
        {
            if ((dp->p_binchg_ctrl_value[m]) && (dp->p_binchg_bi_ctrl_value[m])) p_ctrl_value[m] = 1;
            else p_ctrl_value[m] = 0;
        }
        
        if (dp->binchg_bi_ctrl_num)
        {
            fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",enable_bi_str->desc[dp->language_type]);
            fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
            fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
            output103FunInf(dp, fp, dp->binchg_refer_table->num, dp->binchg_description, p_ctrl_value, dp->p_binchg_fun_value, dp->p_binchg_inf_value);
        }
    
        // 输出变位遥信报文点表     
        for(m=0;m<dp->binchg_refer_table->num;m++)
        {
            if ((dp->p_binchg_ctrl_value[m]) && (dp->p_binchg_bi_ctrl_value[m]==0)) p_ctrl_value[m] = 1;
            else p_ctrl_value[m] = 0;
        }
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",binchg_element->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        output103FunInf(dp, fp, dp->binchg_refer_table->num, dp->binchg_description, p_ctrl_value, dp->p_binchg_fun_value, dp->p_binchg_inf_value);
        
        // 输出全遥信报文点表     
        
        // if(dp->binchg_com_ctrl_num)
        // {
            // for(m=0;m<dp->binchg_refer_table->num;m++)
            // {
                // if ((dp->p_binchg_ctrl_value[m]) && (dp->p_binchg_com_value[m])) p_ctrl_value[m] = 1;
                // else p_ctrl_value[m] = 0;
            // }
            // fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",full_binchg_element->desc[dp->language_type]);
            // fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
            // fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
            // output103FunInf(dp, fp, dp->binchg_refer_table->num, dp->binchg_description, p_ctrl_value, dp->p_binchg_fun_value, dp->p_binchg_inf_value);
        // }
        
        free(p_ctrl_value);
        p_ctrl_value = NULL;
    }
        
    // 输出遥测报文点表
    if (dp->telemeter_valid_num)                                            // 有有效的条目即打印，有可能没有配置fun和inf，则打印默认生成的点号
    {
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",telemeter_element->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        outputYaoC103FunInf(dp, fp);
    }

    // 输出遥脉报文点表                                                       // 有有效的条目即打印，有可能没有配置fun和inf，则打印默认生成的点号
    if (dp->telepulse_valid_num)
    {
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",teleplus_element->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        outputYaoM103FunInf(dp,fp);
    }

    // 输出遥控报文点表     
    if ( ((dp->telectrl_refer_table->num)&&(dp->p_telectrl_fun_value[0]))
      || ((dp->telectrl_virtual_link_refer_table->num)&&(dp->p_telectrl_virtual_link_fun_value[0])))
    {
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",telectrl_element->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        outputYaoK103FunInf(dp,fp);
    }

    // 输出接地试跳报文点表     
    if ((dp->test_op_zpg_refer_table->num)&&(dp->p_test_op_zpg_fun_value[0]))
    {
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",test_op_zgp_element->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        outputZpg103FunInf(dp,fp);
    }

    // 输出档位报文点表（默认按照歩位置处理）
    if (dp->telestep_valid_num)
    {
        fprintfNationalToUtf8(dp, dp->language_type, fp,"\n %s:\n",telestep_element->desc[dp->language_type]);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab);
        fprintfNationalToUtf8(dp, dp->language_type, fp,line_tab_fun_inf[dp->language_type]);
        outputStep103FunInf(dp,fp);
    }
    
    // 输出扰动数据通道号
    fprintfNationalToUtf8(dp,dp->language_type, fp,"\n %s:\n",disturb_info_list_str->desc[dp->language_type]);
    fprintfNationalToUtf8(dp,dp->language_type, fp,line_tab);
    fprintfNationalToUtf8(dp,dp->language_type, fp,line_tab_acc_no[dp->language_type]);
    output103Acc(dp, fp);
    
    // 输出通用分类服务数据组号
    fprintfNationalToUtf8(dp,dp->language_type, fp,"\n %s:\n",gs_group_no_str->desc[dp->language_type]);
    fprintfNationalToUtf8(dp,dp->language_type, fp,line_tab);
    fprintfNationalToUtf8(dp,dp->language_type, fp,line_tab_gs_no[dp->language_type]);
    output103GSGroup(dp, fp);

    // 增加关键字，不能改动（PRINT进程使用），打印点表的时候此行以后的不再打印
    fprintfNationalToUtf8(dp,dp->language_type, fp,"\n[DETAIL]\n");
    
    // 输出通用分类服务数据条目信息    
    fprintfNationalToUtf8(dp,dp->language_type, fp,"\n %s:\n",gs_data_info_str->desc[dp->language_type]);
    output103GSData(dp, fp);
    
    
    fclose(fp);
    
    return 0;
}

//-------------------------------- device_comm_config.xml ------------------------    
int formCommInfoFile(IEC103 *dp)
{
    FILE *fp;
    char *p_char;   
    Uint8 const lv_utf8_bom[3] = {0xEF, 0xBB, 0xBF};
    int i,j;
    char tmp_buf[1024],utf8_str[1536],name[NAME_STRING_LEN],*local_desc_str;
    Uint16 offset;
    DESCRIPTION *p_signal_desc;
    Uint8 vbi_group_num=0;
//    Uint8 lv_lang_type = LANGUAGE_CHINESE;
       
    // 先删除所有已存在的文件
    unlink(fp_act_name);
    
    fp = fopen(fp_act_name, "w");
    if(fp == NULL)
    {
        PRINT_ERR_IEC103("open %s failed",fp_act_name);
        return NORMAL_ERROR;
    }

    // 写入UTF-8 bom头
    for(i=0; i<3; i++)
    {
        putc(lv_utf8_bom[i], fp);
    }

    // XML 1.0, UTF-8
    fprintf(fp, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");

    // Root Element "CommInfo" Start
    fprintf(fp, "<CommInfo xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" xsi:noNamespaceSchemaLocation=\"comm_info.xsd\">\n");

    // Level1 Element "Header", 标识信息
    fillEightAscCode(tmp_buf, sram_ctrl->sram_file_time_sum);       // 装置配置校验码
    tmp_buf[8]='\0';
    fprintf(fp, "\t<Header %s=\"%s\" %s=\"%s\" configVersion=\"1.00\" creator=\"Device\" checkCode=\"%s\"/>\n"
    ,device_id_str
    ,dp->sys_to_app.p_devicedesc->device_type,subq_id_str
    ,dp->sys_to_app.p_devicedesc->manager_no
    ,tmp_buf);

    //  ---------------- 动作报文 ---------------
    
    // Level1 Element "TripRpt" Start, 动作报文
    fprintf(fp, "\t<TripRpt>\n");
    
    // Level2 Element "TripGrp" Start, 动作报文组
    fprintf(fp, "\t\t<TripGrp item_num=\"%d\">\n", dp->trip_ctrl_num);
    for(i=0;i<dp->trip_refer_table->num;i++)
    {
        if(dp->p_trip_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->trip_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get TripGrp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->trip_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get TripGrp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_trip_gin_value[i])
                ,MSB(dp->p_trip_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // Level2 Element "TripGrp" End
    fprintf(fp, "\t\t</TripGrp>\n");      

    // Level2 Element "ZJPEGrp" Start, 浙江保护事件组
    fprintf(fp, "\t\t<ZJPEGrp item_num=\"%d\">\n", dp->trip_ctrl_num);
    for(i=0;i<dp->trip_refer_table->num;i++)
    {
        if(dp->p_trip_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->trip_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get ZJPEGrp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->trip_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get ZJPEGrp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_protect_trip_gin_value[i])
                ,MSB(dp->p_protect_trip_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // Level2 Element "ZJPEGrp" End
    fprintf(fp, "\t\t</ZJPEGrp>\n");      

    // Level1 Element "TripRpt" End    
    fprintf(fp, "\t</TripRpt>\n");

    //  ---------------- 自检报文 ---------------
    
    // Level1 Element "SelfRpt" Start, 自检报文
    fprintf(fp, "\t<SelfRpt>\n");
    // Level2 Element "SelfGrp" Start, 自检报文组
    fprintf(fp, "\t\t<SelfGrp item_num=\"%d\">\n", dp->selfsuperv_ctrl_num);
    for(i=0;i<dp->selfsuperv_refer_table->num;i++)
    {
        if(dp->p_selfsuperv_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->selfsuperv_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get SelfGrp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->selfsuperv_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get SelfGrp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_selfsuperv_gin_value[i])
                ,MSB(dp->p_selfsuperv_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // Level2 Element "SelfGrp" End
    fprintf(fp, "\t\t</SelfGrp>\n");
    // Level1 Element "SelfRpt" End
    fprintf(fp, "\t</SelfRpt>\n");

    //  ---------------- 变位报文 ---------------
    
    // Level1 Element "BinRpt" Start, 变位报文
    fprintf(fp, "\t<BinRpt>\n");

    // Level2 Element "EBIGrp" Start, 硬压板组
    fprintf(fp, "\t\t<EBIGrp item_num=\"%d\">\n", dp->binchg_bi_ctrl_num);
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if(dp->p_binchg_ctrl_value[i] && dp->p_binchg_bi_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->binchg_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get EBIGrp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->binchg_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get EBIGrp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_binchg_gin_value[i])
                ,MSB(dp->p_binchg_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // Level2 Element "EBIGrp" End
    fprintf(fp, "\t\t</EBIGrp>\n");

    // Level2 Element "OBIGrp" Start, 遥信组
    fprintf(fp, "\t\t<OBIGrp item_num=\"%d\">\n", dp->binchg_ctrl_num - dp->binchg_bi_ctrl_num);
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if(dp->p_binchg_ctrl_value[i] && (dp->p_binchg_bi_ctrl_value[i] == 0))
        {
            // get attribute, sAddr
            if(getSignalName(dp->binchg_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get OBIGrp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->binchg_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get OBIGrp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_binchg_gin_value[i])
                ,MSB(dp->p_binchg_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // Level2 Element "OBIGrp" End
    fprintf(fp, "\t\t</OBIGrp>\n");
    
    // Level2 Element "ZJQDGrp" Start, 浙江启动事件组
    fprintf(fp, "\t\t<ZJQDGrp item_num=\"%d\">\n", dp->binchg_ctrl_num);
    for(i=0;i<dp->binchg_refer_table->num;i++)
    {
        if(dp->p_binchg_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->binchg_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get ZJQDGrp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->binchg_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get ZJQDGrp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_pickup_binchg_gin_value[i])
                ,MSB(dp->p_pickup_binchg_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // Level2 Element "ZJQDGrp" End
    fprintf(fp, "\t\t</ZJQDGrp>\n");
    
    // Level1 Element "BinRpt" End
    fprintf(fp, "\t</BinRpt>\n");

    //  ---------------- 遥测 ---------------
    // Level1 Element "TeleMeter" Start, 遥测量
    fprintf(fp, "\t<TeleMeter item_num=\"%d\">\n", dp->telemeter_valid_num);
    for(i=0;i<dp->telemeter_refer_table->num;i++)
    {
        if(dp->p_telemeter_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->telemeter_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get TeleMeter name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->telemeter_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get TeleMeter desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_telemeter_gin_value[i])
                ,MSB(dp->p_telemeter_gin_value[i])
                ,utf8_str
                ,name);
        }
    }    
    // Level1 Element "TeleMeter" End
    fprintf(fp, "\t</TeleMeter>\n");

    //  ---------------- 遥控 ---------------
    // Level1 Element "TeleCtrl" Start, 遥控量
    fprintf(fp, "\t<TeleCtrl item_num=\"%d\">\n", dp->telectrl_ctrl_num);
    for(i=0;i<dp->telectrl_refer_table->num;i++)
    {
        if(dp->p_telectrl_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->telectrl_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get TeleCtrl name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->telectrl_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get TeleCtrl desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_telectrl_gin_value[i])
                ,MSB(dp->p_telectrl_gin_value[i])
                ,utf8_str
                ,name);
        }
    }    
    // Level1 Element "TeleCtrl" End
    fprintf(fp, "\t</TeleCtrl>\n");

    //  ---------------- 遥调 ---------------
    // Level1 Element "TeleRegulate" Start, 遥调量
    fprintf(fp, "\t<TeleRegulate item_num=\"%d\">\n", dp->teleregulate_ctrl_num);
    for(i=0;i<dp->teleregulate_refer_table->num;i++)
    {
        if(dp->p_teleregulate_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->teleregulate_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get TeleRegulate name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->teleregulate_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get TeleRegulate desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_teleregulate_gin_value[i])
                ,MSB(dp->p_teleregulate_gin_value[i])
                ,utf8_str
                ,name);
        }
    }    
    // Level1 Element "TeleRegulate" End
    fprintf(fp, "\t</TeleRegulate>\n");

    //  ---------------- 遥脉 ---------------
    // Level1 Element "TelePulse" Start, 遥脉量
    fprintf(fp, "\t<TelePulse item_num=\"%d\">\n", dp->telepulse_valid_num);
    for(i=0;i<dp->telepulse_refer_table->num;i++)
    {
        if(dp->p_telepulse_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->telepulse_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get TelePulse name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->telepulse_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get TelePulse desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_telepulse_gin_value[i])
                ,MSB(dp->p_telepulse_gin_value[i])
                ,utf8_str
                ,name);
        }
    }    
    // Level1 Element "TelePulse" End
    fprintf(fp, "\t</TelePulse>\n");

    //  ---------------- 接地试跳 ---------------
    // Level1 Element "GndTestOp" Start, 接地试跳
    fprintf(fp, "\t<GndTestOp item_num=\"%d\">\n", dp->test_op_zpg_ctrl_num);
    for(i=0;i<dp->test_op_zpg_refer_table->num;i++)
    {
        if(dp->p_test_op_zpg_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->test_op_zpg_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get GndTestOp name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->test_op_zpg_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get GndTestOp desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_test_op_zpg_gin_value[i])
                ,MSB(dp->p_test_op_zpg_gin_value[i])
                ,utf8_str
                ,name);
        }
    }    
    // Level1 Element "GndTestOp" End
    fprintf(fp, "\t</GndTestOp>\n");

    //  ---------------- 接地选线 ---------------
    // Level1 Element "GndSelLine" Start, 接地试跳
    fprintf(fp, "\t<GndSelLine item_num=\"%d\">\n", dp->test_zpg_ctrl_num);
    for(i=0;i<dp->test_zpg_refer_table->num;i++)
    {
        if(dp->p_test_zpg_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->test_zpg_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get GndSelLine name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->test_zpg_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get GndSelLine desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_test_zpg_gin_value[i])
                ,MSB(dp->p_test_zpg_gin_value[i])
                ,utf8_str
                ,name);
        }
    }    
    // Level1 Element "GndSelLine" End
    fprintf(fp, "\t</GndSelLine>\n");

    //  ---------------- 定值 ---------------
    // Level1 Element "Settings" Start, 定值
    for(i=0;i<dp->sys_to_app.p_settinggrps->group_num-1;i++)
    {
        if (strstr(dp->sys_to_app.p_settinggrps->group[i+1].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE]) != NULL)
        {
            vbi_group_num++;
        }
    }
    fprintf(fp, "\t<Settings grp_num=\"%d\">\n", vbi_group_num);
    
    for(i=1,offset=0;i<dp->sys_to_app.p_settinggrps->group_num;i++)
    {
        if(strstr(dp->sys_to_app.p_settinggrps->group[i].desc[LANGUAGE_CHINESE],virtual_enable_bi_str->desc[LANGUAGE_CHINESE]) == NULL)
        {
            offset += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
            continue;
        }
        
        ChineseToUtf8(dp->sys_to_app.p_settinggrps->group[i].desc[LANGUAGE_CHINESE], utf8_str);
        fprintf(fp, "\t\t<SetGrp desc=\"%s\" item_num=\"%d\">\n", utf8_str, dp->sys_to_app.p_settinggrps->group[i].group_item_num);

        for(j=0;j<dp->sys_to_app.p_settinggrps->group[i].group_item_num;j++)
        {
            // get attribute, sAddr
            p_signal_desc = getDeviceSettingDesc(i,1,j);
            if(p_signal_desc==NULL)
            {
                PRINT_ERR_IEC103("settings(%d,%d)_sAddr is null",i,j);
                return -1;
            }
            strcpy(name, p_signal_desc->name);
            // get attribute, desc
            p_signal_desc = dp->setting_description[offset+j];
            if(p_signal_desc==NULL)
            {
                PRINT_ERR_IEC103("setting_description is null");
                return -1;
            } 
            local_desc_str = descDesc(p_signal_desc, LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get Settings desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_setting_gin_value[offset+j])
                ,MSB(dp->p_setting_gin_value[offset+j])
                ,utf8_str
                ,name);
        }
        fprintf(fp, "\t\t</SetGrp>\n");
        
        offset += dp->sys_to_app.p_settinggrps->group[i].group_item_num;
    }
    // Level1 Element "Settings" End
    fprintf(fp, "\t</Settings>\n");

    //  ---------------- 测量量 ---------------
    // Level1 Element "Measure" Start, 测量量
    fprintf(fp, "\t<Measure grp_num=\"%d\">\n", dp->analog_title_refer_table->num);
    
    for(i=0,offset=0;i<dp->analog_title_refer_table->num;i++)
    {
        strcpy(tmp_buf, dp->analog_title_refer_table->item[i]);
        p_char = strchr(tmp_buf,':');
        if(p_char) *p_char = '\0';
        ChineseToUtf8(tmp_buf, utf8_str);
        fprintf(fp, "\t\t<MeasGrp desc=\"%s\" item_num=\"%d\">\n", utf8_str, dp->p_analog_each_group_num_value[i]);
        
        for(j=0;j<dp->p_analog_each_group_num_value[i];j++)
        {
            // get attribute, sAddr
            if(getSignalName(dp->analog_refer_table->item[offset+j], name) < 0)
            {
                PRINT_ERR_IEC103("get Measure name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->analog_description[offset+j], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get Measure desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_analog_gin_value[offset+j])
                ,MSB(dp->p_analog_gin_value[offset+j])
                ,utf8_str
                ,name);

        }
        fprintf(fp, "\t\t</MeasGrp>\n");
        
        offset += dp->p_analog_each_group_num_value[i];
    }
    // Level1 Element "Measure" End
    fprintf(fp, "\t</Measure>\n");

    //  ---------------- 故障信息 ---------------
    // Level1 Element "FaultValue" Start, 故障信息
    fprintf(fp, "\t<FaultValue item_num=\"%d\">\n", dp->fault_info_ctrl_num+1);
    for(i=0;i<dp->fault_info_refer_table->num;i++)
    {
        if(dp->p_fault_info_ctrl_value[i])
        {
            // get attribute, sAddr
            if(getSignalName(dp->fault_info_refer_table->item[i], name) < 0)
            {
                PRINT_ERR_IEC103("get FaultValue name failed");
                return NORMAL_ERROR;
            }
            // get attribute, desc
            local_desc_str = descDesc(dp->fault_info_description[i], LANGUAGE_CHINESE);
            if(local_desc_str==NULL)
            {
                PRINT_ERR_IEC103("get FaultValue desc failed");
                return -1;
            }
            ChineseToUtf8(local_desc_str, utf8_str);
            fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"%s\"/>\n"
                ,LSB(dp->p_fault_info_gin_value[i])
                ,MSB(dp->p_fault_info_gin_value[i])
                ,utf8_str
                ,name);
        }
    }
    // 电网故障序号单独处理
    ChineseToUtf8(dp->gs_nof_chs.value, utf8_str);     // 电网故障序号描述
    fprintf(fp, "\t\t\t<DI gin_grp=\"%d\" gin_idx=\"%d\" desc=\"%s\" sAddr=\"XXXXX\"/>\n"
        ,LSB(dp->fault_info_nof_fan_gin)
        ,MSB(dp->fault_info_nof_fan_gin)
        ,utf8_str);
    // Level1 Element "FaultValue" End
    fprintf(fp, "\t</FaultValue>\n");
        
    // Root Element "CommInfo" End
    fprintf(fp, "</CommInfo>\n");
    
    fclose(fp);
    
    return NORMAL_SUCCESS;
}

