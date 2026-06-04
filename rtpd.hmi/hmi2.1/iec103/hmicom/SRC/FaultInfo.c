#include <string.h>

#include "uapcslave.h"
#include "Hmicommon.h"

// 转换语言描述
void convtDesc(char *gb_str, char *utf8_str, int utf8_flag, int language_type)
{
	if(utf8_flag)
	{
		if(language_type <= 1) Utf8ToChinese(gb_str,utf8_str);
		else if(language_type == 2) Utf8ToRussian(gb_str,utf8_str);
		else Utf8ToFrench(gb_str,utf8_str);
	}
	else
	{
		strcpy(gb_str,utf8_str);
	}
}

// 从HDR文件中解析出一个字符串
char *getStringByFormat(char *prm_str, const char *begin_str, const char *end_str)
{
	char *pos1,*pos2;
	
	pos1=strstr(prm_str,begin_str);
	if(pos1 == NULL) return NULL;
	pos1 += strlen(begin_str);
	
	pos2=strstr(pos1,end_str);
	if(pos2 == NULL) return NULL;
	*pos2='\0';
	
	return pos1;
}

// 从HDR文件中解析出跳闸和故障信息
int faultInfoFromHDR(char *file_name, HDR_TRIPINFO *trip_info, HDR_FAULTINFO *fault_info, DESCRIPTION **trip_description, DESCRIPTION **fault_description, char lang_type, char device_type_id, int parse_flag)
{
    int i,j,find_flag=0,utf8_flag=0,language_type=0,phase_type=0,name_len,wr_index,max_len;
    char tmp_str[2048],tmp_phase_str[16],trip_rpt_flag,old_trip_rpt_flag,new_rpt_flag;
    FAULT_ITEM *fault_item;
    char *key_str;
    FILE *fp;
    Uint8 *p_proc_cnt=NULL,lv_proc_cnt;
    Uint16 index=0,index_max=0;
    
    // 清除存储空间
    if(trip_info != NULL)
    {
        trip_info->item_num=0;
        memset(trip_info->fault_start_time,0,32);
        memset(trip_info->items,0,trip_info->max_num*sizeof(TRIP_ITEM));
    }
    if(fault_info != NULL)
    {
        fault_info->item_num=0;
        memset(fault_info->items,0,fault_info->max_num*sizeof(FAULT_ITEM));
    }
    
    // 打开HDR文件
    sprintf(tmp_str,"/home/wave/%sHDR",file_name);
    fp=fopen(tmp_str,"r");
    if(fp == NULL)
    {
        printf("HDR DBG Info : fopen file %s failed!\n",tmp_str);
        return 0;
    }

    if (trip_description == NULL)
    {
        // 查找index最大值
        while(1)
        {
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            if(strstr(tmp_str,"<TripInfo>") != NULL)             // start of TripInfo
            {
                if(myfgets(tmp_str,2048,fp) == NULL) break;

                if(myfgets(tmp_str,2048,fp) == NULL) break;

                if(myfgets(tmp_str,2048,fp) == NULL) break;

                if(myfgets(tmp_str,2048,fp) == NULL) break;

                if(myfgets(tmp_str,2048,fp) == NULL) break;
                key_str=getStringByFormat(tmp_str,"<index>","</index>");// index
                if(key_str != NULL)
                {
                    index=atoi(key_str);
                    if (index > index_max)
                    {
                        index_max = index;
                    }
                }
            }
            else
            {
                if(strstr(tmp_str,"<DataFileSize>") != NULL) break;
            }
        }
        index_max += 1;
        rewind(fp);
    }
    
    // 判断文件的编码格式和语言类型
    if(myfgets(tmp_str,2048,fp) == NULL)
    {
        fclose(fp);
        return 0;
    }
    if(((Uint8)tmp_str[0] == 0xEF) && ((Uint8)tmp_str[1] == 0xBB) && ((Uint8)tmp_str[2] == 0xBF))
    {
        utf8_flag=1;
    }
    if(myfgets(tmp_str,2048,fp) == NULL)
    {
        fclose(fp);
        return 0;
    }
    key_str=strstr(tmp_str,"language_type=");
    if(key_str != NULL) language_type=atoi(key_str+14);
    key_str=strstr(tmp_str,"phase_type=");
    if(key_str != NULL) phase_type=atoi(key_str+11);
	
    if (trip_info != NULL)
    {
        if (trip_description != NULL)
        {
            p_proc_cnt = (Uint8 *)calloc(trip_info->ref_num, sizeof(Uint8));
            if(p_proc_cnt == NULL)
            {
                printf("HDR DBG Info : p_proc_flag calloc failed!\n");
                fclose(fp);
                return 0;
            }
        } 
        else
        {
            p_proc_cnt = (Uint8 *)calloc(index_max, sizeof(Uint8));
            if(p_proc_cnt == NULL)
            {
                printf("HDR DBG Info : p_proc_flag calloc failed!\n");
                fclose(fp);
                return 0;
            }
        }
    }
    
    // 动作时间
    while(1)
    {
        if(myfgets(tmp_str,2048,fp) == NULL) break;
        key_str=getStringByFormat(tmp_str,"<FaultStartTime>","</FaultStartTime>");
        if(key_str != NULL)
        {
            if(trip_info != NULL)
            {
                find_flag |= 0x01;
                strcpy(trip_info->fault_start_time,key_str);
            }
            break;
        }
    }
    
    old_trip_rpt_flag = 0;
    
    // 动作报文和故障信息
    while(1)
    {
        if(myfgets(tmp_str,2048,fp) == NULL) break;
        
        if( (trip_info != NULL) && 
            (trip_info->item_num < trip_info->max_num) && 
            (strstr(tmp_str,"<TripInfo>") != NULL) )                // start of TripInfo
        {
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<time>","</time>");    // time
            if(key_str != NULL) strncpy(trip_info->items[trip_info->item_num].time,key_str,15);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<name>","</name>");    // name
            if(key_str != NULL) convtDesc(trip_info->items[trip_info->item_num].name,key_str,utf8_flag,language_type);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<phase>","</phase>");// phase
            if(key_str != NULL) strncpy(trip_info->items[trip_info->item_num].phase,key_str,15);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<value>","</value>");// value
            if(key_str != NULL) strncpy(trip_info->items[trip_info->item_num].value,key_str,15);
			
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<index>","</index>");// index
            if(key_str != NULL)
            {
            	i=atoi(key_str);
            	if((language_type != lang_type) && (trip_description != NULL) && (i < trip_info->ref_num))
            	{
                	key_str = descDesc(trip_description[i],lang_type);
	                if(key_str != NULL)
	                {
		                name_len = strlen(key_str);
		                if(name_len < 1024)
		                {
		                    memset(trip_info->items[trip_info->item_num].name,0,1024);
		                    memcpy(trip_info->items[trip_info->item_num].name,key_str,name_len);
		                }
		            }
            	}

                if (trip_description != NULL)
                {
                    if (i < trip_info->ref_num)
                    {
                        index = i;
                    } 
                    else
                    {
                        break;
                    }
                } 
                else
                {
                    if (i < index_max)
                    {
                        index = i;
                    } 
                    else
                    {
                        break;
                    }
                }
                
            }
            
            if(atoi(trip_info->items[trip_info->item_num].value))    // 动作报告返回不显示
            {
                new_rpt_flag = 0;
                
                if (trip_info->items[trip_info->item_num].time[0] == ' ')               // 判断是否为跳闸报文
                {
                    trip_rpt_flag = 1;
                    strcat(trip_info->items[trip_info->item_num].name, ",");            // 跳闸报文增加尾字符方便检索及合并
                }
                else
                {
                    trip_rpt_flag = 0;    
                }

                if ((device_type_id == DTI_HV_BUS) || (device_type_id == DTI_HV_TRANS) || (device_type_id == DTI_PCS9600))    // 高压元件保护及低压保护要求动作报文及跳闸报文不能重复显示
                {
                    if ((parse_flag == FIPF_LCD_MAIN) && (trip_rpt_flag == 1) && (device_type_id == DTI_HV_BUS))    // 高压母线保护主画面不显示跳闸报文信息
                    {
                        continue;
                    }

                    lv_proc_cnt = 0;
                    for (i=0; i<trip_info->item_num; i++)
                    {
                        if (trip_rpt_flag == 1)         // 跳闸报文按字符串包含方式检索
                        {
                            if (strstr(trip_info->items[i].name, trip_info->items[trip_info->item_num].name) != 0)      // 因跳闸报文合并显示，只能查找字符串包含
                            {
                                break;                  // 重复的跳闸报文不再显示
                            }
                        }
                        else                            // 动作报文按字符串完全匹配方式检索
                        {
                            if (strcmp(trip_info->items[i].name, trip_info->items[trip_info->item_num].name) == 0)
                            {
                                if ((device_type_id == DTI_HV_BUS) || (device_type_id == DTI_HV_TRANS) || ((device_type_id == DTI_PCS9600) && (lv_proc_cnt >= p_proc_cnt[index])))
                                {
                                    if(phase_type == 0)     // 采用ABCN的表达方式
                                    {
                                        tmp_phase_str[0] = '\0';
                                        if ((strchr(trip_info->items[i].phase, 'A') != NULL) || (strchr(trip_info->items[trip_info->item_num].phase, 'A') != NULL))
                                        {
                                            strcat(tmp_phase_str, "A");
                                        }
                                        if ((strchr(trip_info->items[i].phase, 'B') != NULL) || (strchr(trip_info->items[trip_info->item_num].phase, 'B') != NULL))
                                        {
                                            strcat(tmp_phase_str, "B");
                                        }
                                        if ((strchr(trip_info->items[i].phase, 'C') != NULL) || (strchr(trip_info->items[trip_info->item_num].phase, 'C') != NULL))
                                        {
                                            strcat(tmp_phase_str, "C");
                                        }
                                    }
                                    else                    // 采用L1L2L3N的表达方式
                                    {
                                        strcpy(tmp_phase_str, "L");
                                        if ((strchr(trip_info->items[i].phase, '1') != NULL) || (strchr(trip_info->items[trip_info->item_num].phase, '1') != NULL))
                                        {
                                            strcat(tmp_phase_str, "1");
                                        }
                                        if ((strchr(trip_info->items[i].phase, '2') != NULL) || (strchr(trip_info->items[trip_info->item_num].phase, '2') != NULL))
                                        {
                                            strcat(tmp_phase_str, "2");
                                        }
                                        if ((strchr(trip_info->items[i].phase, '3') != NULL) || (strchr(trip_info->items[trip_info->item_num].phase, '3') != NULL))
                                        {
                                            strcat(tmp_phase_str, "3");
                                        }
                                        if (tmp_phase_str[1] == '\0')
                                        {
                                            tmp_phase_str[0] = '\0';
                                        }
                                    }
                                    strcpy(trip_info->items[i].phase, tmp_phase_str);       // 元件保护重复动作报文保留其ABC相别信息
                                    break;
                                } 
                                else
                                {
                                    lv_proc_cnt++;
                                }
                            }
                        }
                    }
                    
                    if (i == trip_info->item_num)                                       // 新的动作报文或跳闸报文
                    {
                        new_rpt_flag = 1;
                    }
                }
                else
                {
                    new_rpt_flag = 1;
                }
                
                if (new_rpt_flag)
                {
                    find_flag |= 0x02;
                    
                    if ((trip_rpt_flag == 1) && (old_trip_rpt_flag == 1) && (trip_info->item_num > 0))               // 连续跳闸报文合并显示
                    {
                        strcat(trip_info->items[trip_info->item_num-1].name, trip_info->items[trip_info->item_num].name);
                    }
                    else
                    {
                        trip_info->item_num++;
                    }
                }
                
                old_trip_rpt_flag = trip_rpt_flag;
            }
            else
            {
                p_proc_cnt[index]++;                                  // 有元件返回则计数加1
            }
        }
        else if( (trip_info != NULL) && 
            (trip_info->item_num < trip_info->max_num) && 
            (strstr(tmp_str,"<TrigInfo>") != NULL) )                // start of TrigInfo
        {
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<time>","</time>");    // time
            if(key_str != NULL) strncpy(trip_info->items[trip_info->item_num].time,key_str,15);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<name>","</name>");    // name
            if(key_str != NULL) convtDesc(trip_info->items[trip_info->item_num].name,key_str,utf8_flag,language_type);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<index>","</index>");// index
            if(key_str != NULL)
            {
            	i=atoi(key_str);
            	if((language_type != lang_type) && (trip_description != NULL) && (i < trip_info->ref_num))
            	{
                	key_str = descDesc(trip_description[i],lang_type);
	                if(key_str != NULL)
	                {
		                name_len = strlen(key_str);
		                if(name_len < 1024)
		                {
		                    memset(trip_info->items[trip_info->item_num].name,0,1024);
		                    memcpy(trip_info->items[trip_info->item_num].name,key_str,name_len);
		                }
		            }
            	}
            }

            trip_info->item_num++;
        }
        else if( (fault_info != NULL) && 
                 (fault_info->item_num < fault_info->max_num) && 
                 (strstr(tmp_str,"<FaultInfo>") != NULL) )            // start of FaultInfo
        {
            fault_item=fault_info->items+fault_info->item_num;
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<name>","</name>");    // name
            if(key_str != NULL) convtDesc(fault_item->name,key_str,utf8_flag,language_type);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<value>","</value>");// value
            if(key_str != NULL) convtDesc(fault_item->value,key_str,utf8_flag,language_type);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<unit>","</unit>");    // unit
            if(key_str != NULL)
            {
                strncpy(fault_item->uint,key_str,32);
                convtDesc(tmp_str,key_str,utf8_flag,language_type);
                strcat(fault_item->value,tmp_str);
                if(myfgets(tmp_str,2048,fp) == NULL) break;
            }

            key_str=getStringByFormat(tmp_str,"<format>","</format>");// format
            if(key_str != NULL) strncpy(fault_item->format,key_str,16);
            
            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<index>","</index>");// index
            if(key_str != NULL) fault_item->ref_index=atoi(key_str);
            if(fault_item->ref_index >= fault_info->max_num)
            {
                fault_item->ref_index = 0;
            }
            else if((language_type != lang_type) && (fault_description != NULL))
            {
                if (fault_item->ref_index < fault_info->max_num)
                {
                    key_str = descDesc(fault_description[fault_item->ref_index],lang_type);
                    if(key_str != NULL)
                    {
                        name_len = strlen(key_str);
                        if(name_len < 80)
                        {
                            memset(fault_item->name,0,80);
                            memcpy(fault_item->name,key_str,name_len);
                        }
                    }
                }
            }
            
            fault_item->valid_flag = 1;
            fault_info->item_num++;
            find_flag |= 0x04;
        }
        else
        {
            if(strstr(tmp_str,"<DataFileSize>") != NULL) break;
        }
    }
    
    if ((trip_info != NULL) && (trip_info->item_num > 0))
    {
        for (i=0; i<trip_info->item_num; i++)
        {
            if (trip_info->items[i].time[0] == ' ')     // 仅处理跳闸报文
            {
                name_len = strlen(trip_info->items[i].name);
                if (name_len > 0)
                {
                    trip_info->items[i].name[name_len-1] = '\0';          // 剔除跳闸报文最后一个字符“,”
                }
            }
        }
    }
    
    // 稳控或备自投装置要求对描述相同的故障信息进行处理
    if ((device_type_id == DTI_PSCS) && (parse_flag != FIPF_IEC103) && (fault_info != NULL) && (fault_info->item_num > 0))
    {
        // 故障信息与动作报文描述相同时，其实际值内容直接挂在动作报文名称后显示，原故障信息不再显示
        if ((trip_info != NULL) && (trip_info->item_num > 0))
        {
            for (i=0; i<trip_info->item_num; i++)
            {
                if (trip_info->items[i].time[0] == ' ') continue;    // 不处理跳闸报文
                
                max_len = 1024 - strlen(trip_info->items[i].name) - 1;
                tmp_str[0] = '\0';
                for (j=0; j<fault_info->item_num; j++)
                {
                    if (fault_info->items[j].valid_flag == 0) continue;
                        
                    if (strcmp(trip_info->items[i].name, fault_info->items[j].name) == 0)
                    {
                        strcat(tmp_str, " ");
                        strcat(tmp_str, fault_info->items[j].value);
                        fault_info->items[j].valid_flag = 0;
                    }
                }
                name_len=strlen(tmp_str);
                if (name_len > max_len) tmp_str[max_len] = '\0';
                strcat(trip_info->items[i].name, tmp_str);
            }
        }
        
        // 相同描述的故障信息其实际值内容合并显示
        for (i=0; i<fault_info->item_num-1; i++)
        {
            if (fault_info->items[i].valid_flag == 0) continue;

            max_len = 128 - strlen(fault_info->items[i].value) - 1;
            tmp_str[0] = '\0';
            for (j=i+1; j<fault_info->item_num; j++)
            {
                if (fault_info->items[j].valid_flag == 0) continue;
                    
                if (strcmp(fault_info->items[i].name, fault_info->items[j].name) == 0)
                {
                    strcat(tmp_str, " ");
                    strcat(tmp_str, fault_info->items[j].value);
                    fault_info->items[j].valid_flag = 0;
                }
            }
            name_len=strlen(tmp_str);
            if (name_len > max_len) tmp_str[max_len] = '\0';
            strcat(fault_info->items[i].value, tmp_str);
        }
        
        // 剔除无效的故障信息内容
        wr_index = 0;
        for (i=0; i<fault_info->item_num; i++)
        {
            if (fault_info->items[i].valid_flag == 0) continue;
            
            if(i != wr_index)
            {
                memcpy((void *)&(fault_info->items[wr_index]),(void *)&(fault_info->items[i]),sizeof(FAULT_ITEM));
/*                strcpy(fault_info->items[wr_index].name, fault_info->items[i].name);
                strcpy(fault_info->items[wr_index].value, fault_info->items[i].value);
                fault_info->items[wr_index].ref_index = fault_info->items[i].ref_index;
                fault_info->items[wr_index].valid_flag = fault_info->items[i].valid_flag;       */         
            }
            wr_index++;
        }
        fault_info->item_num = wr_index;            // 修正故障信息个数
    }
    
    fclose(fp);
    if (p_proc_cnt)
    {
        free(p_proc_cnt);
    }
    return find_flag;
}

// 从HDR文件中解析出故障前200ms状态量
int pretrigInfoFromHDR(char *file_name, HDR_PRETRIG_INFO *pretrig_info, DESCRIPTION **pretrig_info_description, char lang_type)
{
    int utf8_flag=0,language_type=0,name_len;
    char tmp_str[2048];
    PRETRIG_INFO_ITEM *pretrig_info_item;
    char *key_str;
    FILE *fp;

    if(pretrig_info != NULL)
    {
        pretrig_info->item_num=0;
        memset(pretrig_info->items,0,pretrig_info->max_num*sizeof(PRETRIG_INFO_ITEM));
    }

    // 打开HDR文件
    sprintf(tmp_str,"/home/wave/%sHDR",file_name);
    fp=fopen(tmp_str,"r");
    if(fp == NULL)
    {
        printf("HDR DBG Info : fopen file %s failed!\n",tmp_str);
        return 0;
    }

    // 判断文件的编码格式和语言类型
    if(myfgets(tmp_str,2048,fp) == NULL)
    {
        fclose(fp);
        return 0;
    }
    if(((Uint8)tmp_str[0] == 0xEF) && ((Uint8)tmp_str[1] == 0xBB) && ((Uint8)tmp_str[2] == 0xBF))
    {
        utf8_flag=1;
    }
    if(myfgets(tmp_str,2048,fp) == NULL)
    {
        fclose(fp);
        return 0;
    }
    key_str=strstr(tmp_str,"language_type=");
    if(key_str != NULL) language_type=atoi(key_str+14);

    // 故障前200ms状态量
    while(1)
    {
        if(myfgets(tmp_str,2048,fp) == NULL) break;
        
        if( (pretrig_info != NULL) && 
            (pretrig_info->item_num < pretrig_info->max_num) && 
            (strstr(tmp_str,"<PretrigInfo>") != NULL) )            // start of PretrigInfo
        {
            pretrig_info_item=pretrig_info->items+pretrig_info->item_num;

            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<name>","</name>");    // name
            if(key_str != NULL) convtDesc(pretrig_info_item->name,key_str,utf8_flag,language_type);

            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<value>","</value>");// value
            if(key_str != NULL) convtDesc(pretrig_info_item->value,key_str,utf8_flag,language_type);

            if(myfgets(tmp_str,2048,fp) == NULL) break;
            key_str=getStringByFormat(tmp_str,"<unit>","</unit>");    // unit
            if(key_str != NULL)
            {
                convtDesc(tmp_str,key_str,utf8_flag,language_type);
                strcat(pretrig_info_item->value,tmp_str);
                if(myfgets(tmp_str,2048,fp) == NULL) break;
            }

            key_str=getStringByFormat(tmp_str,"<index>","</index>");// index
            if(key_str != NULL) pretrig_info_item->ref_index=atoi(key_str);
            if(pretrig_info_item->ref_index >= pretrig_info->max_num)
            {
                pretrig_info_item->ref_index = 0;
            }
            else if((language_type != lang_type) && (pretrig_info_description != NULL))
            {
                key_str = descDesc(pretrig_info_description[pretrig_info_item->ref_index],lang_type);
                if(key_str != NULL)
                {
                    name_len = strlen(key_str);
                    if(name_len < 80)
                    {
                        memset(pretrig_info_item->name,0,80);
                        memcpy(pretrig_info_item->name,key_str,name_len);
                    }
                }
            }

            pretrig_info_item->valid_flag = 1;
            pretrig_info->item_num++;
        }
        else
        {
            if(strstr(tmp_str,"</FaultReport>") != NULL) break;
        }
    }

    fclose(fp);
    if (pretrig_info != NULL)
    {
        return pretrig_info->item_num;
    } 
    else
    {
        printf("HDR DBG Info : pretrig_info == NULL!\n");
        return 0;
    }
}


