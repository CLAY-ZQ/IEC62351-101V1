//#include "SysInclude.h"
//#include "PlatGlobal.h"
#include <unistd.h>
#include <stdio.h>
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
#include <stdarg.h>
#include <sys/time.h>
#include <time.h>
#include <arpa/inet.h>
#include <signal.h>
#include <math.h>
#include <dirent.h>
#include <pthread.h>
// #include <sqlite3.h>
#include "TypeDefine.h"
#include "FuncClock.h"
#include "FuncNorm.h"
#include "cJSON.h"
#include "enums.h"
#include "HMISub.h"
#include "setting.h"
#include "Hmicommon.h"
#include "WaveExtern.h"
#include "EventExtern.h"
#include "SRAMManager.h"
#include "ModDataManage_60870.h"
#include "ModProtocal_101S.h"
#include "_security.h"
#include "log.h"

//#include "ModHistory_60870.h"

MOD_DATAMANAGE_60870 g_MOD_DATAMANAGE_60870;

int getIdxFromDataArray(UINT32 gin,OBJ_DATA *array,int num)
{
    int i;
    for(i=0; i<num; i++)
    {
        if(gin == array[i].gin)
        {
            return i;
        }
    }
    return -1;
}

int getIdxFromSgArray(UINT32 gin,OBJ_SG *array,int num)
{
    int i;
    for(i=0; i<num; i++)
    {
        if(gin == array[i].gin)
        {
            return i;
        }
    }
    return -1;
}


//???????????
int countItemsInTbl_CFG(char *tbl_name)
{
    #if 0
    int ret,ret_num=0;
    char *err_msg;
    sqlite3 *db;
    sqlite3_stmt *stmt;
    char sql[64];

    //??????
    ret = sqlite3_open(NAME_DB_CFG,&db);
    if(ret != 0)
    {
        TRACE_DEBUG("DB_CFG open failed.\n");
        return -1;
    }
    //????
    //?????
    ret = sqlite3_exec(db,"BEGIN TRANSACTION;",NULL,NULL,&err_msg);
    if(ret != SQLITE_OK)
    {
        if(err_msg != NULL)
        {
            TRACE_DEBUG("SQL ERROR:%s\n",err_msg);
            sqlite3_free(err_msg);
        }
        sqlite3_close(db);
        return -1;
    }
    //???????
    memset(sql,0,64);
    sprintf(sql,"SELECT count(*) FROM %s;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select count(*) error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        //???
        sqlite3_step(stmt);
        //?????
        ret_num = sqlite3_column_int(stmt,0);
    }
    sqlite3_finalize(stmt);
    //???????
    ret = sqlite3_exec(db,"COMMIT;",NULL,NULL,&err_msg);
    if(ret != SQLITE_OK)
    {
        if(err_msg != NULL)
        {
            TRACE_DEBUG("SQL ERROR:%s\n",err_msg);
            sqlite3_free(err_msg);
        }
        sqlite3_close(db);
        return -1;
    }
    //???????
    sqlite3_close(db);
    #endif
    return 0;
}

void setOtherInfo(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    int cnt_co = 0;

    //co
    for(i = 0; i < dp->num_co_in_co_refer; i++)
    {
        //dp->obj_co[i].gin += dp->start_addr_co;
        // TRACE_DEBUG("co type[%d]", dp->obj_co[i].type);
        if(dp->obj_co[i].type == 0) 
        {
            dp->obj_co[i].ptr      = &(dp->co_logic2comm[cnt_co ++]);
        }
        else if(dp->obj_co[i].type == 2) //?????
        {
            dp->obj_co[i].info     = *getSettingInfoByName(dp->obj_co[i].name);
            dp->obj_co[i].val_sg   = *getDeviceSettingValue(dp->obj_co[i].info.grp,dp->obj_co[i].info.section,dp->obj_co[i].info.inf);
            dp->obj_co[i].dt       = DT_BOOL;
        }
    }
    //mx
    for(i = 0; i < dp->num_obj_mx; i++)
    {
        dp->obj_mx[i].gin += dp->start_addr_mx;
        dp->obj_mx[i].ptr      = dp->mx_value_ptr[i];
        dp->obj_mx[i].desc     = dp->mx_description[i];
        printf("mx[%d]: gin-%0x dz-%.3f coef: %.3f\n", i, dp->obj_mx[i].gin, 
        dp->obj_mx[i].deadzone, dp->obj_mx[i].coef);
    }

    //用于质量位的判断 0-有效1-无效
    if(dp->num_obj_mx == dp->num_obj_mx_quality)
    {
        for(i = 0; i < dp->num_obj_mx_quality; i++)
        {
            dp->obj_mx[i].quality_ptr = dp->mx_quality_value_ptr[i];
        }
    }

    //st
    for(i = 0; i < dp->num_obj_allst; i++)
    {
        // dp->obj_st[i].gin += dp->start_addr_st;
        dp->obj_allst[i].ptr  = dp->st_value_ptr[i];
    }
    
    if(dp->num_obj_allst == dp->num_obj_allst_quality)
    {
        for(i = 0; i < dp->num_obj_allst; i++)
        {
            dp->obj_allst[i].quality_ptr = dp->st_quality_value_ptr[i];
        }
    }

    //yt
    for(i = 0; i < dp->num_obj_yt; i++)
    {
        dp->obj_yt[i].gin += dp->start_addr_yt;
        dp->obj_yt[i].ptr      = &(dp->yt_logic2comm[i]);
    }
}

//???????????????
// void setOtherInfo(MOD_DATAMANAGE_60870 *dp)
// {
//     int i;
//     int cnt_co = 0;

//     //co
//     for(i = 0; i < dp->num_co_in_co_refer; i++)
//     {
//         dp->obj_co[i].gin += dp->start_addr_co;
//         if(dp->obj_co[i].type == 0) //??????
//         {
//             //?????
//             dp->obj_co[i].ptr      = &(dp->co_logic2comm[cnt_co ++]);
//         }
//         else if(dp->obj_co[i].type == 2) //?????
//         {
//             dp->obj_co[i].info     = *getSettingInfoByName(dp->obj_co[i].name);
//             dp->obj_co[i].val_sg   = *getDeviceSettingValue(dp->obj_co[i].info.grp,dp->obj_co[i].info.section,dp->obj_co[i].info.inf);
//             dp->obj_co[i].dt       = DT_BOOL;
//         }
//     }
//     //mx
//     for(i = 0; i < dp->num_obj_mx; i++)
//     {
        
//         dp->obj_mx[i].gin += (dp->start_addr_mx + i);
//         dp->obj_mx[i].ptr      = dp->mx_value_ptr[i];
//         dp->obj_mx[i].desc     = dp->mx_description[i];
//         TRACE_DEBUG("mx[%d]: gin-%0x dz-%.3f coef: %.3f\n", i, dp->obj_mx[i].gin, 
//             dp->obj_mx[i].deadzone, dp->obj_mx[i].coef);
//     }
//     //st
//     for(i = 0; i < dp->num_obj_st; i++)
//     {
//         dp->obj_st[i].gin += (dp->start_addr_st + i);
//         dp->obj_st[i].ptr  = dp->st_value_ptr[i];
//     }
//     //yt
//     for(i = 0; i < dp->num_obj_yt; i++)
//     {
//         dp->obj_yt[i].gin += dp->start_addr_yt;
//         dp->obj_yt[i].ptr      = &(dp->yt_logic2comm[i]);
//     }

//     for(i = 0; i < dp->num_obj_link_yt_val; i++)
//     {
//         dp->comm_yt_gin[i] += dp->start_addr_yt;
//     }

//     for(i = 0; i < dp->num_obj_link_yt_cnt; i++)
//     {
//         dp->comm_yt_cnt_gin[i] += dp->start_addr_yt;
//     }
// }

void setStDtIndex(MOD_DATAMANAGE_60870 *dp)
{
    int i, j;


    for(i = 0; i < dp->num_obj_allst; i++)
    {
        if(dp->obj_allst[i].dt == DT_UINT8)     
        {
            for(j = 0; j < dp->num_obj_allst; j++)
            {
                if(i == j)continue; 
                if(dp->obj_allst[i].gin == dp->obj_allst[j].gin)        
                {
                    dp->obj_allst[i].dt_index = j;      
                    break;
                }
            }
        }
        else
        {
            dp->obj_allst[i].dt_index = -1;
        }
    }
}

void setObjSt(MOD_DATAMANAGE_60870 *dp)
{
    int i, j, index = 0;
    int s_dot_num = 0, d_dot_num = 0, st_num;

    /*???????????????????????????????*/
    for(i = 0; i < dp->num_obj_allst; i++)
    {
        if(dp->obj_allst[i].dt == DT_UINT8)
        {
            d_dot_num++;
        }
        else
        {
            s_dot_num++;
        }
    }

    st_num = s_dot_num + d_dot_num / 2;     //??????????????????????????????????
    dp->num_obj_st = st_num;
    printf("dp->num_obj_st: %d dp->num_obj_allst:%d\n", dp->num_obj_st, dp->num_obj_allst);

    dp->obj_st = (OBJ_DATA*)calloc(st_num, sizeof(OBJ_DATA));

    for(i = 0; i <  dp->num_obj_allst; i++)
    {
        if(dp->obj_allst[i].dt == DT_UINT8)
        {
            for(j = 0; j < index; j++)
            {
                if(dp->obj_allst[i].gin == dp->obj_st[j].gin)
                {
                    break;
                }
            }
            if(j != index)continue;
            dp->obj_allst[i].ddt_index[0] = i;
            dp->obj_allst[i].ddt_index[1] = dp->obj_allst[i].dt_index;
            dp->obj_st[index++] = dp->obj_allst[i];
        }
        else
        {
            dp->obj_allst[i].ddt_index[0] = -1;
            dp->obj_allst[i].ddt_index[1] = -1;
            dp->obj_st[index++] = dp->obj_allst[i];
        }
    }
}

//????soe???
void setSoeMsg(MOD_DATAMANAGE_60870 *dp)
{
    int i,j,ret;
    char item_name1[NAME_STRING_LEN];
    char item_name2[NAME_STRING_LEN];
    
    /*dnv测试用*/
    for(j=0; j<dp->st_refer_table->num; j++)
    {
    	dp->obj_allst[j].table=255;
    }
    
    for(i=0; i<dp->trip_refer_table->num; i++)         //st??????????????????, ????????????????
    {
        if( getSignalName (dp->trip_refer_table->item[i], item_name1)<0)
            continue;

        for(j=0; j<dp->st_refer_table->num; j++)
        {
            if(getSignalName (dp->st_refer_table->item[j], item_name2)<0)
                continue;

            if(strcmp(item_name2, item_name1) == 0)
            {
                dp->obj_allst[j].table=1;       //??????
                dp->obj_allst[j].item_no=i;     //????е???????
                //printf(" item_name1 = %s\n",item_name1);
                //printf("item_name2 = %s\n",item_name2);
                //printf("trip table = %d no= %d\n",dp->obj_allst[j].table, dp->obj_allst[j].item_no);

            }
        }

    }

    for(i=0; i<dp->soe_refer_table->num; i++)            //st???????????λ?????, ????????????????  
    {
        ret = getSignalName (dp->soe_refer_table->item[i], item_name1);
        if(ret<0)continue;

        for(j=0; j<dp->st_refer_table->num; j++)
        {
            ret = getSignalName (dp->st_refer_table->item[j], item_name2);
            if(ret<0)continue;

            if(strcmp(item_name2, item_name1) == 0)
            {
                dp->obj_allst[j].table=2;
                dp->obj_allst[j].item_no=i;
                //printf("item_name1 = %s\n",item_name1);
                //printf("item_name2 = %s\n",item_name2);
                //printf("binchg table = %d no= %d\n",dp->obj_allst[j].table, dp->obj_allst[j].item_no);
            }
        }

    }

    for(i=0; i<dp->self_refer_table->num; i++)          //st?????????????????, ????????????????
    {
        ret = getSignalName (dp->self_refer_table->item[i], item_name1);
        if(ret<0)continue;

        for(j=0; j<dp->st_refer_table->num; j++)
        {
            ret = getSignalName (dp->st_refer_table->item[j], item_name2);
            if(ret<0)continue;

            if(strcmp(item_name2, item_name1) == 0)
            {
                dp->obj_allst[j].table=3;
                dp->obj_allst[j].item_no=i;
                //printf("item_name1 = %s\n",item_name1);
                //printf("item_name2 = %s\n",item_name2);
                //printf("self table = %d no= %d\n",dp->obj_allst[j].table, dp->obj_allst[j].item_no);
            }
        }

    }
}

//????soe???
// void setSoeMsg(MOD_DATAMANAGE_60870 *dp)
// {
//     int i,j,ret;
//     char item_name1[NAME_STRING_LEN];
//     char item_name2[NAME_STRING_LEN];
    
//      //?????st??table??item
//      for(i=0; i<dp->trip_refer_table->num; i++)
//     {
//         if( getSignalName (dp->trip_refer_table->item[i], item_name1)<0)
//             continue;

//         for(j=0; j<dp->st_refer_table->num; j++)
//         {
//             if(getSignalName (dp->st_refer_table->item[j], item_name2)<0)
//                 continue;

//             if(strcmp(item_name2, item_name1) == 0)
//             {
//                 dp->obj_st[j].table=1;
//                 dp->obj_st[j].item_no=i;
//                 TRACE_DEBUG(" item_name1 = %s\n",item_name1);
//                 TRACE_DEBUG("item_name2 = %s\n",item_name2);
//                 TRACE_DEBUG("trip table = %d no= %d\n",dp->obj_st[j].table, dp->obj_st[j].item_no);

//             }
//         }

//     }

//     for(i=0; i<dp->soe_refer_table->num; i++)
//     {
//         ret = getSignalName (dp->soe_refer_table->item[i], item_name1);
//         if(ret<0)continue;

//         for(j=0; j<dp->st_refer_table->num; j++)
//         {
//             ret = getSignalName (dp->st_refer_table->item[j], item_name2);
//             if(ret<0)continue;

//             if(strcmp(item_name2, item_name1) == 0)
//             {
//                 dp->obj_st[j].table=2;
//                 dp->obj_st[j].item_no=i;
//                 TRACE_DEBUG("item_name1 = %s\n",item_name1);
//                 TRACE_DEBUG("item_name2 = %s\n",item_name2);
//                 TRACE_DEBUG("binchg table = %d no= %d\n",dp->obj_st[j].table, dp->obj_st[j].item_no);
//             }
//         }

//     }

//     for(i=0; i<dp->self_refer_table->num; i++)
//     {
//         ret = getSignalName (dp->self_refer_table->item[i], item_name1);
//         if(ret<0)continue;

//         for(j=0; j<dp->st_refer_table->num; j++)
//         {
//             ret = getSignalName (dp->st_refer_table->item[j], item_name2);
//             if(ret<0)continue;

//             if(strcmp(item_name2, item_name1) == 0)
//             {
//                 dp->obj_st[j].table=3;
//                 dp->obj_st[j].item_no=i;
//                 TRACE_DEBUG("item_name1 = %s\n",item_name1);
//                 TRACE_DEBUG("item_name2 = %s\n",item_name2);
//                 TRACE_DEBUG("self table = %d no= %d\n",dp->obj_st[j].table, dp->obj_st[j].item_no);
//             }
//         }
//     }
// }


int parse60870cfg(MOD_DATAMANAGE_60870 *dp)
{
    #if 0
    int i,ret,num,idx;
    int cnt_co=0;
    char *err_msg;
    sqlite3 *db;
    sqlite3_stmt *stmt;
    char sql[256];
    char tbl_name[64];
    char *sqlite_text_val;
    FLOAT32 val_f;
    VALUE *val;
    VAL_4B vn;
    FLOAT32 dz;
    SETTING *info;
    DESCRIPTION *p_signal_desc;

    ///??????
    ret = sqlite3_open(NAME_DB_CFG,&db);
    if(ret != 0)
    {
        TRACE_DEBUG("DB_CFG open failed.\n");
        return -1;
    }
    ///????
    //?????
    ret = sqlite3_exec(db,"BEGIN TRANSACTION;",NULL,NULL,&err_msg);
    if(ret != SQLITE_OK)
    {
        if(err_msg != NULL)
        {
            TRACE_DEBUG("SQL ERROR:%s\n",err_msg);
            sqlite3_free(err_msg);
        }
        sqlite3_close(db);
        return -1;
    }
    //???????
    ///MX
    sprintf(tbl_name,"%s",NAME_TBL_60870S_MX);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_mx = num;
    TRACE_DEBUG("dp->num_obj_mx = %d\n",num);
    dp->obj_mx = (OBJ_DATA*)calloc(num,sizeof(OBJ_DATA));
    if(dp->obj_mx==NULL)
    {
        TRACE_DEBUG("dp->obj_mx calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT saddr,type,vn,dz FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("MX:id\tsaddr\ttype\tvn\tdz\tdeadzone\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            TRACE_DEBUG("111\n");

            //?????
            dp->obj_mx[i].ptr      = dp->mx_value_ptr[i];
            dp->obj_mx[i].desc     = dp->mx_description[i];
            dp->obj_mx[i].gin      = sqlite3_column_int(stmt,0) + dp->start_addr_mx;
            dp->obj_mx[i].dt       = getDTbyType((char *)sqlite3_column_text(stmt,1));
            dp->obj_mx[i].deadzone = 0;
            vn.f = 0;
            dz = 0;
            TRACE_DEBUG("222\n");

            sqlite_text_val = (char *)sqlite3_column_text(stmt,2);
            if(sqlite_text_val != NULL)
            {
                val_f = strtof(sqlite_text_val,NULL);
                if(val_f == 0)
                {
                    info = getSettingInfoByName(sqlite_text_val);
                    val = getDeviceSettingValue(info->grp,info->section,info->inf);
                    vn.f = val->value.f_value;
                }
                else
                {
                    vn.f = val_f;
                }
            }
			            TRACE_DEBUG("333\n");

            sqlite_text_val = (char *)sqlite3_column_text(stmt,3);
            if(sqlite_text_val != NULL)
            {
                val_f = strtof(sqlite_text_val,NULL);
                if(val_f == 0)
                {
                    info = getSettingInfoByName(sqlite_text_val);
                    val = getDeviceSettingValue(info->grp,info->section,info->inf);
                    dz = val->value.f_value;
                }
                else
                {
                    dz = val_f;
                }
            }
						            TRACE_DEBUG("444\n");

            dp->obj_mx[i].deadzone = vn.f * dz;
            //????type???????dt????
            TRACE_DEBUG("%d\t%d\t%d\t%s\t%s\t%.3f\n",i,dp->obj_mx[i].gin,dp->obj_mx[i].dt,(char *)sqlite3_column_text(stmt,2),(char *)sqlite3_column_text(stmt,3),dp->obj_mx[i].deadzone);
        }
    }
    sqlite3_finalize(stmt);
    ///ST
    sprintf(tbl_name,"%s",NAME_TBL_60870S_ST);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_st = num;
    TRACE_DEBUG("dp->num_obj_st = %d\n",num);
    dp->obj_st = (OBJ_DATA*)calloc(num,sizeof(OBJ_DATA));
    if(dp->obj_st==NULL)
    {
        TRACE_DEBUG("dp->obj_st calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT saddr,type FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("ST:id\tsaddr\ttype\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            //?????
            dp->obj_st[i].ptr      = dp->st_value_ptr[i];
            dp->obj_st[i].gin      = sqlite3_column_int(stmt,0) + dp->start_addr_st;
            dp->obj_st[i].dt       = getDTbyType((char *)sqlite3_column_text(stmt,1));
            //????type???????dt????
            TRACE_DEBUG("%d\t%d\t%d\n",i,dp->obj_st[i].gin,dp->obj_st[i].dt);
        }
    }
    sqlite3_finalize(stmt);
    ///CO
    sprintf(tbl_name,"%s",NAME_TBL_60870S_CO);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_co = num;
    TRACE_DEBUG("dp->num_obj_co = %d\n",num);
    dp->obj_co = (OBJ_CO*)calloc(num,sizeof(OBJ_CO));
    if(dp->obj_co==NULL)
    {
        TRACE_DEBUG("dp->obj_co calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT saddr,name FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("CO:id\tsaddr\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            dp->obj_co[i].type     = dp->co_type[i];
            dp->obj_co[i].gin      = sqlite3_column_int(stmt,0) + dp->start_addr_co;

            if(dp->obj_co[i].type == 0) //??????
            {
                //?????
                dp->obj_co[i].ptr      = &(dp->co_logic2comm[cnt_co ++]);
                //????type???????dt????
                TRACE_DEBUG("%d\t%d\t%d\n",i,dp->obj_co[i].gin);
            }
            else if(dp->obj_co[i].type == 1) //????
            {

            }
            else if(dp->obj_co[i].type == 2) //?????
            {
                sqlite_text_val        = (char *)sqlite3_column_text(stmt,1);
                dp->obj_co[i].info     = *getSettingInfoByName(sqlite_text_val);
                dp->obj_co[i].val_sg   = *getDeviceSettingValue(dp->obj_co[i].info.grp,dp->obj_co[i].info.section,dp->obj_co[i].info.inf);
                dp->obj_co[i].dt       = DT_BOOL;
            }
        }
    }
    sqlite3_finalize(stmt);
    ///ENER
    sprintf(tbl_name,"%s",NAME_TBL_60870S_ENER);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_ener = num;
    TRACE_DEBUG("dp->num_obj_ener = %d\n",num);
    dp->obj_ener = (OBJ_DATA*)calloc(num,sizeof(OBJ_DATA));
    if(dp->obj_ener==NULL)
    {
        TRACE_DEBUG("dp->obj_ener calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT saddr,type FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("ENER:id\tsaddr\ttype\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            //?????
            dp->obj_ener[i].ptr      = dp->ener_value_ptr[i];
            dp->obj_ener[i].desc     = dp->ener_description[i];
            dp->obj_ener[i].gin      = sqlite3_column_int(stmt,0) + dp->start_addr_ener;
            dp->obj_ener[i].dt       = getDTbyType((char *)sqlite3_column_text(stmt,1));
            //????type???????dt????
            TRACE_DEBUG("%d\t%d\t%d\n",i,dp->obj_ener[i].gin,dp->obj_ener[i].dt);
        }
    }
    sqlite3_finalize(stmt);
    ///SG
    sprintf(tbl_name,"%s",NAME_TBL_60870S_SG);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_sg = num;
    TRACE_DEBUG("dp->num_obj_sg = %d\n",num);
    dp->obj_sg = (OBJ_SG*)calloc(num,sizeof(OBJ_SG));
    if(dp->obj_sg==NULL)
    {
        TRACE_DEBUG("dp->obj_sg calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT name,saddr,type,rw FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("SG:id\tsaddr\ttype\trw\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            //?????
            sqlite_text_val        = (char *)sqlite3_column_text(stmt,0);
            dp->obj_sg[i].info     = *getSettingInfoByName(sqlite_text_val);
            dp->obj_sg[i].val      = *getDeviceSettingValue(dp->obj_sg[i].info.grp,dp->obj_sg[i].info.section,dp->obj_sg[i].info.inf);
            dp->obj_sg[i].gin      = sqlite3_column_int(stmt,1) + dp->start_addr_sg;
            dp->obj_sg[i].dt       = getDTbyType((char *)sqlite3_column_text(stmt,2));
            dp->obj_sg[i].rw.ui    = sqlite3_column_int(stmt,3);
            //????type???????dt????
            TRACE_DEBUG("%d\t%d\t%d\t%d\n",i,dp->obj_sg[i].gin,dp->obj_sg[i].dt,dp->obj_sg[i].rw.ui);
        }
    }
    sqlite3_finalize(stmt);
    dp->obj_section.info = *getSettingInfoByName("B01.MACRO_SECTION");
    dp->obj_section.val = *getDeviceSettingValue(dp->obj_section.info.grp,dp->obj_section.info.section,dp->obj_section.info.inf);
    p_signal_desc = getSignalDesc("B01.MACRO_SECTION");
    if(p_signal_desc==NULL)
    {
        TRACE_DEBUG("Cannot get section description\n");
        return -1;
    }
    dp->max_section = (Uint8)p_signal_desc->config.d_float.max;
    ///SOE
    sprintf(tbl_name,"%s",NAME_TBL_60870S_SOE);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_cfg_soe = num;
    TRACE_DEBUG("dp->num_obj_cfg_soe = %d\n",num);
    dp->obj_cfg_soe = (OBJ_DATA*)calloc(num,sizeof(OBJ_DATA));
    if(dp->obj_cfg_soe==NULL)
    {
        TRACE_DEBUG("dp->obj_cfg_soe calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT id FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("SOE:id\tsaddr\ttype\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            //?????
            idx = sqlite3_column_int(stmt,0);
            if(idx >= 0 && idx < dp->num_obj_st)
            {
                dp->obj_cfg_soe[i] = dp->obj_st[idx];
                TRACE_DEBUG("%d\t%d\t%d\n",i,dp->obj_cfg_soe[i].gin,dp->obj_cfg_soe[i].dt);
            }
            else
            {
                dp->obj_cfg_soe[i].gin = -1;
            }
        }
    }
    sqlite3_finalize(stmt);
    ///FAULT
    //ST
    sprintf(tbl_name,"%s",NAME_TBL_60870S_EVENT_ST);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_cfg_trip = num;
    TRACE_DEBUG("dp->num_obj_cfg_trip = %d\n",num);
    dp->obj_cfg_trip = (OBJ_DATA*)calloc(num,sizeof(OBJ_DATA));
    if(dp->obj_cfg_trip==NULL)
    {
        TRACE_DEBUG("dp->obj_cfg_trip calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT id,st_id FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("EV ST:id\tst_id\tsaddr\ttype\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            //?????
            idx = sqlite3_column_int(stmt,1);
            if(idx >= 0 && idx < dp->num_obj_st)
            {
                dp->obj_cfg_trip[i] = dp->obj_st[idx];
                TRACE_DEBUG("%d\t%d\t%d\t%d\n",i,sqlite3_column_int(stmt,1),dp->obj_cfg_trip[i].gin,dp->obj_cfg_trip[i].dt);
            }
            else
            {
                dp->obj_cfg_trip[i].gin = -1;
            }
        }
    }
    sqlite3_finalize(stmt);
    //MX
    sprintf(tbl_name,"%s",NAME_TBL_60870S_EVENT_MX);
    num = countItemsInTbl_CFG(tbl_name);
    dp->num_obj_cfg_fault = num;
    TRACE_DEBUG("dp->num_obj_cfg_fault = %d\n",num);
    dp->obj_cfg_fault = (OBJ_DATA*)calloc(num,sizeof(OBJ_DATA));
    if(dp->obj_cfg_fault==NULL)
    {
        TRACE_DEBUG("dp->obj_cfg_fault calloc failed!\n");
        return -1;
    }
    memset(sql,0,256);
    sprintf(sql,"SELECT id,mx_id FROM %s ORDER by id;",tbl_name);
    //TRACE_DEBUG("%s\n",sql);
    ret = sqlite3_prepare(db,sql,strlen(sql),&stmt,NULL);
    if(ret)
    {
        TRACE_DEBUG("%s select error:prepare ret = %d, err_msg = %s\n",tbl_name,ret,sqlite3_errmsg(db));
    }
    else
    {
        TRACE_DEBUG("EV MX:id\tmx_id\tsaddr\ttype\n");
        TRACE_DEBUG("-----------------------------------------\n");
        for(i=0; i<num; i++)
        {
            //???
            ret = sqlite3_step(stmt);
            if(ret != SQLITE_ROW)
            {
                TRACE_DEBUG("%s Select WARN:%d\n****** Get result num less than %d, but %d.\n",tbl_name,ret,num,i);
                break;
            }
            //?????
            idx = sqlite3_column_int(stmt,1);
            if(idx >= 0 && idx < dp->num_obj_mx)
            {
                dp->obj_cfg_fault[i] = dp->obj_mx[idx];
                TRACE_DEBUG("%d\t%d\t%d\t%d\n",i,sqlite3_column_int(stmt,1),dp->obj_cfg_fault[i].gin,dp->obj_cfg_fault[i].dt);
            }
            else
            {
                dp->obj_cfg_fault[i].gin = -1;
            }
        }
    }
    sqlite3_finalize(stmt);
    ///???????
    ret = sqlite3_exec(db,"COMMIT;",NULL,NULL,&err_msg);
    if(ret != SQLITE_OK)
    {
        if(err_msg != NULL)
        {
            TRACE_DEBUG("SQL ERROR:%s\n",err_msg);
            sqlite3_free(err_msg);
        }
        sqlite3_close(db);
        return -1;
    }
    ///???????
    sqlite3_close(db);
    #endif
    return 0;
}
//???VALUE????
void showVALUE(ENUM_DT dt,VALUE *ptr)
{
    switch(dt)
    {
    case DT_NULL:
        TRACE_DEBUG("NULL");
        break;
    case DT_BOOL:
        TRACE_DEBUG("%d",(INT8)(ptr->value.f_value));
        break;
    case DT_INT8:
        TRACE_DEBUG("%d",(INT8)(ptr->value.f_value));
        break;
    case DT_UINT8:
        TRACE_DEBUG("%u",(UINT8)(ptr->value.f_value));
        break;
    case DT_INT16:
        TRACE_DEBUG("%d",(INT16)(ptr->value.f_value));
        break;
    case DT_UINT16:
        TRACE_DEBUG("%u",(UINT16)(ptr->value.f_value));
        break;
    case DT_INT32:
        TRACE_DEBUG("%d",(INT32)(ptr->value.f_value));
        break;
    case DT_UINT32:
        TRACE_DEBUG("%u",(UINT32)(ptr->value.f_value));
        break;
    case DT_INT64:
        TRACE_DEBUG("%ld",(INT64)(ptr->value.f_value));
        break;
    case DT_UINT64:
        TRACE_DEBUG("%lu",(UINT64)(ptr->value.f_value));
        break;
    case DT_HEX:
        TRACE_DEBUG("0x%08x",(UINT64)(ptr->value.f_value));
        break;
    case DT_FLOAT32:
        TRACE_DEBUG("%f",(FLOAT32)(ptr->value.f_value));
        break;
    case DT_FLOAT64:
        TRACE_DEBUG("%f",(FLOAT64)(ptr->value.f_value));
        break;
    case DT_BLOB:
    case DT_IP_ADDR:
    case DT_MAC_ADDR:
    case DT_STRING:
        TRACE_DEBUG("%s",(ptr->value.s_value));
        break;
    }
}
//???VALUE????
VAL_8B getVALUE(ENUM_DT dt,VALUE *ptr)
{
    VAL_8B val;
    switch(dt)
    {
    case DT_NULL:
        //TRACE_DEBUG("NULL");
        break;
    case DT_BOOL:
        val.uc[0] = (UINT8)(ptr->value.f_value);//TRACE_DEBUG("%d",(INT8)(ptr->value.f_value));
        break;
    case DT_INT8:
        val.c[0] = (INT8)(ptr->value.f_value);//TRACE_DEBUG("%d",(INT8)(ptr->value.f_value));
        break;
    case DT_UINT8:
        val.uc[0] = (UINT8)(ptr->value.f_value);//TRACE_DEBUG("%u",(UINT8)(ptr->value.f_value));
        break;
    case DT_INT16:
        val.s[0] = (INT16)(ptr->value.f_value);//TRACE_DEBUG("%d",(INT16)(ptr->value.f_value));
        break;
    case DT_UINT16:
        val.us[0] = (UINT16)(ptr->value.f_value);//TRACE_DEBUG("%u",(UINT16)(ptr->value.f_value));
        break;
    case DT_INT32:
        val.i = (INT32)(ptr->value.f_value);//TRACE_DEBUG("%d",(INT32)(ptr->value.f_value));
        break;
    case DT_UINT32:
        val.ui = (UINT32)(ptr->value.f_value);//TRACE_DEBUG("%u",(UINT32)(ptr->value.f_value));
        break;
    case DT_INT64:
        val.l = (INT64)(ptr->value.f_value);//TRACE_DEBUG("%ld",(INT64)(ptr->value.f_value));
        break;
    case DT_UINT64:
        val.ul = (UINT64)(ptr->value.f_value);//TRACE_DEBUG("%lu",(UINT64)(ptr->value.f_value));
        break;
    case DT_HEX:
        val.us[0] = (UINT16)(ptr->value.f_value);//TRACE_DEBUG("0x%08x",(UINT64)(ptr->value.f_value));
        break;
    case DT_FLOAT32:
        val.f = (FLOAT32)(ptr->value.f_value);//TRACE_DEBUG("%f",(FLOAT32)(ptr->value.f_value));
        break;
    case DT_FLOAT64:
        val.d = (FLOAT64)(ptr->value.f_value);//TRACE_DEBUG("%f",(FLOAT64)(ptr->value.f_value));
        break;
    case DT_BLOB:
    case DT_IP_ADDR:
    case DT_MAC_ADDR:
    case DT_STRING:
        //TRACE_DEBUG("%s",(ptr->value.s_value));
        break;
    }
    return val;
}

VALUE setVALUE(ENUM_DT dt,VAL_8B *ptr)
{
    VALUE val;

    val.value.f_value = 0;

    switch(dt)
    {
    case DT_NULL:
        //TRACE_DEBUG("NULL");
        break;
    case DT_BOOL:
        val.value.f_value = (double)(ptr->uc[0]);//TRACE_DEBUG("%d",(INT8)(ptr->value.f_value));
        break;
    case DT_INT8:
        val.value.f_value = (double)(ptr->c[0]);//TRACE_DEBUG("%d",(INT8)(ptr->value.f_value));
        break;
    case DT_UINT8:
        val.value.f_value = (double)(ptr->uc[0]);//TRACE_DEBUG("%u",(UINT8)(ptr->value.f_value));
        break;
    case DT_INT16:
        val.value.f_value = (double)(ptr->s[0]);//TRACE_DEBUG("%d",(INT16)(ptr->value.f_value));
        break;
    case DT_UINT16:
        val.value.f_value = (double)(ptr->us[0]);//TRACE_DEBUG("%u",(UINT16)(ptr->value.f_value));
        break;
    case DT_INT32:
        val.value.f_value = (double)(ptr->i);//TRACE_DEBUG("%d",(INT32)(ptr->value.f_value));
        break;
    case DT_UINT32:
        val.value.f_value = (double)(ptr->ui);//TRACE_DEBUG("%u",(UINT32)(ptr->value.f_value));
        break;
    case DT_INT64:
        val.value.f_value = (double)(ptr->l);//TRACE_DEBUG("%ld",(INT64)(ptr->value.f_value));
        break;
    case DT_UINT64:
        val.value.f_value = (double)(ptr->ul);//TRACE_DEBUG("%lu",(UINT64)(ptr->value.f_value));
        break;
    case DT_HEX:
        val.value.f_value = (double)(ptr->us[0]);//TRACE_DEBUG("0x%08x",(UINT64)(ptr->value.f_value));
        break;
    case DT_FLOAT32:
        val.value.f_value = (double)(ptr->f);//TRACE_DEBUG("%f",(FLOAT32)(ptr->value.f_value));
        break;
    case DT_FLOAT64:
        val.value.f_value = (double)(ptr->d);//TRACE_DEBUG("%f",(FLOAT64)(ptr->value.f_value));
        break;
    case DT_BLOB:
    case DT_IP_ADDR:
    case DT_MAC_ADDR:
    case DT_STRING:
        //TRACE_DEBUG("%s",(ptr->value.s_value));
        break;
    }
    return val;
}

int newLinkPtrCoVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    char local_buf[64];
    unsigned int local_value;
    int num_co=0,num_reset=0,num_sbar=0;

    if(dp==NULL)
    {
        TRACE_DEBUG("dp is null or is already inited!\n");
        return -1;
    }

    if(dp->co_refer_table==NULL) return -1;
    if(dp->co_refer_table->num==0) return 0;
#if 0
    //dp->p_telectrl_logic2comm = (LOGIC2COMM *)calloc(dp->telectrl_refer_table->num,sizeof(LOGIC2COMM));
    dp->co_logic2comm = (LOGIC2COMM *)calloc(dp->co_refer_table->num,sizeof(LOGIC2COMM));

    for(i=0; i<dp->co_refer_table->num; i++)
    {
        if(getSignalName(dp->co_refer_table->item[i],name)<0)
        {
            TRACE_DEBUG("item[%d]:%s get name failed\n", i, dp->co_refer_table->item[i]);
            return -1;
        }
        linkDigitalOrder(dp->co_logic2comm+i,name,i,IEC101_COMM_ID,NULL,NULL);
    }
#endif
    dp->co_type = (UINT32 *)calloc(dp->co_refer_table->num,sizeof(UINT32));
    dp->obj_co = (OBJ_CO *)calloc(dp->co_refer_table->num, sizeof(OBJ_CO));
    for(i=0; i<dp->co_refer_table->num; i++)
    {
//        if(getSignalName(dp->co_refer_table->item[i],name)<0)
//        {
//            TRACE_DEBUG("item[%d]:%s get name failed\n", i, dp->co_refer_table->item[i]);
//            return -1;
//        }
        TRACE_DEBUG("co_refer_table %d item = %s\n",i,dp->co_refer_table->item[i]);
        if(getSignalAttribute(dp->co_refer_table->item[i], TYPE_CO_REFER_INDEX1, local_buf)<0)      
        {
            TRACE_EXCEPTION_SLAVE("getSignalAttribute co_refer_table %s attr [%d] =%s error!",dp->co_refer_table->item[i], i, local_buf);
            return NORMAL_ERROR;
        }
        else
        {
            if(sscanf(local_buf,"%u", &local_value)==0)
            {
                TRACE_EXCEPTION_SLAVE("sscanf trig_refer_table[%d]=%s error!", i, local_buf);
                return NORMAL_ERROR;
            }
            else
            {
                dp->co_type[i] = local_value;
                dp->obj_co[i].type = local_value;
            }
        }

        if(local_value == 0)    
        {
            num_co ++;
        }
        else if(local_value == 1)   
        {
            num_reset ++;
        }
        else if(local_value == 2)       
        {
            num_sbar ++;
        }
    }
    TRACE_DEBUG("co_refer_table has %d co, %d reset, %d sbar.\n",num_co,num_reset,num_sbar);

    // dp->obj_co->ptr = (LOGIC2COMM *)calloc(num_co, sizeof(LOGIC2COMM));
    // TRACE_DEBUG("dp->obj_co->ptr = %d", dp->obj_co->ptr);

    dp->co_logic2comm = (LOGIC2COMM *)calloc(num_co,sizeof(LOGIC2COMM));
    TRACE_DEBUG("dp->co_logic2comm = %d", dp->co_logic2comm);

    dp->num_co_in_co_refer = num_co;

    
    num_co = 0;
    dp->pt_reset_in_co_refer = CO_NO_RESET;
    for(i=0; i<dp->co_refer_table->num; i++)
    {
        if(getSignalName(dp->co_refer_table->item[i],name)<0)
        {
            TRACE_DEBUG("item[%d]:%s get name failed\n", i, dp->co_refer_table->item[i]);
            return -1;
        }
        if(dp->co_type[i] == 0)
        {
            // TRACE_DEBUG("logic2comm addr = %p", dp->co_logic2comm+num_co);
            // linkDigitalOrder(dp->obj_co->ptr+num_co,name,i,IEC101_COMM_ID,NULL,NULL);
            linkDigitalOrder(dp->co_logic2comm+num_co, name,i,IEC101_COMM_ID,NULL,NULL);
            TRACE_DEBUG("dp->obj_co->ptr = %d", dp->co_logic2comm+num_co);
            num_co ++;
        }
        else if(local_value == 1) 
        {
            dp->pt_reset_in_co_refer = i;
        }
    }
    return 0;
}

int newLinkPtrSgVar(MOD_DATAMANAGE_60870 *dp)
{
    if(!dp) {TRACE_DEBUG("dp is NULL"); return -1;}
    // if((!dp->sg_refer_table) || (!dp->sg_refer_table->num)) return -1;

    if(!dp->sg_refer_table) return -1;


    int i;
    char name[NAME_STRING_LEN];

    dp->num_obj_sg = dp->sg_refer_table->num;
    if(dp->num_obj_sg == 0) return 0;

    dp->obj_sg = (OBJ_SG *)calloc(dp->num_obj_sg, sizeof(OBJ_SG));
    if(!dp->obj_sg) {TRACE_DEBUG("mem error"); return -1;}

    for ( i = 0; i < dp->num_obj_sg; i++)
    {
        if(getSignalName(dp->sg_refer_table->item[i], name) < 0)
        {
            TRACE_DEBUG("Item[%d] >> Item = %s Get Signal Name Error", i, dp->sg_refer_table->item[i]);
            continue;
        }
        dp->obj_sg[i].dt = DT_FLOAT32;
        dp->obj_sg[i].info = *getSettingInfoByName(name);
        dp->obj_sg[i].val = *getDeviceSettingValue(dp->obj_sg[i].info.grp, dp->obj_sg[i].info.section, dp->obj_sg[i].info.inf);
    }
    return 0;
}


int newLinkInPtrMxVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp==NULL)
    {
        TRACE_DEBUG("dp is null or is already inited!\n");
        return -1;
    }

    if(dp->mx_refer_table==NULL) return -1;
    if(dp->mx_refer_table->num==0) return 0;

#if 1
    dp->mx_value_ptr = (SIGNAL_VALUE**)calloc(dp->mx_refer_table->num,sizeof(SIGNAL_VALUE*));       
    if(dp->mx_value_ptr==NULL)
    {
        TRACE_DEBUG("mx_value_ptr calloc NULL!\n");
        return -1;
    }

    dp->num_obj_mx = dp->mx_refer_table->num;                  
    TRACE_DEBUG("dp->num_obj_mx = %d\n",dp->mx_refer_table->num);
    dp->obj_mx = (OBJ_DATA*)calloc(dp->mx_refer_table->num,sizeof(OBJ_DATA));

    dp->mx_description = (DESCRIPTION **)calloc(dp->mx_refer_table->num,sizeof(DESCRIPTION *));    
    if(dp->mx_description==NULL)
    {
        TRACE_DEBUG("mx_description calloc NULL!\n");
        return -1;
    }
    if(copySignalDecs(dp->mx_description,dp->mx_refer_table)<0)
    {
        TRACE_DEBUG("mx_description copy error!\n");
        return -1;
    }

    char str_attr[32] = {};
    FLOAT32 f_attr = 0;
    UINT16  ui_attr = 0;
    Uint16  gin;
    for(i=0; i<dp->mx_refer_table->num; i++)
    {
        TRACE_DEBUG("Signal Desc >> [normal = %.2f  prm = %.2f]", dp->mx_description[i]->config.d_float.norm, dp->mx_description[i]->config.d_float.prm);
        if(getSignalName(dp->mx_refer_table->item[i],name)<0)
        {
            TRACE_DEBUG("item[%d]:%s get name failed", i, dp->mx_refer_table->item[i]);
            return -1;
        }
        dp->obj_mx[i].dt = getDTbyType(TYPE_NAME_FLOAT32);
        linkSignalInWithPtr((Component *)dp,(void**)(dp->mx_value_ptr+i),name);     
        
        if(getSignalAttribute(dp->mx_refer_table->item[i], TYPE_REFER_INDEX1, str_attr) < 0)          
        {
            TRACE_DEBUG("item[%d] %s Get Attr Failed", i, dp->mx_refer_table->item[i]);
            continue;
        }
        else
        {
            TRACE_DEBUG("str_attr = %s", str_attr);
            sscanf(str_attr, "%d", &gin);
            dp->obj_mx[i].gin = gin;
        }

        if(getSignalAttribute(dp->mx_refer_table->item[i], TYPE_REFER_INDEX2, str_attr) < 0)          
        {
            TRACE_DEBUG("item[%d] %s Get Data Type Failed", i, dp->mx_refer_table->item[i]);
            continue;
        }
        else
        {
            TRACE_DEBUG("datatype = %s", str_attr);
            sscanf(str_attr, "%f", &f_attr);
            dp->obj_mx[i].deadzone = f_attr;
        }

        //????3???????
        if(getSignalAttribute(dp->mx_refer_table->item[i], TYPE_REFER_INDEX3, str_attr) < 0)       
        {
            TRACE_DEBUG("item[%d] %s Get coef Failed", i, dp->mx_refer_table->item[i]);
            continue;
        }
        else
        {
            TRACE_DEBUG("coef_attr = %s", str_attr);
            sscanf(str_attr, "%f", &f_attr);
            dp->obj_mx[i].coef = f_attr;
            TRACE_DEBUG("Item[%d] %s DT = %d", i, dp->mx_refer_table->item[i], dp->obj_mx[i].coef);
        }

        if(getSignalAttribute(dp->mx_refer_table->item[i], TYPE_REFER_INDEX4, str_attr) < 0)
        {
            TRACE_DEBUG("item[%d] %s Get Min Val Failed", i, dp->mx_refer_table->item[i]);
            continue;
        }
        else
        {
            TRACE_DEBUG("minVal = %s", str_attr);
            sscanf(str_attr, "%f", &f_attr);
            dp->obj_mx[i].minVal = f_attr;
            TRACE_DEBUG("Item[%d] %s minVal = %0.3f", i, dp->mx_refer_table->item[i], dp->obj_mx[i].minVal);
        }

        if(getSignalAttribute(dp->mx_refer_table->item[i], TYPE_REFER_INDEX5, str_attr) < 0)
        {
            TRACE_DEBUG("item[%d] %s Get Max Val Failed", i, dp->mx_refer_table->item[i]);
            continue;
        }
        else
        {
            TRACE_DEBUG("maxVal = %s", str_attr);
            sscanf(str_attr, "%f", &f_attr);
            dp->obj_mx[i].maxVal = f_attr;
            TRACE_DEBUG("Item[%d] %s maxVal = %0.3f", i, dp->mx_refer_table->item[i], dp->obj_mx[i].maxVal);
        }
    }

#endif
    return 0;
}

int newLinkInPtrMxQualityVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->mx_quality_refer_table==NULL) return -1;
    if(dp->mx_quality_refer_table->num==0) return 0;

    dp->mx_quality_value_ptr = (SIGNAL_VALUE**)calloc(dp->mx_quality_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->mx_quality_value_ptr==NULL)
    {
        printf("mx_quality_value_ptr calloc NULL!\n");
        return -1;
    }
    dp->num_obj_mx_quality = dp->mx_quality_refer_table->num;
    printf("dp->num_obj_mx_quality = %d\n",dp->mx_quality_refer_table->num);
    
    for(i=0; i<dp->mx_quality_refer_table->num; i++)
    {
        if(getSignalName(dp->mx_quality_refer_table->item[i],name)<0)
        {
            printf("item[%d]:%s get name failed", i, dp->mx_quality_refer_table->item[i]);
            return -1;
        }
        linkSignalInWithPtr((Component *)dp,(void**)(dp->mx_quality_value_ptr+i),name);
    }

    return 0;
}


/**
 * @brief   ????????????
 */
int newLinkInPtrStVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];
    char local_buf[64];
    unsigned int local_value;

    if(dp==NULL)
    {
        printf("dp is null or is already inited!\n");
        return -1;
    }
    if(dp->st_refer_table==NULL) return -1;
    if(dp->st_refer_table->num==0) return 0;

    dp->st_value_ptr = (SIGNAL_VALUE**)calloc(dp->st_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->st_value_ptr==NULL)
    {
        printf("st_value_ptr calloc failed!\n");
        return -1;
    }

    dp->num_obj_allst = dp->st_refer_table->num;
    printf("dp->num_obj_allst = %d\n",dp->st_refer_table->num);
    dp->obj_allst = (OBJ_DATA*)calloc(dp->st_refer_table->num,sizeof(OBJ_DATA));

    for(i=0; i<dp->st_refer_table->num; i++)
    {
        if(getSignalName(dp->st_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->st_value_ptr+i),name);
    }

    /*获取信号属性*/
    for(i=0; i<dp->st_refer_table->num; i++)
    {
        //????1?????Э?????
        if(getSignalAttribute(dp->st_refer_table->item[i], TYPE_REFER_INDEX1, local_buf)<0)
        {
            TRACE_EXCEPTION_SLAVE("getSignalAttribute st_refer_table %s attr [%d] =%s error!",dp->st_refer_table->item[i], i, local_buf);
            return NORMAL_ERROR;
        }
        else
        {
            if(sscanf(local_buf,"%u", &local_value)==0)
            {
                TRACE_EXCEPTION_SLAVE("sscanf st_refer_table[%d]=%s error!", i, local_buf);
                return NORMAL_ERROR;
            }
            else
            {
                dp->obj_allst[i].gin  = local_value;    
            }
        }

        if(getSignalAttribute(dp->st_refer_table->item[i], TYPE_REFER_INDEX2, local_buf)<0)
        {
            TRACE_EXCEPTION_SLAVE("getSignalAttribute st_refer_table 2 %s attr [%d] =%s error!",dp->st_refer_table->item[i], i, local_buf);
            return NORMAL_ERROR;
        }
        else
        {
            if(strcmp(local_buf, TYPE_NAME_BOOL) || strcmp(local_buf, TYPE_NAME_UINT8))     
            {
                dp->obj_allst[i].dt   = getDTbyType(local_buf);
            }
            else
            {
                //????
                dp->obj_allst[i].dt   = getDTbyType(TYPE_NAME_BOOL);
            }
        }
    }

    return 0;
}

int newLinkInPtrStQualityVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp->st_quality_refer_table==NULL) return -1;
    if(dp->st_quality_refer_table->num==0) return 0;

    dp->st_quality_value_ptr = (SIGNAL_VALUE**)calloc(dp->st_quality_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->st_quality_value_ptr==NULL)
    {
        printf("st_quality_value_ptr calloc failed!\n");
        return -1;
    }

    dp->num_obj_allst_quality = dp->st_quality_refer_table->num;
    printf("dp->num_obj_allst_quality = %d\n",dp->st_quality_refer_table->num);

    for(i=0; i<dp->st_quality_refer_table->num; i++)
    {
        if(getSignalName(dp->st_quality_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->st_quality_value_ptr+i),name);
    }
    return 0;
}

// int newLinkInPtrStVar(MOD_DATAMANAGE_60870 *dp)
// {
//     int i;
//     char name[NAME_STRING_LEN];

//     if(dp==NULL)
//     {
//         TRACE_DEBUG("dp is null or is already inited!\n");
//         return -1;
//     }
//     if(dp->st_refer_table==NULL) return -1;
//     if(dp->st_refer_table->num==0) return 0;


//     dp->st_value_ptr = (SIGNAL_VALUE**)calloc(dp->st_refer_table->num,sizeof(SIGNAL_VALUE*));
//     if(dp->st_value_ptr==NULL)
//     {
//         TRACE_DEBUG("st_value_ptr calloc failed!\n");
//         return -1;
//     }

//     dp->num_obj_st = dp->st_refer_table->num;   
//     TRACE_DEBUG("dp->num_obj_mx = %d\n",dp->st_refer_table->num);
//     dp->obj_st = (OBJ_DATA*)calloc(dp->st_refer_table->num,sizeof(OBJ_DATA));

//     for(i=0; i<dp->st_refer_table->num; i++)
//     {
//         if(getSignalName(dp->st_refer_table->item[i],name)<0) return -1;
//         linkSignalInWithPtr((Component *)dp,(void**)(dp->st_value_ptr+i),name);
//     }

//     char local[64] = {0};
//     for ( i = 0; i < dp->st_refer_table->num; i++)
//     {
//         if(getSignalAttribute(dp->st_refer_table->item[i], 2, local) < 0)
//         {
//             TRACE_DEBUG("getSignalAttribute st_refer_table 2 %s attr [%d] =%s warnning!",dp->st_refer_table->item[i], i, local);
//             dp->obj_st[i].dt = getDTbyType(TYPE_NAME_BOOL);
//         }
//         else
//         {
//             if(strcmp(local, TYPE_NAME_BOOL) || strcmp(local, TYPE_NAME_UINT8))
//             {
//                 dp->obj_st[i].dt   = getDTbyType(local);
//             }
//             else
//             {
//                 dp->obj_st[i].dt   = getDTbyType(TYPE_NAME_BOOL);
//             }
//         }
//     }

//     return 0;
// }


// ???
int newLinkPtrEnerVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp==NULL)
    {
        TRACE_DEBUG("dp is null or is already inited!\n");
        return -1;
    }

    if(dp->ener_refer_table==NULL) return -1;
    if(dp->ener_refer_table->num==0) return 0;

    dp->ener_value_ptr = (SIGNAL_VALUE**)calloc(dp->ener_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->ener_value_ptr==NULL)
    {
        TRACE_DEBUG("ener_value_ptr calloc NULL!\n");
        return -1;
    }
    dp->ener_description = (DESCRIPTION **)calloc(dp->ener_refer_table->num,sizeof(DESCRIPTION *));
    if(dp->ener_description==NULL)
    {
        TRACE_DEBUG("ener_description calloc NULL!\n");
        return -1;
    }
    if(copySignalDecs(dp->ener_description,dp->ener_refer_table)<0)
    {
        TRACE_DEBUG("ener_description copy error!\n");
        return -1;
    }
    for(i=0; i<dp->ener_refer_table->num; i++)
    {
        if(getSignalName(dp->ener_refer_table->item[i],name)<0)
        {
            TRACE_DEBUG("item[%d]:%s get name failed", i, dp->ener_refer_table->item[i]);
            return -1;
        }
        linkSignalInWithPtr((Component *)dp,(void**)(dp->ener_value_ptr+i),name);
    }

    return 0;
}

int newLinkInPtrSoeVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp==NULL)
    {
        TRACE_DEBUG("dp is null or is already inited!\n");
        return -1;
    }
    if(dp->soe_refer_table==NULL) return -1;
    if(dp->soe_refer_table->num==0) return 0;

    dp->soe_value_ptr = (SIGNAL_VALUE**)calloc(dp->soe_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->soe_value_ptr==NULL)
    {
        TRACE_DEBUG("soe_value_ptr calloc failed!\n");
        return -1;
    }

    for(i=0; i<dp->soe_refer_table->num; i++)
    {
        if(getSignalName(dp->soe_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->soe_value_ptr+i),name);
    }

    return 0;
}

int newLinkInPtrTripVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp==NULL)
    {
        TRACE_DEBUG("dp is null or is already inited!\n");
        return -1;
    }
    if(dp->trip_refer_table==NULL) return -1;
    if(dp->trip_refer_table->num==0) return 0;

    dp->trip_value_ptr = (SIGNAL_VALUE**)calloc(dp->trip_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->trip_value_ptr==NULL)
    {
        TRACE_DEBUG("trip_value_ptr calloc failed!\n");
        return -1;
    }

    for(i=0; i<dp->trip_refer_table->num; i++)
    {
        if(getSignalName(dp->trip_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->trip_value_ptr+i),name);
    }

    return 0;
}

int newLinkInPtrSelfVar(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    char name[NAME_STRING_LEN];

    if(dp==NULL)
    {
        TRACE_DEBUG("dp is null or is already inited!\n");
        return -1;
    }
    if(dp->self_refer_table==NULL) return -1;
    if(dp->self_refer_table->num==0) return 0;

    dp->self_value_ptr = (SIGNAL_VALUE**)calloc(dp->self_refer_table->num,sizeof(SIGNAL_VALUE*));
    if(dp->self_value_ptr==NULL)
    {
        TRACE_DEBUG("self_value_ptr calloc failed!\n");
        return -1;
    }

    for(i=0; i<dp->self_refer_table->num; i++)
    {
        if(getSignalName(dp->self_refer_table->item[i],name)<0) return -1;
        linkSignalInWithPtr((Component *)dp,(void**)(dp->self_value_ptr+i),name);
    }

    return 0;
}


MOD_DATAMANAGE_60870 * newModDataManage_60870(MOD_DATAMANAGE_60870 *dp,Component *Parent,const char *Name)
{
    UINT8 i;
    char local_buf[64];

    dp->type_name = "Data60870_101";
    dp->parent = Parent;
    dp->name = Name;
    dp->InitComponent = initModDataManage_60870;

    defineComponent((Component*)dp);

//    INT8                    Dev_ID[32];       //???ID
//    INT8                    Dev_OS[32];       //????????
//    INT8                    Dev_MFR[32];      //?????????
//    INT8                    Dev_Hard_Ver[32]; //?????????
//    INT8                    Dev_Soft_Ver[32]; //??????????
//    INT8                    Dev_Soft_CHK[32]; //???????????????
//    INT8                    Dev_Ptl_Type[32]; //?????????
//    INT8                    Dev_Model[32];    //?????????
//    INT8                    Dev_Mac_Addr[32]; //???????MAC???
    defineSignalIn((Component *)dp,(void **)&(dp->in_remote_ctrl), "in_remote_ctrl type=b default=0");
    defineSignalIn((Component *)dp,(void **)&(dp->extern_set_time_enable), "extern_set_time_enable type=b default=0");

    defineSignalOut((Component *)dp,(void *)&(dp->out_reset), "out_reset type=b");

    defineParameter((Component*)dp, (void*)&(dp->Dev_TYPE),         "Dev_TYPE type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_ID),           "Dev_ID type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_OS),           "Dev_OS type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_MFR),          "Dev_MFR type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_Hard_Ver),     "Dev_Hard_Ver type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_Soft_Ver),     "Dev_Soft_Ver type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_Soft_CHK),     "Dev_Soft_CHK type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_Ptl_Type),     "Dev_Ptl_Type type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_Model),        "Dev_Model type=s");
    defineParameter((Component*)dp, (void*)&(dp->Dev_Mac_Addr),     "Dev_Mac_Addr type=s");

    defineParameter((Component*)dp, (void*)&(dp->bak_set_b),         "bak_set_b type=b");
    defineParameter((Component*)dp, (void*)&(dp->bak_set_f),          "bak_set_f type=f");
    defineParameter((Component*)dp, (void*)&(dp->bak_set_i),          "bak_set_i type=i");
    defineParameter((Component*)dp, (void*)&(dp->bak_set_ui),         "bak_set_ui type=lu");
    defineParameter((Component*)dp, (void*)&(dp->bak_set_us),         "bak_set_us type=iu");

    defineParameter((Component*)dp, (void*)&(dp->start_addr_mx),"start_addr_mx type=lu min=0 max=4294967295 default=16401");
    defineParameter((Component*)dp, (void*)&(dp->start_addr_st),"start_addr_st type=lu min=0 max=4294967295 default=1");
    defineParameter((Component*)dp, (void*)&(dp->start_addr_co),"start_addr_co type=lu min=0 max=4294967295 default=24577");
    defineParameter((Component*)dp, (void*)&(dp->start_addr_sg),"start_addr_sg type=lu min=0 max=4294967295 default=32769");
    defineParameter((Component*)dp, (void*)&(dp->start_addr_ener),"start_addr_ener type=lu min=0 max=4294967295 default=25601");
    defineParameter((Component*)dp, (void*)&(dp->start_addr_yt),"start_addr_yt type=lu min=0 max=4294967295 default=24577");

    defineParameter((Component*)dp, (void*)&(dp->dead_zone[DEAD_ZONE_I]),"deadzone_I type=f min=0 max=0.3 default=0.05");
    defineParameter((Component*)dp, (void*)&(dp->dead_zone[DEAD_ZONE_U_AC]),"deadzone_U_AC type=f min=0 max=0.3 default=0.01");
    defineParameter((Component*)dp, (void*)&(dp->dead_zone[DEAD_ZONE_U_DC]),"deadzone_U_DC type=f min=0 max=0.3 default=0.01");
    defineParameter((Component*)dp, (void*)&(dp->dead_zone[DEAD_ZONE_POWER]),"deadzone_POWER type=f min=0 max=0.3 default=0.05");
    defineParameter((Component*)dp, (void*)&(dp->dead_zone[DEAD_ZONE_FREQ]),"deadzone_FREQ type=f min=0 max=0.3 default=0.005");
    defineParameter((Component*)dp, (void*)&(dp->dead_zone[DEAD_ZONE_COS]),"deadzone_COS type=f min=0 max=0.3 default=0.02");

    defineParameter((Component*)dp, (void*)&(dp->zero_zone[DEAD_ZONE_I]),"zerozone_I type=f min=0 max=0.3 default=0.05");
    defineParameter((Component*)dp, (void*)&(dp->zero_zone[DEAD_ZONE_U_AC]),"zerozone_U_AC type=f min=0 max=0.3 default=0.01");
    defineParameter((Component*)dp, (void*)&(dp->zero_zone[DEAD_ZONE_U_DC]),"zerozone_U_DC type=f min=0 max=0.3 default=0.01");
    defineParameter((Component*)dp, (void*)&(dp->zero_zone[DEAD_ZONE_POWER]),"zerozone_POWER type=f min=0 max=0.3 default=0.05");
    defineParameter((Component*)dp, (void*)&(dp->zero_zone[DEAD_ZONE_FREQ]),"zerozone_FREQ type=f min=0 max=0.3 default=0.005");
    defineParameter((Component*)dp, (void*)&(dp->zero_zone[DEAD_ZONE_COS]),"zerozone_COS type=f min=0 max=0.3 default=0.02");

    defineParameter((Component*)dp, (void*)&(dp->type_mx),"type_mx type=cu min=0 max=1 default=1");
    defineParameter((Component*)dp, (void*)&(dp->reset_cause),"reset_cause type=cu min=0 max=8 default=0");
    defineParameter((Component*)dp, (void*)&(dp->period_check_MX),"period_check_MX type=lu min=0 max=4294967295 default=10");
    defineParameter((Component*)dp, (void*)&(dp->soe_invalid_jtime),"soe_invalid_jtime type=lu option=1 min=0 max=4294967295 default=2000");

    defineParameter((Component*)dp, (void*)&(dp->set_i_snd),"set_i_snd type=f min=0 max=5 default=5");
    defineParameter((Component*)dp, (void*)&(dp->set_u_snd),"set_u_snd type=f min=0 max=400 default=57.735");
    defineParameter((Component*)dp, (void*)&(dp->set_p_snd),"set_p_snd type=f min=0 max=1100  default=288.675");

    defineParameter((Component*)dp, (void*)&(dp->onoff_ctrl),"onoff_ctrl type=cu min=0 max=1 default=1");
    defineParameter((Component*)dp, (void*)&(dp->ctrl_timeout),"ctrl_timeout type=cu min=0 max=60 default=30");
    defineParameter((Component*)dp, (void*)&(dp->set_type_60870),"set_type_60870 type=cu min=0 max=1 default=1");


    defineParameter((Component*)dp, (void*)&(dp->ucCommTest),"CommTest type=cu option=1 min=0 max=1 default=0");
    defineParameter((Component*)dp, (void*)&(dp->ucWithQS),"WithQS type=cu option=1 min=0 max=1 default=0");
    defineParameter((Component*)dp, (void*)&(dp->usClockSyncInterval),"clockSyncInterval type=iu option=1 min=30 max=65535 default=1800 unit=s");
    defineParameter((Component*)dp, (void*)&(dp->gi_busy),"gi_busy type=b min=1 max=1 option=1 default=0");
    defineParameter((Component*)dp, (void*)&(dp->gi_soe_data_sec),"gi_soe_data_sec type=cu min=0 max=32 option=1 default=0");
    // defineParameter((Component *)dp, (void*)&(dp->IOA_continue), "IOA_continue type=cu option=1 min=0 max=1 defaule=0");

    defineParameterWithCallback((Component*)dp,&(dp->mx_refer_table),"mx_refer_table type=s ",(void*)(newLinkInPtrMxVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->mx_quality_refer_table),"mx_quality_refer_table type=s option=1",(void*)(newLinkInPtrMxQualityVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->st_refer_table),"st_refer_table type=s ",(void*)(newLinkInPtrStVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->st_quality_refer_table),"st_quality_refer_table type=s option=1",(void*)(newLinkInPtrStQualityVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->ener_refer_table),"ener_refer_table type=s ",(void*)(newLinkPtrEnerVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->co_refer_table),"co_refer_table type=s ",(void*)(newLinkPtrCoVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->sg_refer_table),"sg_refer_table type=s ",(void*)(newLinkPtrSgVar),dp);
    // defineParameterWithCallback((Component*)dp,&(dp->soe_refer_table),"soe_refer_table type=s ",(void*)(newLinkInPtrSoeVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->trip_refer_table),"trip_refer_table type=s ",(void*)(newLinkInPtrTripVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->fault_info_refer_table),"fault_info_refer_table type=s ",NULL,NULL);
    defineParameterWithCallback((Component*)dp,&(dp->self_refer_table),"selfsuperv_refer_table type=s ",(void*)(newLinkInPtrSelfVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->soe_refer_table),"binchg_refer_table type=s ",(void*)(newLinkInPtrSoeVar),dp);

    defineSignalOut((Component *)dp,(void *)&(dp->set_time_count), "set_time_count type=iu default=0");
    linkSignalOutWithPtr((Component *)dp,(void*)&(dp->signal_reset_out),"B??.Iec101_signal_rst");

    for(i=0; i<MAX_NUM_YS; i++)
    {
        sprintf(local_buf,"common_yt_%d type=f default=0", i+1);
        defineSignalOut((Component *)dp,(void *)&(dp->common_yt[i]),local_buf);

        sprintf(local_buf,"common_yt_cnt_%d type=lu default=0", i+1);
        defineSignalOut((Component *)dp,(void *)&(dp->common_yt_cnt[i]),local_buf);
    }

    defineParameterWithCallback((Component *)dp, &dp->enable_security_ex, "enable_security_ex type=b option=1", NULL, NULL);
    defineParameterWithCallback((Component *)dp, &dp->userID, "userid type=cu  min=0 max=255 option=1", NULL, NULL);
    defineParameter((Component *)dp, (void *)dp->controlledName, "ControlledName type=s option=1 default=default");
    defineParameterWithCallback((Component *)dp, &dp->HMAC_algo, "HMAC_algo type=sl option=1 list=reserve1 reserve2 reserve3 HMAC-SHA256-8 HMAC-SHA256-16 reserve4 AES-GMAC", NULL, NULL);
    defineParameterWithCallback((Component *)dp, &dp->KWA_algo, "KWA_algo type=sl option=1  list=unused AES-128 AES-256", NULL, NULL); 
    // defineParameter((Component *)dp, (void*)&dp->KCM, "KCM type=sl option=1 list=reserve1 reserve2 reserve3 AES-128/HMAC-SHA-1 AES-256/HMAC-SHA-256 AES-256/AES-GMAC");
    defineParameterWithCallback((Component *)dp, &dp->auth_reply_timeout, "auth_reply_timeout type=iu option=1 min=0 max=65535 unit=ms", NULL, dp); 
    // defineParameterWithCallback((Component *)dp, &dp->auth_reply_timeout_num, "auth_reply_timeout_num type=iu option=1 min=0 max=65535", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->AR_mode_enable, "AR_mode_enable type=cu option=1 min=0 max=1", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->err_msg_enable, "err_msg_enable type=cu option=1 min=0 max=1", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->session_key_validity_period, "session_key_validity_period type=lu option=1 min=0 max=4294967295 unit=s", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->session_key_update_timeout, "session_key_update_timeout type=lu option=1 min=0 max=4294967295 unit=s default=300", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->session_key_update_enable, "session_key_update_enable type=cu option=1 min=0 max=1", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->AuthChallengeDataLength, "AuthChallengeDataLength type=cu option=1 min=4 max=64 unit=byte defaut=20", NULL, NULL);
    defineParameterWithCallback((Component *)dp, dp->Critical_ASDU, "Critical_ASDU type=s option=1 default=45,46,100,103 ", NULL, NULL);
    defineParameter((Component *)dp, &dp->segment_len, "segment_len type=cu  min=1 max=255 option=1");
    defineParameter((Component *)dp, &dp->max_session_status_count, "max_session_status_count type=cu option=1 min=1 max=255 default=5");

    defineParameterWithCallback((Component *)dp, &dp->unexpected_msg_threshold, "unexpected_msg_threshold type=iu option=1 min=0 max=65535 default=3", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->auth_fail_threshold, "auth_fail_threshold type=iu option=1 min=0 max=65535 default=5", NULL, NULL);            
    defineParameterWithCallback((Component *)dp, &dp->reply_timeout_threshold, "reply_timeout_threshold type=iu option=1 min=0 max=65535 default=3", NULL, NULL);    
    defineParameterWithCallback((Component *)dp, &dp->auth_fail_update_key_threshold, "auth_fail_update_key_threshold type=iu  option=1 min=0 max=65535 default=3", NULL, NULL);
    defineParameterWithCallback((Component *)dp, &dp->total_snd_msg_threshold, "total_snd_msg_threshold type=iu option=1 min=0 max=65535 default=100", NULL, NULL);    
    defineParameterWithCallback((Component *)dp, &dp->total_rcv_msg_threshold, "total_rcv_msg_threshold type=iu option=1 min=0 max=65535 default=100", NULL, NULL);    
    defineParameterWithCallback((Component *)dp, &dp->snd_key_asdu_threshold, "snd_key_asdu_threshold type=iu option=1 min=0 max=65535 default=100", NULL, NULL);      
    defineParameterWithCallback((Component *)dp, &dp->rcv_key_asdu_threshold, "rcv_key_asdu_threshold type=iu option=1 min=0 max=65535 default=100", NULL, NULL);
    defineParameterWithCallback((Component *)dp, &dp->discard_msg_threshold, "discard_msg_threshold type=iu option=1 min=0 max=65535 default=10", NULL, NULL);      
    defineParameterWithCallback((Component *)dp, &dp->snd_err_msg_threshold, "snd_err_msg_threshold type=iu option=1 min=0 max=65535 default=10", NULL, NULL);    
    defineParameterWithCallback((Component *)dp, &dp->rcv_err_msg_threshold, "rcv_err_msg_threshold type=iu option=1  min=0 max=65535 default=10", NULL, NULL);      
    defineParameterWithCallback((Component *)dp, &dp->auth_pass_threshold, "auth_pass_threshold type=iu option=1  min=0 max=65535 default=100", NULL, NULL);      
    defineParameterWithCallback((Component *)dp, &dp->update_session_key_threshold, "update_session_key_threshold type=iu option=1 min=0 max=65535 default=10", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->update_fail_session_key_threshold, "update_fail_session_key_thres type=iu option=1 min=0 max=65535 default=5", NULL, NULL);
    
    defineParameterWithCallback((Component *)dp, &dp->usIOA_unexpectedStatistic, "IOA_unexpectedStatistic type=iu option=1  min=0 max=65535 default=1901", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->usIOA_authFailStatistic, "IOA_authFailStatistic type=iu option=1 min=0 max=65535 default=1902", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_replyTimeoutStatistic, "IOA_replyTimeoutStatistic type=iu option=1 min=0 max=65535 default=1903", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_authFailRekeyStatistic, "IOA_authFailRekeyStatistic type=iu option=1 min=0 max=65535 default=1904", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_totalSendMsgStatistic, "IOA_totalSendMsgStatistic type=iu option=1  min=0 max=65535 default=1905", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_totalRecvMsgStatistic, "IOA_totalRecvMsgStatistic type=iu option=1 min=0 max=65535 default=1906", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_SendCriticalMsgStatistic, "IOA_SendCriticalMsgStatistic type=iu option=1  min=0 max=65535 default=1907", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->usIOA_RecvCriticalMsgStatistic, "IOA_RecvCriticalMsgStatistic type=iu option=1 min=0 max=65535 default=1908", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_discardMsgStatistic, "IOA_discardMsgStatistic type=iu option=1 min=0 max=65535 default=1909", NULL, NULL); 
    defineParameterWithCallback((Component *)dp, &dp->usIOA_SendErrorMsgStatistic, "IOA_SendErrorMsgStatistic type=iu option=1 min=0 max=65535 default=1910", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_RecvErrorMsgStatistic, "IOA_RecvErrorMsgStatistic type=iu option=1 min=0 max=65535 default=1911", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_authPassStatistic, "IOA_authPassStatistic type=iu option=1 min=0 max=65535 default=1912", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_sessionRekeyStatistic, "IOA_sessionRekeyStatistic type=iu option=1 min=0 max=65535 default=1913", NULL, NULL);  
    defineParameterWithCallback((Component *)dp, &dp->usIOA_sessionRekeyFailStatistic, "IOA_sessionRekeyFailStatistic type=iu option=1 min=0 max=65535 default=1914", NULL, NULL);  

    return dp;
}

int pullAsduFromRecvQueue_60870(OBJ_ASDU_60870 *asdu,QUEUE_ASDU_60870 *queue)
{
    if(queue->pt_out != queue->pt_in)
    {
        *asdu = queue->asdu[queue->pt_out];
        queue->pt_out = (queue->pt_out + 1) % NUM_ASDU_IN_QUEUE_60870;
        return 0;
    }

    return -1;
}

UINT8 getDT60870ByDTDev(ENUM_DT dt)
{
    switch(dt)
    {
    case DT_BOOL:
        return DT_60870_BOOL;
    case DT_INT8:
        return DT_60870_INT8;
    case DT_UINT8:
        return DT_60870_UINT8;
    case DT_INT16:
        return DT_60870_INT16;
    case DT_UINT16:
        return DT_60870_UINT16;
    case DT_INT32:
        return DT_60870_INT32;
    case DT_UINT32:
        return DT_60870_UINT32;
    case DT_INT64:
        return DT_60870_INT64;
    case DT_UINT64:
        return DT_60870_UINT64;
    case DT_HEX:
        return DT_60870_UINT32;
    case DT_FLOAT32:
        return DT_60870_FLOAT32;
    case DT_FLOAT64:
        return DT_60870_FLOAT64;
    case DT_IP_ADDR:
    case DT_MAC_ADDR:
    case DT_STRING:
        return DT_60870_STRING;
    case DT_BLOB:
        return DT_60870_OCTER_STRING;
    default:
        return DT_60870_NULL;
    }
}

int getObjTimeFrom60870(OBJ_TIME *time,char *buff)
{
    int tmp,max_mday;

    tmp        = buff[0] + (buff[1] << 8);
    time->sec   = tmp/1000;
    time->ms    = tmp%1000;
    time->min   = buff[2] & 0x3f;
    time->hour  = buff[3] & 0x1f;
    time->day   = buff[4] & 0x1f;
    //time->week  = (buff[4] >> 5) & 0x07;
    time->mon   = buff[5] & 0x0f;
    time->year  = (buff[6] & 0x7f) + 2000;
    max_mday   = getDayNumOfMonth(time->year,time->mon);

    if(((buff[2] & 0x80) != 0) //????????
            ||(time->ms >= 1000 || time->ms < 0)
            ||(time->sec >= 60 || time->sec < 0)
            ||(time->min >= 60 || time->min < 0)
            ||(time->hour >= 24 || time->hour < 0)
            //||(time->week > 7 || time->week < 1)
            ||(time->day > max_mday || time->day < 1)
            ||(time->mon > 12 || time->mon < 1)
            ||(time->year >= 2100 || time->year < 2000))
    {
        TRACE_DEBUG("time format error");
        return -1;
    }
    return 0;
}

int get60870timeFromObj(OBJ_TIME *time,char *buff)
{
    int tmp;

    tmp = time->sec * 1000 + time->ms;
    buff[0]  = tmp & 0xff;
    buff[1]  = (tmp >> 8) & 0xff;
    buff[2]  = time->min & 0x3f;
    buff[3]  = time->hour & 0x1f;
    buff[4]  = ((time->day & 0x1f) | ((time->week<<5)&0xe0))&0xff;
    buff[5]  = time->mon & 0x0f;
    buff[6]  = (time->year % 100) & 0x7f;

    return 0;
}

int readFileStat(char *name,OBJ_FILE_60870 *file_buff)
{
    int ret,len;
    struct stat file_state;

    ret = checkFileState(name);
    if(ret < 0)
    {
        return -1;
    }
    ret = lstat(name, &file_state);
    if(ret < 0)
    {
        TRACE_DEBUG( "Can't get file stat %s\n", name);
        return -1;
    }

    len = strlen(name);
    if(len >= MAX_NAME_LEN)
    {
        len = MAX_NAME_LEN-1;
    }
    memcpy(file_buff->name,name,len);
    file_buff->name[len] = 0;
    file_buff->attr   = 0;
    file_buff->size.i = file_state.st_size;
    getTimeByUTC(&(file_buff->time),file_state.st_mtime);

    return 0;
}

int readDir(char *name,OBJ_FILE_60870 *file_buff,OBJ_TIME *start_time,OBJ_TIME *end_time)
{
    int ret,num,len;
    DIR *dir;
    struct dirent *entry;
    struct stat file_state;
    time_t tm_s,tm_e;
    char path[256];

    if(start_time == NULL || end_time == NULL)
    {
        tm_s = 0;
        tm_e = 0;
    }
    else
    {
        tm_s = getUTCByTime(start_time);
        tm_e = getUTCByTime(end_time);
    }

    ret = checkFileState(name);
    if(ret != 1)
    {
        TRACE_DEBUG( "%s not exist or not a dir.\n", name);
        return -1;
    }

    //?????
    if ((dir = opendir(name)) == NULL)
    {
        TRACE_DEBUG( "Can't open directory %s\n", name);
        return -1;
    }

    //TRACE_DEBUG("Start time = %d, End time = %d, ",tm_s,tm_e);
    num = 0;
#if 1
    memset(path,0,256);
    while ((entry = readdir(dir)) != NULL)
    {
        if(strcmp(entry->d_name,".") == 0 || strcmp(entry->d_name,"..") == 0)
        {
            continue;
        }
        sprintf(path,"%s/%s",name,entry->d_name);
        ret = lstat(path, &file_state);
        if(ret < 0)
        {
            TRACE_DEBUG( "Can't get file stat %s\n", entry->d_name);
            break;
        }
        if(start_time == NULL || end_time == NULL)
        {
            len = strlen(entry->d_name);
            if(len >= MAX_NAME_LEN)
            {
                len = MAX_NAME_LEN-1;
            }
            memcpy(file_buff[num].name,entry->d_name,len);
            file_buff[num].name[len] = 0;
            file_buff[num].attr   = 0;
            file_buff[num].size.i = file_state.st_size;
            getTimeByUTC(&(file_buff[num].time),file_state.st_mtime);
            //TRACE_DEBUG("File %d name = %s, size = %d, time = %d\n",file_buff[num].name,file_buff[num].size.i,file_state.st_mtime);
            num ++;
        }
        else
        {
#if 1
            if(file_state.st_mtime < tm_e && file_state.st_mtime > tm_s)
            {
                len = strlen(entry->d_name);
                if(len >= MAX_NAME_LEN)
                {
                    len = MAX_NAME_LEN-1;
                }
                memcpy(file_buff[num].name,entry->d_name,len);
                file_buff[num].name[len] = 0;
                file_buff[num].attr   = 0;
                file_buff[num].size.i = file_state.st_size;
                getTimeByUTC(&(file_buff[num].time),file_state.st_mtime);
                //TRACE_DEBUG("File %d name = %s, size = %d, time = %d\n",file_buff[num].name,file_buff[num].size.i,file_state.st_mtime);
                num ++;
            }
#endif
        }
    }
    closedir(dir);
    if(num > MAX_NUM_TRANS_FILES)
    {
        num = MAX_NUM_TRANS_FILES;
    }
#endif
    return num;
}

void pushAsduToSendQueue_60870(OBJ_ASDU_60870 *asdu,QUEUE_ASDU_60870 *queue)
{
#if 0
    if(queue->asdu[queue->pt_out].priority > asdu->priority)
    {
        queue->pt_out = (queue->pt_out + NUM_ASDU_IN_QUEUE_60870 - 1) % NUM_ASDU_IN_QUEUE_60870;
        queue->asdu[queue->pt_out] = *asdu;
        //TRACE_DEBUG("pt out = %d, pt in = %d, max = %d",queue->pt_out,queue->pt_in,NUM_ASDU_IN_QUEUE_60870);
    }
    else
    {
        queue->asdu[queue->pt_in] = *asdu;
        queue->pt_in = (queue->pt_in + 1) % NUM_ASDU_IN_QUEUE_60870;
    }
#else
    if (!asdu || !queue) return;
        
    // 队列满检查
    if ((queue->pt_in + 1) % NUM_ASDU_IN_QUEUE_60870 == queue->pt_out) {
        // 队列满时的策略：可以替换最低优先级的元素
        // 这里简单返回失败
        return;
    }
    
    // 如果队列为空或新ASDU优先级最低，直接插入队尾
    if (queue->pt_in == queue->pt_out || 
        queue->asdu[(queue->pt_in - 1 + NUM_ASDU_IN_QUEUE_60870) % NUM_ASDU_IN_QUEUE_60870].priority <= asdu->priority) {
        queue->asdu[queue->pt_in] = *asdu;
        queue->pt_in = (queue->pt_in + 1) % NUM_ASDU_IN_QUEUE_60870;
        return;
    }
    
    // 查找插入位置（从队尾向前查找）
    int insert_pos = queue->pt_in;
    int compare_pos = (queue->pt_in - 1 + NUM_ASDU_IN_QUEUE_60870) % NUM_ASDU_IN_QUEUE_60870;
    
    while (compare_pos != queue->pt_out) {
        if (queue->asdu[compare_pos].priority <= asdu->priority) {
            break;
        }
        // 向后移动元素
        queue->asdu[(compare_pos + 1) % NUM_ASDU_IN_QUEUE_60870] = queue->asdu[compare_pos];
        insert_pos = compare_pos;
        compare_pos = (compare_pos - 1 + NUM_ASDU_IN_QUEUE_60870) % NUM_ASDU_IN_QUEUE_60870;
    }
    
    // 处理第一个元素
    if (compare_pos == queue->pt_out && queue->asdu[compare_pos].priority > asdu->priority) {
        queue->asdu[(compare_pos + 1) % NUM_ASDU_IN_QUEUE_60870] = queue->asdu[compare_pos];
        insert_pos = compare_pos;
    }
    
    // 插入新ASDU
    queue->asdu[insert_pos] = *asdu;
    queue->pt_in = (queue->pt_in + 1) % NUM_ASDU_IN_QUEUE_60870;

#endif
}

OBJ_ASDU_60870 responseAsduSimple_60870(UINT32 cot,OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send)
{
    OBJ_ASDU_60870 asdu;
    asdu         = *asdu_recv;
    asdu.val[0]  = cot;
    pushAsduToSendQueue_60870(&asdu,queue_asdu_send);

    return asdu;
}

void pushUINT32ToUINT8Buff(UINT32 val,UINT8 *buff,INT32 len)
{
    int i;
    for(i=0; i<len; i++)
    {
        buff[i] = (val >> (i << 3)) & 0xff;
    }
}

//tuv测试的时候,传输原因0603,导致解析有问题
UINT32 getUINT32FromUINT8Buff_Cot(UINT8 *buff,INT32 len)
{
    UINT32 val=0;

    val = buff[0];
    
    return val;
}

UINT32 getUINT32FromUINT8Buff(UINT8 *buff,INT32 len)
{
    int i;
    UINT32 val=0;

    for(i=0; i<len; i++)
    {
        // TRACE_DEBUG("BUFF_0%d = %d", i+1, buff[i]);
        val += (buff[i] << (i<<3));   
    }
    // TRACE_DEBUG("VAL = %d", val);
    return val;
}

/**
 * @brief  
 */
OBJ_ASDU_60870 makeAsdu1_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len;
    UINT32 val;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    UINT16 num_send = 0;

    TRACE_DEBUG("ASDU 1   obj_num = %d\n",num);

    asdu.type      = ASDU_TYPE_60870_SIQ_NO_STAMP;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        //源地址镜像,非总召为0
    if(cot==ASDU_COT_60870_M_INTROGEN)
        pushUINT32ToUINT8Buff(dapp->origin_addr, &(asdu.val[pt+1]),1);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        SIQ_t siq = {.siq_all = 0};
        
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            if(cot==ASDU_COT_60870_M_INTROGEN)
            {
                siq.siq_bit.spi = array_data[i].ptr->value.c_value & 0x01;
                if(dp->ucWithQS == 1) 
                {
                    if ((dp->ucCommTest == 1) || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1))       
                    {
                        siq.siq_bit.IV = 1;
                    }
                    else
                    {
                        siq.siq_bit.IV = 0;
                    }
                }
                asdu.val[pt++] = siq.siq_all;
            }
            else
            {
                siq.siq_bit.spi = array_data[i].val.uc[0] & 0x01;
                if (dp->ucWithQS == 1)
                {
                    if ((dp->ucCommTest == 1) || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1))   
                    {
                        siq.siq_bit.IV = 1;
                    }
                    else
                    {
                        siq.siq_bit.IV = 0;
                    }
                }
                asdu.val[pt++] = siq.siq_all;
            }
            //TRACE_DEBUG("st %d val = %d\n",array_data[i].gin,array_data[i].ptr->value.c_value);
        }
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        SIQ_t siq = {.siq_all = 0};

        for(i=0; i<num; i++)
        {
            //判断质量位信号是否存在，存在的话，判断是否为1,1是正常,不为1如果不是总召就不上送
            //上送的点位数量和传进来的点位数量可能不一致，需要处理，调用的地方需要判断vsq&0x7f是否为0
            //仅仅处理sq为0的情况
            //这样主要为了防止出现质量位信号更新比数据慢的情况
            //需要考虑质量位变化的时候，算不算突变
            if(array_data[i].quality_ptr != NULL && cot!=ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(array_data[i].quality_ptr);
                if(!(array_data[i].cause == 1)) 
                {
                    if(array_data[i].quality_ptr->value.c_value != 1)
                        continue;
                }
                //不设置cause,带时标的asdu设置
            }
            getInVarVal(array_data[i].ptr);
            
            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;
            // asdu.val[pt++] = array_data[i].ptr->value.c_value;//array_data[i].val[0];
            if(cot==ASDU_COT_60870_M_INTROGEN)
            {
                val =array_data[i].ptr->value.c_value & 0x01;
                // siq.siq_bit.spi = array_data[i].ptr->value.c_value & 0x01;
                // if(dp->ucWithQS == 1)
                // {
                //     if ((dp->ucCommTest == 1) || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1))
                //     {
                //         siq.siq_bit.IV = 1;
                //     }
                //     else
                //     {
                //         siq.siq_bit.IV = 0;
                //     }
                    
                // }
                // asdu.val[pt++] = siq.siq_all;
            }
            else
            {
                val =array_data[i].val.uc[0] & 0x01;
                // siq.siq_bit.spi = array_data[i].val.uc[0] & 0x01;
                // if(dp->ucWithQS == 1)
                // {
                //     if ((dp->ucCommTest == 1) || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1))
                //     {
                //         siq.siq_bit.IV = 1;
                //     }
                //     else
                //     {
                //         siq.siq_bit.IV = 0;
                //     }
                // }
                // asdu.val[pt++] = siq.siq_all;
            }
            if(array_data[i].quality_ptr != NULL)
            {
                //质量位判断
               getInVarVal(array_data[i].quality_ptr); 
               if(array_data[i].quality_ptr->value.c_value != 1)
               {
                    val |= 0x80;
               }
            }
            array_data[i].gi_soe_quality = val;

            asdu.val[pt++] = val;
            num_send++;

            //TRACE_DEBUG("60870 asdu 1 st gin = %x val = %d\n",array_data[i].gin,array_data[i].val[0]);
        }
        asdu.vsq = num_send;
    }
    asdu.len       = pt + 2;
    asdu.priority  = priority;
    TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}


OBJ_ASDU_60870 makeAsdu3_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,j,num = vsq & 0x7f,sq = vsq & 0x80,pt,len, index1,index2;
    UINT32 val, val1, val2;
    UINT8 dt_val = APDU_DCO_ERR_1;
    OBJ_DATA* dd_obj1;
    OBJ_DATA* dd_obj2;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    int send_num = 0; 

    TRACE_DEBUG("ASDU3   obj_num = %d commTest: %d \n",num, dp->ucCommTest);

    asdu.type      = ASDU_TYPE_60870_DIQ_NO_STAMP;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        //源地址镜像,非总召为0
    if(cot==ASDU_COT_60870_M_INTROGEN)
        pushUINT32ToUINT8Buff(dapp->origin_addr, &(asdu.val[pt+1]),1);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];
            TRACE_DEBUG("index1 = %d index2 = %d" , index1, index2);
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];
            if(cot==ASDU_COT_60870_M_INTROGEN)
            {
                val1 = dd_obj1->ptr->value.c_value;
                val2 = dd_obj2->ptr->value.c_value;
            }
            else
            {
                val1 = dd_obj1->val.uc[0];
                val2 = dd_obj2->val.uc[0];
            }
            TRACE_DEBUG("val1 = %d val2 = %d" , val1, val2);

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }

            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }

            if(cot == ASDU_COT_60870_M_INTROGEN)
            {
                asdu.val[pt++] = dt_val;
                send_num++;
            }
            else
            {
                for(j = 0; j < NUM_OBJ_SOE_60870; j++)
                {
                    if(dapp->soe_invalid_d[j].gin == (array_data[0].gin + i))
                    {
                        if(dapp->soe_invalid_d[j].time.year != 0)
                        {
                            if(dapp->soe_invalid_d[j].dt_val == APDU_DCO_ERR_1 || 
                                APDU_DCO_ERR_2 == dapp->soe_invalid_d[j].dt_val)
                                break;
                            if(dapp->soe_invalid_d[j].no_send)
                                break;
                        }
                    }
                }
                if(j != NUM_OBJ_SOE_60870)continue;                
                //中间状态不上送
                if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val && cot!=ASDU_COT_60870_M_INTROGEN)
                {
                    asdu.val[pt++] = dt_val;
                    send_num++;
                }
                
                // if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val && cot!=ASDU_COT_60870_M_INTROGEN)
                // {
                //     DIQ_t diq = {.diq_all = 0};
                //     diq.diq_bit.dpi = dt_val & 0x03;
                //     if(dp->ucWithQS == 1)
                //     {
                //         if ((dp->ucCommTest == 1) || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1))
                //         {
                //             diq.diq_bit.IV = 1;
                //         }
                //         else
                //         {
                //             diq.diq_bit.IV = 0;
                //         }
                //     }
                //     asdu.val[pt++] = diq.diq_all;
                //     send_num++;
                // }
            }
        }
        asdu.vsq = send_num | 0x80;
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            index1 = array_data[i].ddt_index[0];        
            index2 = array_data[i].ddt_index[1];        
            TRACE_DEBUG("index1: %d index2: %d", index1, index2);
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];

            if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj1->quality_ptr);
                TRACE_DEBUG("cause: %d qualVal: %d", dd_obj1->cause, dd_obj1->quality_ptr->value.c_value);
                if(!(dd_obj1->cause == 1)) 
                {
                    if(dd_obj1->quality_ptr->value.c_value != 1)
                        continue;
                }
                //不设置cause,带时标的asdu设置
            }
            if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj2->quality_ptr);
                TRACE_DEBUG("cause: %d qualVal: %d", dd_obj2->cause, dd_obj2->quality_ptr->value.c_value);
                if(!(dd_obj2->cause == 1)) 
                {
                    if(dd_obj2->quality_ptr->value.c_value != 1)
                        continue;
                }
                //不设置cause,带时标的asdu设置
            }
            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);

            if(cot==ASDU_COT_60870_M_INTROGEN)
            {
                val1 = dd_obj1->ptr->value.c_value;
                val2 = dd_obj2->ptr->value.c_value;
            }
            else
            {
                val1 = dd_obj1->val.uc[0];
                val2 = dd_obj2->val.uc[0];
            }

            TRACE_DEBUG("val1: %d  val2: %d", val1, val2);

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }
            /*设置品质位*/
            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }

            array_data[i].gi_soe_quality = dt_val;
            if(cot == ASDU_COT_60870_M_INTROGEN)
            {
                val = array_data[i].gin;
                pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
                pt += len;
                asdu.val[pt++] = dt_val;
                send_num++;
            }
            else
            {
                for(j = 0; j < NUM_OBJ_SOE_60870; j++)
                {
                    if(dapp->soe_invalid_d[j].gin == array_data[i].gin)
                    {
                        //之前保存过数据
                        if(dapp->soe_invalid_d[j].time.year != 0)
                        {
                            if(dapp->soe_invalid_d[j].dt_val == APDU_DCO_ERR_1 || 
                                APDU_DCO_ERR_2 == dapp->soe_invalid_d[j].dt_val)
                                break;
                            if(dapp->soe_invalid_d[j].no_send)
                                break;
                        }
                    }
                }
                //asdu31没上送，asdu3也不上送
                // TRACE_DEBUG("j: %d", j);
                if(j != NUM_OBJ_SOE_60870)continue;
                //中间状态先不上送
                if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val && cot!=ASDU_COT_60870_M_INTROGEN)
                {
                    val = array_data[i].gin;
                    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
                    pt += len;
                    asdu.val[pt++] = dt_val;
                    send_num++;
                }
            }

            // for(j = 0; j < NUM_OBJ_SOE_60870; j++)
            // {
            //     if(dapp->soe_invalid_d[j].gin == array_data[i].gin)
            //     {
            //         if(dapp->soe_invalid_d[j].time.year != 0)
            //         {
            //             if(dapp->soe_invalid_d[j].dt_val == APDU_DCO_ERR_1 || 
            //                 APDU_DCO_ERR_2 == dapp->soe_invalid_d[j].dt_val)
            //                 break;
            //             if(dapp->soe_invalid_d[j].no_send)
            //                 break;
            //         }
            //     }
            // }

            // if(j != NUM_OBJ_SOE_60870)continue;

            // TRACE_DEBUG("dt_val: %d  cot: %d", dt_val, cot);
            // if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val && cot!=ASDU_COT_60870_M_INTROGEN)
            // {
            //     DIQ_t diq = {.diq_all = 0};
            //     val = array_data[i].gin;
            //     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            //     pt += len;
            //     diq.diq_bit.dpi = dt_val & 0x03;
            //     if(dp->ucWithQS == 1)
            //     {
            //         if ((dp->ucCommTest == 1) || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1))
            //         {
            //             diq.diq_bit.IV = 1;
            //         }
            //         else
            //         {
            //             diq.diq_bit.IV = 0;
            //         }
            //     }
            //     asdu.val[pt++] = diq.diq_all;
            //     send_num++;
            // }
            // else
            // {
            //     TRACE_DEBUG("DPI is invalid ");
            //     val = array_data[i].gin;
            //     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            //     pt += len;
            //     asdu.val[pt++] = dt_val;
            //     send_num++;
            // }
        }
        asdu.vsq       = send_num;
    }

    asdu.len       = pt + 2;
    asdu.priority  = priority;
    TRACE_DEBUG("obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}

//双点遥信 不带时标
OBJ_ASDU_60870 makeAsdu3_soe_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len, index1,index2;
    UINT32 val, val1, val2;
    UINT8 dt_val = APDU_DCO_ERR_1;
    OBJ_DATA* dd_obj1;
    OBJ_DATA* dd_obj2;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    int send_num = 0;

    //printf("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
    asdu.type      = ASDU_TYPE_60870_DIQ_NO_STAMP;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];
            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);
            if(cot==ASDU_COT_60870_M_INTROGEN)
            {
                val1 = dd_obj1->ptr->value.c_value;
                val2 = dd_obj2->ptr->value.c_value;
            }
            else
            {
                val1 = dd_obj1->val.uc[0];
                val2 = dd_obj2->val.uc[0];
            }
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }
            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            //中间状态才上送
            if(APDU_DCO_ERR_1 == dt_val || APDU_DCO_ERR_2 == dt_val)
            {
                asdu.val[pt++] = dt_val;
                send_num++;
            }
        }
        //vsq重新设置
        asdu.vsq = send_num | 0x80;
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];
            if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj1->quality_ptr);
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    continue;
            }
            if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj2->quality_ptr);

                if(dd_obj2->quality_ptr->value.c_value != 1)
                    continue;
            }

            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;

            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);
            if(cot==ASDU_COT_60870_M_INTROGEN)
            {
                val1 = dd_obj1->ptr->value.c_value;
                val2 = dd_obj2->ptr->value.c_value;
            }
            else
            {
                val1 = dd_obj1->val.uc[0];
                val2 = dd_obj2->val.uc[0];
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }

            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            
            //中间状态才上送
            if(APDU_DCO_ERR_1 == dt_val || APDU_DCO_ERR_2 == dt_val)
            {
                asdu.val[pt++] = dt_val;
                array_data[i].gi_soe_quality = dt_val;
                send_num++;
            }
        }
        //vsq重新设置
        asdu.vsq = send_num;
    }

    asdu.len       = pt + 2;
    asdu.priority  = priority;
    //printf("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}

// OBJ_ASDU_60870 makeAsdu3_soe_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
// {
//     OBJ_ASDU_60870 asdu;
//     int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len, index1,index2;
//     UINT32 val, val1, val2;
//     UINT8 dt_val = APDU_DCO_ERR_1;
//     OBJ_DATA* dd_obj1;
//     OBJ_DATA* dd_obj2;
//     MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
//     int send_num = 0;

//     //printf("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
//     asdu.type      = ASDU_TYPE_60870_DIQ_NO_STAMP;
//     asdu.vsq       = vsq;

//     pt  = str->pt_cot;
//     len = str->len_cot;
//     val = cot;
//     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//     pt  = str->pt_com_addr;
//     len = str->len_com_addr;
//     val = common_addr;
//     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

//     if(sq != 0)
//     {
//         pt  = str->pt_msg;
//         len = str->len_msg_addr;
//         val = array_data[0].gin;
//         pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//         pt += len;
//         for(i=0; i<num; i++)
//         {
//             index1 = array_data[i].ddt_index[0];
//             index2 = array_data[i].ddt_index[1];
//             dd_obj1 = &dp->obj_allst[index1];
//             dd_obj2 = &dp->obj_allst[index2];
//             if(cot==ASDU_COT_60870_M_INTROGEN)
//             {
//                 val1 = dd_obj1->ptr->value.c_value;
//                 val2 = dd_obj2->ptr->value.c_value;
//             }
//             else
//             {
//                 val1 = dd_obj1->val.uc[0];
//                 val2 = dd_obj2->val.uc[0];
//             }
//             if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
//             {
//                 dt_val = APDU_DCO_OPEN;
//             }
//             if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
//             {
//                 dt_val = APDU_DCO_CLOSE;
//             }
//             if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
//             {
//                 dt_val = APDU_DCO_ERR_1;
//             }
//             if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
//             {
//                 dt_val = APDU_DCO_ERR_2;
//             }

//             if(dd_obj1->quality_ptr!=NULL)
//             {
//                 getInVarVal(dd_obj1->quality_ptr); 
//                 if(dd_obj1->quality_ptr->value.c_value != 1)
//                     dt_val |= 0x80;
//             }
//             if(dd_obj2->quality_ptr!=NULL)
//             {
//                 getInVarVal(dd_obj2->quality_ptr); 
//                 if(dd_obj2->quality_ptr->value.c_value != 1)
//                     dt_val |= 0x80;
//             }
        
//             if(APDU_DCO_ERR_1 == dt_val || APDU_DCO_ERR_2 == dt_val)
//             {
//                 asdu.val[pt++] = dt_val;
//                 send_num++;
//             }
//         }
//         asdu.vsq = send_num | 0x80;
//     }
//     else
//     {
//         pt  = str->pt_msg;
//         len = str->len_msg_addr;
//         for(i=0; i<num; i++)
//         {
//             index1 = array_data[i].ddt_index[0];
//             index2 = array_data[i].ddt_index[1];
//             dd_obj1 = &dp->obj_allst[index1];
//             dd_obj2 = &dp->obj_allst[index2];

//             if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
//             {
//                 getInVarVal(dd_obj1->quality_ptr);
//                 if(dd_obj1->quality_ptr->value.c_value != 1)
//                     continue;
//             }
//             if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
//             {
//                 getInVarVal(dd_obj2->quality_ptr);

//                 if(dd_obj2->quality_ptr->value.c_value != 1)
//                     continue;
//             }

//             val = array_data[i].gin;
//             pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//             pt += len;

//             if(cot==ASDU_COT_60870_M_INTROGEN)
//             {
//                 val1 = dd_obj1->ptr->value.c_value;
//                 val2 = dd_obj2->ptr->value.c_value;
//             }
//             else
//             {
//                 val1 = dd_obj1->val.uc[0];
//                 val2 = dd_obj2->val.uc[0];
//             }

//             if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
//             {
//                 dt_val = APDU_DCO_OPEN;
//             }
//             if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
//             {
//                 dt_val = APDU_DCO_CLOSE;
//             }

//             if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
//             {
//                 dt_val = APDU_DCO_ERR_1;
//             }
//             if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
//             {
//                 dt_val = APDU_DCO_ERR_2;
//             }

//             if(dd_obj1->quality_ptr!=NULL)
//             {
//                 getInVarVal(dd_obj1->quality_ptr); 
//                 if(dd_obj1->quality_ptr->value.c_value != 1)
//                     dt_val |= 0x80;
//             }
//             if(dd_obj2->quality_ptr!=NULL)
//             {
//                 getInVarVal(dd_obj2->quality_ptr); 
//                 if(dd_obj2->quality_ptr->value.c_value != 1)
//                     dt_val |= 0x80;
//             }
            
//             if(APDU_DCO_ERR_1 == dt_val || APDU_DCO_ERR_2 == dt_val)
//             {
//                 asdu.val[pt++] = dt_val;
//                 send_num++;
//             }
//         }
//         asdu.vsq = send_num;
//     }

//     asdu.len       = pt + 2;
//     asdu.priority  = priority;
//     //printf("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
//     return asdu;
// }


// OBJ_ASDU_60870 makeAsdu3_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
// {
//     OBJ_ASDU_60870 asdu;
//     int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len;
//     UINT32 val;

//     //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
//     asdu.type      = ASDU_TYPE_60870_DIQ_NO_STAMP;
//     asdu.vsq       = vsq;

//     pt  = str->pt_cot;
//     len = str->len_cot;
//     val = cot;
//     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//     pt  = str->pt_com_addr;
//     len = str->len_com_addr;
//     val = common_addr;
//     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

//     if(sq != 0)
//     {
//         pt  = str->pt_msg;
//         len = str->len_msg_addr;
//         val = array_data[0].gin;
//         pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//         pt += len;
//         for(i=0; i<num; i++)
//         {
//             if(cot==ASDU_COT_60870_M_INTROGEN)
//                 asdu.val[pt++] =array_data[i].ptr->value.c_value;
//             else
//                 asdu.val[pt++] =array_data[i].val.uc[0];
//         }
//     }
//     else
//     {
//         pt  = str->pt_msg;
//         len = str->len_msg_addr;
//         for(i=0; i<num; i++)
//         {
//             val = array_data[i].gin;
//             pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//             pt += len;
//             if(cot==ASDU_COT_60870_M_INTROGEN)
//                 asdu.val[pt++] =array_data[i].ptr->value.c_value;

//             else
//                 asdu.val[pt++] =array_data[i].val.uc[0];
//         }
//     }
//     asdu.len       = pt + 2;
//     asdu.priority  = priority;
//     //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
//     return asdu;
// }

/**
 * @brief   ?????????????
 */
OBJ_ASDU_60870 makeAsdu30_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len,tmp;
    UINT32 val;
    OBJ_TIME time;

    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;

    //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
    asdu.type      = ASDU_TYPE_60870_SIQ_WITH_STAMP;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            getInVarVal(array_data[i].ptr);
            val  = array_data[i].val.uc[0] & 0x01;

            if(array_data[i].quality_ptr != NULL)
            {
                //质量位判断
               getInVarVal(array_data[i].quality_ptr); 
               if(array_data[i].quality_ptr->value.c_value != 1)
               {
                    val |= 0x80;
               }
            }
            // SIQ_t siq = {.siq_all = 0};
            // siq.siq_bit.spi = array_data[i].val.uc[0] & 0x01;
            // if(dp->ucWithQS == 1)
            // {
            //     if ((dp->ucCommTest == 1))  // || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1)
            //     {
            //         siq.siq_bit.IV = 1;
            //     }
            // }
            // asdu.val[pt++] = siq.siq_all;
            //asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];

            time = array_data[i].t;
            tmp = time.sec * 1000 + time.ms;
            asdu.val[pt++]  = tmp & 0xff;
            asdu.val[pt++]  = (tmp >> 8) & 0xff;
            UINT8 minVal = time.min & 0x3f;
            if((dp->ucClockSyncExpired != 0) || (dp->ucClockSyncFini != 1))
            {
                TRACE_DEBUG("timestamp is invalid");
                minVal |= 0x80;
            }
            asdu.val[pt++]  = minVal; 
            asdu.val[pt++]  = time.hour & 0x1f; /*bit0 - bit5 */
            asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
            asdu.val[pt++]  = time.mon & 0x0f;
            asdu.val[pt++]  = (time.year % 100) & 0x7f;
        }
    }
    else
    {
        // SIQ_t siq = {.siq_all = 0};
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            if(array_data[i].quality_ptr != NULL && cot!=ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(array_data[i].quality_ptr);
                if(!(array_data[i].cause == 1)) 
                {
                    if(array_data[i].quality_ptr->value.c_value != 1)
                        continue;
                }
                else
                    array_data[i].cause = 0;

            }

            getInVarVal(array_data[i].ptr);
            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;
            
            val = array_data[i].val.uc[0];
            if(array_data[i].quality_ptr != NULL)
            {
                //质量位判断
               getInVarVal(array_data[i].quality_ptr); 
               if(array_data[i].quality_ptr->value.c_value != 1)
               {
                    val |= 0x80;
               }
            }
            asdu.val[pt++] = val;
            // siq.siq_bit.spi = array_data[i].val.uc[0] & 0x01;
            // if(dp->ucWithQS == 1)
            // {
            //     if ((dp->ucCommTest == 1))  // || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1)
            //     {
            //         siq.siq_bit.IV = 1;
            //     }
            // }
            // asdu.val[pt++] = siq.siq_all;

            //asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];

            time = array_data[i].t;
            tmp = time.sec * 1000 + time.ms;
            asdu.val[pt++]  = tmp & 0xff;
            asdu.val[pt++]  = (tmp >> 8) & 0xff;
            UINT8 minVal = time.min & 0x3f;
            if((dp->ucClockSyncExpired != 0) || (dp->ucClockSyncFini != 1))
            {
                minVal |= 0x80; 
            }
            asdu.val[pt++]  = minVal;
            asdu.val[pt++]  = time.hour & 0x1f;
            asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
            asdu.val[pt++]  = time.mon & 0x0f;
            asdu.val[pt++]  = (time.year % 100) & 0x7f;
            //TRACE_DEBUG("60870 asdu 30 st gin = %x val = %d\n",array_data[i].gin,array_data[i].val[0]);
        }
    }
    asdu.len       = pt + 2;
    asdu.priority  = priority;
    //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}


/**
 * @brief   双点遥信，带时标
 */
OBJ_ASDU_60870 makeAsdu31_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,j,num = vsq & 0x7f,sq = vsq & 0x80,pt,len,tmp, index1, index2;
    UINT32 val;
    OBJ_TIME time;
    UINT32 val1, val2;
    UINT8 dt_val = APDU_DCO_ERR_1;
    OBJ_DATA* dd_obj1;
    OBJ_DATA* dd_obj2;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    int send_num = 0;

    printf("obj_num = %d len = %d\n",num,asdu.len);
    asdu.type      = ASDU_TYPE_60870_DIQ_WITH_STAMP;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len); 
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len); 

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);     
        pt += len;
        for(i=0; i<num; i++)
        {
            //asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];
            
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];
            TRACE_DEBUG("index1 = %d index2 = %d" , index1, index2);
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];

            if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    continue;
            }
            if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    continue;
            }

            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);
            val1 = dd_obj1->val.uc[0];
            val2 = dd_obj2->val.uc[0];
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }

            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }

            for(j = 0; j < NUM_OBJ_SOE_60870; j++)
            {
                if(dapp->soe_invalid_d[j].gin == (array_data[0].gin + i))
                {
                    dapp->soe_invalid_d[j].asdu_str = *str;
                    dapp->soe_invalid_d[j].common_addr = common_addr;
                    dapp->soe_invalid_d[j].no_send = 0;
                   
                    if(dapp->soe_invalid_d[j].dt_val == dt_val)
                        dapp->soe_invalid_d[j].no_send = 1;
                    dapp->soe_invalid_d[j].dt_val = dt_val;
                    dapp->soe_invalid_d[j].time = array_data[i].t;
                    dapp->soe_invalid_d[j].index1 = index1;
                    dapp->soe_invalid_d[j].index2 = index2;
                    dapp->soe_invalid_d[j].ddata = array_data[i];
                    sys_get_tval(&dapp->soe_invalid_d[j].t_val);
                    break;
                }
            }

            TRACE_DEBUG("no_send = %d  dt_val = %d ", dapp->soe_invalid_d[j].no_send, dt_val);
            if(dapp->soe_invalid_d[j].no_send != 1)
            {
                if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val)
                {
                    
                    DIQ_t diq = {.diq_all = 0};
                    diq.diq_bit.dpi = dt_val & 0x03;
                    if(dp->ucWithQS == 1)
                    {
                        if ((dp->ucCommTest == 1))  //|| (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1)
                        {
                            diq.diq_bit.IV = 1;
                        }
                    }
                    asdu.val[pt++] = diq.diq_all;

                    time = array_data[i].t;
                    tmp = time.sec * 1000 + time.ms;
                    asdu.val[pt++]  = tmp & 0xff;
                    asdu.val[pt++]  = (tmp >> 8) & 0xff;
                    UINT8 minVal = time.min & 0x3f;
                    if((dp->ucClockSyncExpired == 0) || (dp->ucClockSyncFini == 1))
                    {
                        asdu.val[pt++]  = minVal;
                    }
                    else
                    {
                        asdu.val[pt++]  = (minVal | 0x80);
                    }
                    
                    // asdu.val[pt++]  = time.min & 0x3f;
                    asdu.val[pt++]  = time.hour & 0x1f;
                    asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
                    asdu.val[pt++]  = time.mon & 0x0f;
                    asdu.val[pt++]  = (time.year % 100) & 0x7f;
                    send_num++;
                }
            }  
        }
        asdu.vsq       = send_num | 0x80;
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            //asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];

            TRACE_DEBUG("index1 = %d index2 = %d", index1, index2);
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];

            if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj1->quality_ptr);
                TRACE_DEBUG("cause: %d qualVal: %d", dd_obj1->cause, dd_obj1->quality_ptr->value.c_value);
                if(!(dd_obj1->cause == 1)) 
                {
                    if(dd_obj1->quality_ptr->value.c_value != 1)
                        continue;
                }
                else
                    dd_obj1->cause = 0;
            }
            if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj2->quality_ptr);
                TRACE_DEBUG("cause: %d qualVal: %d", dd_obj1->cause, dd_obj1->quality_ptr->value.c_value);
                if(!(dd_obj2->cause == 1)) 
                {
                    if(dd_obj2->quality_ptr->value.c_value != 1)
                        continue;
                }
                else
                    dd_obj2->cause = 0;
            }

            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);
            val1 = dd_obj1->val.uc[0];
            val2 = dd_obj2->val.uc[0];
            TRACE_DEBUG("val1 = %d val2 = %d", val1, val2);
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }
            // TRACE_DEBUG("dt_val = %d", dt_val);

            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }

             //保存obj_data
            for(j = 0; j < NUM_OBJ_SOE_60870; j++)
            {
                if(dapp->soe_invalid_d[j].gin == array_data[i].gin)
                {
                    dapp->soe_invalid_d[j].asdu_str = *str;
                    dapp->soe_invalid_d[j].common_addr = common_addr;
                    dapp->soe_invalid_d[j].no_send = 0;
                    //和保存的报文相同则不上送
                    // printf("soe_invalid_d[%d].dt_val: %d dt_val:%d %d\n", j, soe_invalid_d[j].dt_val, dt_val, 
                    //    dp->soe_invalid_jtime);
                    if(dapp->soe_invalid_d[j].dt_val == dt_val)
                        dapp->soe_invalid_d[j].no_send = 1;
                    dapp->soe_invalid_d[j].dt_val = dt_val;
                    dapp->soe_invalid_d[j].time = array_data[i].t;
                    dapp->soe_invalid_d[j].index1 = index1;
                    dapp->soe_invalid_d[j].index2 = index2;
                    dapp->soe_invalid_d[j].ddata = array_data[i];
                    sys_get_tval(&dapp->soe_invalid_d[j].t_val);
                    //printf("t_val tv_sec: %d tv_usec: %d\n", soe_invalid_d[j].t_val.tv_sec, soe_invalid_d[j].t_val.tv_usec);
                    break;
                }
            }

            TRACE_DEBUG("no_send: %d", dapp->soe_invalid_d[j].no_send);
            if(dapp->soe_invalid_d[j].no_send != 1) 
            {
                if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val)
                {
                    val = array_data[i].gin;
                    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
                    pt += len;
                    asdu.val[pt++] = dt_val;
                    //时间信息体
                    time = array_data[i].t;
                    tmp = time.sec * 1000 + time.ms;
                    asdu.val[pt++]  = tmp & 0xff;
                    asdu.val[pt++]  = (tmp >> 8) & 0xff;
                    if((dp->ucClockSyncExpired == 0) && (dp->ucClockSyncFini == 1))
                        asdu.val[pt++]  = time.min & 0x3f;
                    else
                        asdu.val[pt++]  = (time.min & 0x3f ) | 0x80;

                    asdu.val[pt++]  = time.hour & 0x1f;
                    asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
                    asdu.val[pt++]  = time.mon & 0x0f;
                    asdu.val[pt++]  = (time.year % 100) & 0x7f;
                    send_num++;
                }
            }

#if 0
            for(j = 0; j < NUM_OBJ_SOE_60870; j++)
            {
                if(dapp->soe_invalid_d[j].gin == array_data[i].gin)
                {
                    dapp->soe_invalid_d[j].asdu_str = *str;
                    dapp->soe_invalid_d[j].common_addr = common_addr;
                    dapp->soe_invalid_d[j].no_send = 0;
                    
                    //printf("soe_invalid_d[%d].dt_val: %d dt_val:%d %d\n", j, soe_invalid_d[j].dt_val, dt_val, 
                    //    dp->soe_invalid_jtime);
                    if(dapp->soe_invalid_d[j].dt_val == dt_val)
                        dapp->soe_invalid_d[j].no_send = 1;
                    dapp->soe_invalid_d[j].dt_val = dt_val;
                    dapp->soe_invalid_d[j].time = array_data[i].t;
                    dapp->soe_invalid_d[j].index1 = index1;
                    dapp->soe_invalid_d[j].index2 = index2;
                    dapp->soe_invalid_d[j].ddata = array_data[i];
                    sys_get_tval(&dapp->soe_invalid_d[j].t_val);
                    //printf("t_val tv_sec: %d tv_usec: %d\n", soe_invalid_d[j].t_val.tv_sec, soe_invalid_d[j].t_val.tv_usec);
                    break;
                }
            }

            TRACE_DEBUG("no_send = %d  dt_val = %d ", dapp->soe_invalid_d[j].no_send, dt_val);
            if(dapp->soe_invalid_d[j].no_send != 1) 
            {
                if(APDU_DCO_ERR_1 != dt_val && APDU_DCO_ERR_2 != dt_val)
                {
                    val = array_data[i].gin;
                    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
                    pt += len;
                    
                    DIQ_t diq = {.diq_all = 0};
                    diq.diq_bit.dpi = dt_val & 0x03;
                    if(dp->ucWithQS == 1)
                    {
                        if ((dp->ucCommTest == 1))  // || (dp->ucClockSyncExpired == 1) || (dp->ucClockSyncFini != 1)
                        {
                            diq.diq_bit.IV = 1;
                        }
                    }
                    asdu.val[pt++] = diq.diq_all;
                    //asdu.val[pt++] = dt_val;
                    
                    time = array_data[i].t;
                    tmp = time.sec * 1000 + time.ms;
                    asdu.val[pt++]  = tmp & 0xff;
                    asdu.val[pt++]  = (tmp >> 8) & 0xff;
                    // asdu.val[pt++]  = time.min & 0x3f;
                    UINT8 minVal = time.min & 0x3f;
                    if((dp->ucClockSyncExpired != 0) || (dp->ucClockSyncFini != 1))
                    {
                        minVal |= 0x80; 
                    }
                    asdu.val[pt++] = minVal;
                    asdu.val[pt++]  = time.hour & 0x1f;
                    asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
                    asdu.val[pt++]  = time.mon & 0x0f;
                    asdu.val[pt++]  = (time.year % 100) & 0x7f;
                    send_num++;
                }
            }
#endif
        }

        asdu.vsq       = send_num;
    }
    asdu.len       = pt + 2;
    asdu.priority  = priority;
    printf("obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}
OBJ_ASDU_60870 makeAsdu31_soe_60870(APP_60870 *dapp,UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len,tmp, index1, index2;
    UINT32 val;
    OBJ_TIME time;
    UINT32 val1, val2;
    UINT8 dt_val = APDU_DCO_ERR_1;
    OBJ_DATA* dd_obj1;
    OBJ_DATA* dd_obj2;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    int send_num = 0;

    asdu.type      = ASDU_TYPE_60870_DIQ_WITH_STAMP;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];
           if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    continue;
            }
            if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    continue;
            }
            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);
            val1 = dd_obj1->val.uc[0];
            val2 = dd_obj2->val.uc[0];
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }
            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(APDU_DCO_ERR_1 == dt_val || APDU_DCO_ERR_2 == dt_val)
            {
                //仅上送无效状态
                asdu.val[pt++] = dt_val;

                //时间信息体
                time = array_data[i].t;
                tmp = time.sec * 1000 + time.ms;
                asdu.val[pt++]  = tmp & 0xff;
                asdu.val[pt++]  = (tmp >> 8) & 0xff;
                if(dapp->p_data->ucClockSyncFini == 1)
                asdu.val[pt++]  = time.min & 0x3f;
                else
                asdu.val[pt++]  = (time.min & 0x3f ) | 0x80;
                asdu.val[pt++]  = time.hour & 0x1f;
                asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
                asdu.val[pt++]  = time.mon & 0x0f;
                asdu.val[pt++]  = (time.year % 100) & 0x7f;
                send_num++;
            } 
        }
        //vsq重新设置
        asdu.vsq       = send_num | 0x80;
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            //asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];
            index1 = array_data[i].ddt_index[0];
            index2 = array_data[i].ddt_index[1];
            dd_obj1 = &dp->obj_allst[index1];
            dd_obj2 = &dp->obj_allst[index2];
            if(dd_obj1->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj1->quality_ptr);
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    continue;
            }
            if(dd_obj2->quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(dd_obj2->quality_ptr);

                if(dd_obj2->quality_ptr->value.c_value != 1)
                    continue;
            }
            getInVarVal(dd_obj1->ptr);
            getInVarVal(dd_obj2->ptr);
            val1 = dd_obj1->val.uc[0];
            val2 = dd_obj2->val.uc[0];
            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_OPEN;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_CLOSE;
            }

            if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            {
                dt_val = APDU_DCO_ERR_1;
            }
            if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            {
                dt_val = APDU_DCO_ERR_2;
            }
            if(dd_obj1->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj1->quality_ptr); 
                if(dd_obj1->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }
            if(dd_obj2->quality_ptr!=NULL)
            {
                getInVarVal(dd_obj2->quality_ptr); 
                if(dd_obj2->quality_ptr->value.c_value != 1)
                    dt_val |= 0x80;
            }

            if(APDU_DCO_ERR_1 == dt_val || APDU_DCO_ERR_2 == dt_val)
            {
                val = array_data[i].gin;
                pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
                pt += len;
                asdu.val[pt++] = dt_val;
                //时间信息体
                time = array_data[i].t;
                tmp = time.sec * 1000 + time.ms;
                asdu.val[pt++]  = tmp & 0xff;
                asdu.val[pt++]  = (tmp >> 8) & 0xff;
                if((dapp->p_data->ucClockSyncFini == 1) && (dapp->p_data->ucClockSyncExpired == 0))
                    asdu.val[pt++]  = time.min & 0x3f;
                else
                    asdu.val[pt++]  = (time.min & 0x3f ) | 0x80;
                asdu.val[pt++]  = time.hour & 0x1f;
                asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
                asdu.val[pt++]  = time.mon & 0x0f;
                asdu.val[pt++]  = (time.year % 100) & 0x7f;
                send_num++;
            }
        }
        //vsq重新设置
        asdu.vsq       = send_num;
    }
    asdu.len       = pt + 2;
    asdu.priority  = priority;
    return asdu;
}

// OBJ_ASDU_60870 makeAsdu31_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
// {
//     OBJ_ASDU_60870 asdu;
//     int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len,tmp;
//     UINT32 val;
//     OBJ_TIME time;

//     //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
//     asdu.type      = ASDU_TYPE_60870_DIQ_WITH_STAMP;
//     asdu.vsq       = vsq;

//     pt  = str->pt_cot;
//     len = str->len_cot;
//     val = cot;
//     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//     pt  = str->pt_com_addr;
//     len = str->len_com_addr;
//     val = common_addr;
//     pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

//     if(sq != 0)
//     {
//         pt  = str->pt_msg;
//         len = str->len_msg_addr;
//         val = array_data[0].gin;
//         pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//         pt += len;
//         for(i=0; i<num; i++)
//         {
//             asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];
//             //????????
//             time = array_data[i].t;
//             tmp = time.sec * 1000 + time.ms;
//             asdu.val[pt++]  = tmp & 0xff;
//             asdu.val[pt++]  = (tmp >> 8) & 0xff;
//             asdu.val[pt++]  = time.min & 0x3f;
//             asdu.val[pt++]  = time.hour & 0x1f;
//             asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
//             asdu.val[pt++]  = time.mon & 0x0f;
//             asdu.val[pt++]  = (time.year % 100) & 0x7f;
//         }
//     }
//     else
//     {
//         pt  = str->pt_msg;
//         len = str->len_msg_addr;
//         for(i=0; i<num; i++)
//         {
//             val = array_data[i].gin;
//             pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
//             pt += len;
//             asdu.val[pt++] = array_data[i].val.uc[0];//.ptr->value.c_value;//array_data[i].val[0];
//             //????????
//             time = array_data[i].t;
//             tmp = time.sec * 1000 + time.ms;
//             asdu.val[pt++]  = tmp & 0xff;
//             asdu.val[pt++]  = (tmp >> 8) & 0xff;
//             asdu.val[pt++]  = time.min & 0x3f;
//             asdu.val[pt++]  = time.hour & 0x1f;
//             asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
//             asdu.val[pt++]  = time.mon & 0x0f;
//             asdu.val[pt++]  = (time.year % 100) & 0x7f;
//         }
//     }
//     asdu.len       = pt + 2;
//     asdu.priority  = priority;
//     //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
//     return asdu;
// }



OBJ_ASDU_60870 makeAsdu9_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len;
    UINT32 val;
    VAL_4B tmp;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;

    asdu.type      = ASDU_TYPE_60870_MEASUER_NORM_VAL;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.i = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm * MX_TYPE_NAV_RATE;
            }
            else
            {
                tmp.i = array_data[i].ptr->value.f_value * MX_TYPE_NAV_RATE;
            }
            tmp.i *= array_data[i].coef;
            //tmp.i = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm * MX_TYPE_NAV_RATE;//(int)(((VAL_4B *)array_data[i].val)->f * MX_TYPE_NAV_RATE);
            asdu.val[pt++] = tmp.uc[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1] & 0xff;
            if(dp->ucWithQS == 1)
            {
                QDS_t qds = {.qds_all = 0};
                if(dp->ucCommTest == 1)
                {
                    qds.qds_bit.IV = 1;
                }
                else
                {
                    qds.qds_bit.IV = 0;
                }
                TRACE_DEBUG("curVal: %d  minVal: %.3f   maxVal: %0.3f",tmp.i, array_data[i].minVal, array_data[i].maxVal);

                if(((tmp.i * 1.0) > array_data[i].maxVal) || ((tmp.i * 1.0) < array_data[i].minVal))
                {
                    qds.qds_bit.OV = 1;
                }
                else
                {
                    qds.qds_bit.OV = 0;
                }
                array_data[i].ptr->q_value_no &= 0xff00;
                array_data[i].ptr->q_value_no |= qds.qds_all;       
            }
            asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);
        }
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.i = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm * MX_TYPE_NAV_RATE;
            }
            else
            {
                tmp.i = array_data[i].ptr->value.f_value * MX_TYPE_NAV_RATE;
            }
            tmp.i *= array_data[i].coef;
            //tmp.i = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm * MX_TYPE_NAV_RATE;//(int)(((VAL_4B *)array_data[i].val)->f * MX_TYPE_NAV_RATE);
            asdu.val[pt++] = tmp.uc[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1] & 0xff;
            if(dp->ucWithQS == 1)
            {
                QDS_t qds = {.qds_all = 0};
                if(dp->ucCommTest == 1)
                {
                    qds.qds_bit.IV = 1;
                }
                else
                {
                    qds.qds_bit.IV = 0;
                }
                TRACE_DEBUG("curVal: %d  minVal: %.3f   maxVal: %0.3f",tmp.i, array_data[i].minVal, array_data[i].maxVal);

                if(((tmp.i * 1.0) > array_data[i].maxVal) || ((tmp.i * 1.0) < array_data[i].minVal))
                {
                    qds.qds_bit.OV = 1;
                }
                else
                {
                    qds.qds_bit.OV = 0;
                }
                array_data[i].ptr->q_value_no &= 0xff00;
                array_data[i].ptr->q_value_no |= qds.qds_all;       //???????λ
            }
            asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);
        }
    }

    asdu.len = pt + 2;
    asdu.priority  = priority;
    //TRACE_DEBUG("ASDU 13  obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}



OBJ_ASDU_60870 makeAsdu13_60870(APP_60870 *dapp, UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len;
    UINT32 val;
    VAL_4B tmp;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    UINT16 num_send = 0;


    asdu.type      = ASDU_TYPE_60870_MEASUER_FLOAT_VAL;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
   pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    //源地址镜像,非总召为0
    if(cot==ASDU_COT_60870_M_INTROGEN)
        pushUINT32ToUINT8Buff(dapp->origin_addr, &(asdu.val[pt+1]),1);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            }
            else
            {
                tmp.f = array_data[i].ptr->value.f_value;
            }
            tmp.f *= array_data[i].coef;     
            //tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            asdu.val[pt++] = tmp.uc[0];//array_data[i].val[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1];//array_data[i].val[1] & 0xff;
            asdu.val[pt++] = tmp.uc[2];//array_data[i].val[2] & 0xff;
            asdu.val[pt++] = tmp.uc[3];//array_data[i].val[3] & 0xff;

            if(array_data[i].quality_ptr!=NULL)
            {
                getInVarVal(array_data[i].quality_ptr); 
                if(array_data[i].quality_ptr->value.c_value != 1)
                    val |= 0x80;
            }
            asdu.val[pt++] = val;

            // if(dp->ucWithQS == 1)
            // {
            //     QDS_t qds = {.qds_all = 0};
            //     if(dp->ucCommTest == 1)         
            //     {
            //         qds.qds_bit.IV = 1;
            //     }
            //     else
            //     {
            //         qds.qds_bit.IV = 0;
            //     }
            //     TRACE_DEBUG("curVal: %0.3f  minVal: %.3f   maxVal: %0.3f",tmp.f, array_data[i].minVal, array_data[i].maxVal);
            //     if((tmp.f > array_data[i].maxVal) || (tmp.f < array_data[i].minVal))
            //     {
            //         TRACE_DEBUG("+++ mx OV");
            //         qds.qds_bit.OV = 1;
            //     }
            //     else
            //     {
            //         qds.qds_bit.OV = 0;
            //     }
            //     array_data[i].ptr->q_value_no &= 0xff00;
            //     array_data[i].ptr->q_value_no |= qds.qds_all;       
            // }
            // asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);//array_data[i].q.uc[0];
        }
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            if(array_data[i].quality_ptr != NULL && cot != ASDU_COT_60870_M_INTROGEN)
            {
                getInVarVal(array_data[i].quality_ptr); 
                
                if(!(array_data[i].cause == 1)) 
                {
                    //如果不是质量位突变
                    if(array_data[i].quality_ptr->value.c_value != 1)
                        continue;
                }
                else
                    array_data[i].cause = 0;
            }

            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            }
            else
            {
                tmp.f = array_data[i].ptr->value.f_value;
            }

            val = 0;
            if(tmp.f < array_data[i].desc->config.d_float.min || 
                tmp.f > array_data[i].desc->config.d_float.max)
                val = 1;

            tmp.f *= array_data[i].coef;      
            //tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            asdu.val[pt++] = tmp.uc[0];//array_data[i].val[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1];//array_data[i].val[1] & 0xff;
            asdu.val[pt++] = tmp.uc[2];//array_data[i].val[2] & 0xff;
            asdu.val[pt++] = tmp.uc[3];//array_data[i].val[3] & 0xff;

            array_data[i].gi_mx_val = tmp;
            
            if(array_data[i].quality_ptr!=NULL)
            {
                getInVarVal(array_data[i].quality_ptr); 
                if(array_data[i].quality_ptr->value.c_value != 1)
                    val |= 0x80;
            }
            array_data[i].gi_soe_quality = val;
            asdu.val[pt++] = val;
            num_send++;
            // if(dp->ucWithQS == 1)
            // {
            //     QDS_t qds;
            //     qds.qds_all = 0;

            //     if(dp->ucCommTest == 1)
            //     {
            //         qds.qds_bit.IV = 1;
            //     }
            //     else
            //     {
            //         qds.qds_bit.IV = 0;
            //     }
            //     TRACE_DEBUG("curVal: %0.3f  minVal: %.3f   maxVal: %0.3f",tmp.f, array_data[i].minVal, array_data[i].maxVal);
            //     if((tmp.f > array_data[i].maxVal) || (tmp.f < array_data[i].minVal))
            //     {
            //         TRACE_DEBUG("+++ mx OV");
            //         qds.qds_bit.OV = 1;
            //     }
            //     else
            //     {
            //         qds.qds_bit.OV = 0;
            //     }
            //     array_data[i].ptr->q_value_no &= 0xff00;
            //     array_data[i].ptr->q_value_no |= qds.qds_all;      
            // }
            // asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);//array_data[i].q.uc[0];
        }
        asdu.vsq = num_send;
    }

    asdu.len = pt + 2;
    asdu.priority  = priority;
    //TRACE_DEBUG("ASDU 13  obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}


OBJ_ASDU_60870 makeAsdu206_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len;
    UINT32 val;
    VAL_4B tmp;

    asdu.type      = ASDU_TYPE_60870_CUM_FLOAT_NS;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            }
            else
            {
                tmp.f = array_data[i].ptr->value.f_value;
            }
            //tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            asdu.val[pt++] = tmp.uc[0];//array_data[i].val[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1];//array_data[i].val[1] & 0xff;
            asdu.val[pt++] = tmp.uc[2];//array_data[i].val[2] & 0xff;
            asdu.val[pt++] = tmp.uc[3];//array_data[i].val[3] & 0xff;
            asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);//array_data[i].q.uc[0];
        }
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            }
            else
            {
                tmp.f = array_data[i].ptr->value.f_value;
            }
            //tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            asdu.val[pt++] = tmp.uc[0];//array_data[i].val[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1];//array_data[i].val[1] & 0xff;
            asdu.val[pt++] = tmp.uc[2];//array_data[i].val[2] & 0xff;
            asdu.val[pt++] = tmp.uc[3];//array_data[i].val[3] & 0xff;
            asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);//array_data[i].q.uc[0];
        }
    }

    asdu.len = pt + 2;
    asdu.priority  = priority;
    //TRACE_DEBUG("ASDU 13  obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}
//??? ?????? ?????
OBJ_ASDU_60870 makeAsdu207_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,OBJ_DATA *array_data)
{
    OBJ_ASDU_60870 asdu;
    int i,num = vsq & 0x7f,sq = vsq & 0x80,pt,len;
    UINT32 val;
    VAL_4B tmp;
    OBJ_TIME time;

    asdu.type      = ASDU_TYPE_60870_CUM_FLOAT_WS;
    asdu.vsq       = vsq;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    if(sq != 0)
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        val = array_data[0].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(i=0; i<num; i++)
        {
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            }
            else
            {
                tmp.f = array_data[i].ptr->value.f_value;
            }
            //tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            asdu.val[pt++] = tmp.uc[0];//array_data[i].val[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1];//array_data[i].val[1] & 0xff;
            asdu.val[pt++] = tmp.uc[2];//array_data[i].val[2] & 0xff;
            asdu.val[pt++] = tmp.uc[3];//array_data[i].val[3] & 0xff;
            asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);//array_data[i].q.uc[0];
            //????????
            time = array_data[i].t;
            tmp.ui = time.sec * 1000 + time.ms;
            asdu.val[pt++]  = tmp.uc[0];
            asdu.val[pt++]  = tmp.uc[1];
            asdu.val[pt++]  = time.min & 0x3f;
            asdu.val[pt++]  = time.hour & 0x1f;
            asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
            asdu.val[pt++]  = time.mon & 0x0f;
            asdu.val[pt++]  = (time.year % 100) & 0x7f;
            TRACE_DEBUG("ENER %d time = ",i);
            showTime(&time);
            TRACE_DEBUG("\n");
        }
    }
    else
    {
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        for(i=0; i<num; i++)
        {
            val = array_data[i].gin;
            pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
            pt += len;
            if(array_data[i].desc->config.d_float.prm)
            {
                tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            }
            else
            {
                tmp.f = array_data[i].ptr->value.f_value;
            }
            //tmp.f = array_data[i].ptr->value.f_value * array_data[i].desc->config.d_float.norm / array_data[i].desc->config.d_float.prm;
            asdu.val[pt++] = tmp.uc[0];//array_data[i].val[0] & 0xff;
            asdu.val[pt++] = tmp.uc[1];//array_data[i].val[1] & 0xff;
            asdu.val[pt++] = tmp.uc[2];//array_data[i].val[2] & 0xff;
            asdu.val[pt++] = tmp.uc[3];//array_data[i].val[3] & 0xff;
            asdu.val[pt++] = (UINT8)(array_data[i].ptr->q_value_no & 0xff);//array_data[i].q.uc[0];
            //????????
            time = array_data[i].t;
            tmp.ui = time.sec * 1000 + time.ms;
            asdu.val[pt++]  = tmp.uc[0];
            asdu.val[pt++]  = tmp.uc[1];
            asdu.val[pt++]  = time.min & 0x3f;
            asdu.val[pt++]  = time.hour & 0x1f;
            asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
            asdu.val[pt++]  = time.mon & 0x0f;
            asdu.val[pt++]  = (time.year % 100) & 0x7f;
        }
    }

    asdu.len = pt + 2;
    asdu.priority  = priority;
    //TRACE_DEBUG("ASDU 13  obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}


//??????? //?????????????????????ptr?????val?????????????????????????????????
OBJ_ASDU_60870 makeAsdu42_60870(UINT8 vsq,UINT32 cot,UINT32 common_addr,STR_ASDU_60870 *str,INT32 priority,ONE_EVENT *event)
{
    OBJ_ASDU_60870 asdu;
    int i,j,pt,tmp,type_mx,len_data,len;
    OBJ_TIME time;
    UINT32 val;

    //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);

    asdu.type      = ASDU_TYPE_60870_EVENT_FAULT;
    asdu.vsq       = vsq;
    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    pt = str->pt_msg;
    //???
    asdu.val[pt++]    = event->num_trip;                              // ????????????
    asdu.val[pt++]    = ASDU_TYPE_60870_SIQ_WITH_STAMP; // ??????? ????????????
    for(i=0; i<event->num_trip; i++)
    {
        len = 2;//str->len_msg_addr;
        val = event->array_trip[i].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        asdu.val[pt++]    = event->array_trip[i].val.uc[0];
        //????????
        time = event->array_trip[i].t;
        tmp = time.sec * 1000 + time.ms;
        asdu.val[pt++]  = tmp & 0xff;
        asdu.val[pt++]  = (tmp >> 8) & 0xff;
        asdu.val[pt++]  = time.min & 0x3f;
        asdu.val[pt++]  = time.hour & 0x1f;
        asdu.val[pt++]  = ((time.day & 0x1f) | ((time.week<<5)&0xe0))&0xff;
        asdu.val[pt++]  = time.mon & 0x0f;
        asdu.val[pt++]  = (time.year % 100) & 0x7f;
    }

    //???
    if(g_MOD_DATAMANAGE_60870.type_mx == 0)
    {
        len_data = 2;
        type_mx  = ASDU_TYPE_60870_MEASUER_NORM_VAL;
    }
    else
    {
        len_data = 4;
        type_mx  = ASDU_TYPE_60870_MEASUER_FLOAT_VAL;
    }
    asdu.val[pt++]  = event->num_fault;
    asdu.val[pt++]  = type_mx;
    for(i=0; i<event->num_fault; i++)
    {
        val = event->array_fault[i].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;
        for(j=0; j<len_data; j++)
        {
            asdu.val[pt++] = event->array_fault[i].val.uc[j];
        }
    }
    asdu.len = pt + 2;
    asdu.priority  = priority;
    return asdu;
}


OBJ_ASDU_60870 makeAsdu70_60870(UINT32 common_addr,STR_ASDU_60870 *str,UINT8 coi)
{
    OBJ_ASDU_60870 asdu;
    int pt,len;
    UINT32 val;

    asdu.type      = ASDU_TYPE_60870_INIT_FINISHED;
    asdu.vsq       = 0x01;
    pt  = str->pt_cot;
    len = str->len_cot;
    val = ASDU_COT_60870_M_INIT;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    pt  = str->pt_msg;
    len = str->len_msg_addr;
    val = 0;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt += len;

    asdu.val[pt++] = coi;

    asdu.len = pt + 2;
    asdu.priority  = APDU_PRIORITY_INIT_FINISHED;
    //TRACE_DEBUG("ASDU 1   obj_num = %d len = %d\n",num,asdu.len);
    return asdu;
}


OBJ_ASDU_60870 makeAsdu202_60870(int max_num,int *fact_num,UINT32 cot,UINT32 common_addr,INT32 grp,OBJ_SG *array_sg,STR_ASDU_60870 *str)
{
    OBJ_ASDU_60870 asdu;
    int i=0,k,len=3,data_len=0,pt,pt_continue;
    UINT32 val;
    VAL_8B v8;
    VALUE* pt_val;

    asdu.type      = ASDU_TYPE_60870_READ_SET;

    pt  = str->pt_cot;
    len = str->len_cot;
    val = cot;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
    pt  = str->pt_com_addr;
    len = str->len_com_addr;
    val = common_addr;
    pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

    pt  = str->pt_msg;
    len = str->len_msg_addr;
    asdu.val[pt++]    = grp & 0xff;
    asdu.val[pt++]    = (grp >> 8) & 0xff;
    pt_continue = pt;
    asdu.val[pt++]    = 1;

    pt_val = getDeviceSettingValue(array_sg[i].info.grp,grp,array_sg[i].info.inf);
    data_len = calVarLen(array_sg[i].dt,pt_val->value.s_value,0);

    while((pt + data_len + len + 2) < 247)
    {
        val = array_sg[i].gin;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt += len;

        asdu.val[pt++] = getDT60870ByDTDev(array_sg[i].dt);
        asdu.val[pt++] = data_len;

        if(array_sg[i].dt == DT_STRING)
        {
            for(k=0; k<data_len; k++)
            {
                asdu.val[pt++] = pt_val->value.s_value[k];//array_sg[i].val.;//array_sg[i].val[k];
            }
        }
        else
        {
            v8 = getVALUE(array_sg[i].dt,pt_val);
            for(k=0; k<data_len; k++)
            {
                asdu.val[pt++] = v8.uc[k];//array_sg[i].val.;//array_sg[i].val[k];
            }
        }
        //array_sg[i].val = *pt_val;
        TRACE_DEBUG("60870 asdu 202: pt = %d, gin = %d, type = %d, len = %d, val = ",pt, array_sg[i].gin,array_sg[i].dt,data_len);
        showVALUE(array_sg[i].dt,pt_val);
        TRACE_DEBUG(".\n");
        i++;
        if(i >= max_num)
        {
            asdu.val[pt_continue] = 0; // ?????
            break;
        }
        //TRACE_DEBUG("sg %d val = %s, old len = %d\t",i,array_sg[i].val,(VAR_HDR(array_sg[i].val))->len);
        pt_val = getDeviceSettingValue(array_sg[i].info.grp,grp,array_sg[i].info.inf);
        data_len = calVarLen(array_sg[i].dt,pt_val->value.s_value,0);;//calVarLen(array_sg[i].dt,array_sg[i].val,(VAR_HDR(array_sg[i].val))->len);
        //TRACE_DEBUG("new len = %d\n",data_len);
    }

    asdu.vsq       = i;
    *fact_num      = i;

    asdu.len       = pt + 2;
    asdu.priority  = APDU_PRIORITY_SG_PROC;

    return asdu;
}


void pushStApduToSendQueue_CALL_ALL_60870(APP_60870 *dapp, QUEUE_ASDU_60870 *queue_asdu_send,UINT8 priority,INT8 qoi,UINT16 addr_dev,STR_ASDU_60870 *str)
{
    int frame_num,obj_num,mod_val,i,j,k,max_num = MAX_NUM_ST_ASDU1_SQ,num,cnt;
    OBJ_ASDU_60870 asdu;
    OBJ_DATA *start_data,*obj_st;
    int last_gin;
    Uint8 sqIsContinue;

    num = g_MOD_DATAMANAGE_60870.num_obj_st;   
//    frame_num = num / max_num;
//    mod_val   = num % max_num;
//    if(mod_val != 0)
//    {
//        frame_num ++;
//    }

    if(g_MOD_DATAMANAGE_60870.IOA_continue == 1)
    {
        sqIsContinue = 0x80;
    }
    else
    {
        sqIsContinue = 0x00;
    }

    if(qoi == ASDU100_QOI_60870_INTROGEN)
    {
        TRACE_DEBUG("st num = %d\n",num);
        obj_st = g_MOD_DATAMANAGE_60870.obj_st;

        cnt = 0;
        start_data = obj_st;
        last_gin = -2;
        for(i=0; i<num; i++)
        {
            TRACE_DEBUG("dt: %d", obj_st[i].dt);
            if(obj_st[i].dt == DT_UINT8)
            {
                if(obj_st[i].gin - last_gin != 1)   
                {
                    if(cnt > 0)
                    {
                        frame_num = cnt / max_num;
                        mod_val   = cnt % max_num;
                        if(mod_val != 0)
                        {
                            frame_num ++;
                        }
                        for(j=0; j<frame_num; j++)
                        {
                            if((j == frame_num-1) && (mod_val != 0))
                            {
                                obj_num = mod_val;
                            }
                            else
                            {
                                obj_num = max_num;
                            }
                            k = max_num * j;
                            // asdu = makeAsdu3_60870((0x80|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                            TRACE_DEBUG("obj_num: %d", obj_num);
                            asdu = makeAsdu3_60870(dapp,(sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                            pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                        }
                    }
                    start_data = &(g_MOD_DATAMANAGE_60870.obj_st[i]);
                    cnt = 1;
                }
                else
                {
                    cnt ++;
                }
                last_gin = obj_st[i].gin;
            }
        }
        if(cnt > 0) 
        {
            frame_num = cnt / max_num;
            mod_val   = cnt % max_num;
            if(mod_val != 0)
            {
                frame_num ++;
            }
            for(j=0; j<frame_num; j++)
            {
                if((j == frame_num-1) && (mod_val != 0))
                {
                    obj_num = mod_val;
                }
                else
                {
                    obj_num = max_num;
                }
                k = max_num * j;
                // asdu = makeAsdu3_60870((0x80|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                TRACE_DEBUG("obj_num: %d", obj_num);
                asdu = makeAsdu3_60870(dapp,(sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
            }
        }

        cnt = 0;
        start_data = obj_st;
        last_gin = -2;

        for(i=0; i<num; i++)
        {
            TRACE_DEBUG("obj_st[i].gin = %d  obj_st[i].dt = %d", obj_st[i].gin, obj_st[i].dt);

            if(obj_st[i].dt == DT_BOOL)
            {
                if(obj_st[i].gin - last_gin != 1)
                {
                    //TRACE_DEBUG("last_gin = %x, curr_gin = %x\n",last_gin,obj_st[i].gin);
                    if(cnt > 0)
                    {
                        frame_num = cnt / max_num;
                        mod_val   = cnt % max_num;
                        if(mod_val != 0)
                        {
                            frame_num ++;
                        }
                        //TRACE_DEBUG("TI=100 frame_num = %d, mod_val = %d, cnt = %d, max_num = %d\n",frame_num,mod_val,cnt,max_num);
                        for(j=0; j<frame_num; j++)
                        {
                            if((j == frame_num-1) && (mod_val != 0))
                            {
                                obj_num = mod_val;
                            }
                            else
                            {
                                obj_num = max_num;
                            }
                            k = max_num * j;
                            asdu = makeAsdu1_60870(dapp, (sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                            //TRACE_DEBUG("ASDU 100 ST frame %d len = %d\n",j,asdu.len);
                            pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                        }
                    }
                    start_data = &(g_MOD_DATAMANAGE_60870.obj_st[i]);
                    cnt = 1;
                }
                else
                {
                    cnt ++;    
                    //TRACE_DEBUG("st saddr %d, cnt = %d\n",obj_st[i].gin,cnt);
                }
                last_gin = obj_st[i].gin;
            }
        }
        if(cnt > 0)
        {
            //TRACE_DEBUG("final cnt = %d",cnt);
            frame_num = cnt / max_num;
            mod_val   = cnt % max_num;
            if(mod_val != 0)
            {
                frame_num ++;
            }
            //TRACE_DEBUG("TI=100 frame_num = %d, mod_val = %d, cnt = %d, max_num = %d\n",frame_num,mod_val,cnt,max_num);
            for(j=0; j<frame_num; j++)
            {
                if((j == frame_num-1) && (mod_val != 0))
                {
                    obj_num = mod_val;
                }
                else
                {
                    obj_num = max_num;
                }
                k = max_num * j;
                asdu = makeAsdu1_60870(dapp, (sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                //TRACE_DEBUG("ASDU 100 ST frame %d len = %d\n",j,asdu.len);
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
            }
        }
    }
}


void pushMxApduToSendQueue_CALL_ALL_60870(APP_60870 *dapp, QUEUE_ASDU_60870 *queue_asdu_send,UINT8 priority,INT8 qoi,UINT16 addr_dev,STR_ASDU_60870 *str)
{
    int frame_num,obj_num,mod_val,i,j,k,max_num, type_mx = g_MOD_DATAMANAGE_60870.type_mx;
    OBJ_ASDU_60870 asdu;
    int last_gin,cnt,num;
    OBJ_DATA *start_data,*obj_mx;

    // if(type_mx == 0)     
    // {
    //     max_num = MAX_NUM_MX_ASDU9_SQ;
    // }
    // else
    // {
    //     max_num = MAX_NUM_MX_ASDU13_SQ;
    // }

//    frame_num = g_MOD_DATAMANAGE_60870.num_obj_mx / max_num;
//    mod_val   = g_MOD_DATAMANAGE_60870.num_obj_mx % max_num;
//
//    if(mod_val != 0)
//    {
//        frame_num ++;
//    }

    if(qoi == ASDU100_QOI_60870_INTROGEN)
    {
        num = g_MOD_DATAMANAGE_60870.num_obj_mx;
        TRACE_DEBUG("mx num = %d\n",num);
        last_gin = -2;
        obj_mx = g_MOD_DATAMANAGE_60870.obj_mx;
        // TRACE_DEBUG("mx %01d dt = %d\n",obj_mx[0].dt);

        cnt = 0;
        start_data = obj_mx;
        Uint8 sqIsContinue;

        if((type_mx == 0) && (g_MOD_DATAMANAGE_60870.IOA_continue == 1))
        {
            max_num = MAX_NUM_MX_ASDU9_SQ;
            sqIsContinue = 0x80;
        }
        else if((type_mx == 0) && (g_MOD_DATAMANAGE_60870.IOA_continue == 0))
        {
            max_num = MAX_NUM_MX_ASDU9_NO_SQ;
            sqIsContinue = 0x00;
        }
        else if((type_mx == 1) && (g_MOD_DATAMANAGE_60870.IOA_continue == 1))
        {
            max_num = MAX_NUM_MX_ASDU13_SQ;
            sqIsContinue = 0x80;
        }
        else
        {
            max_num = MAX_NUM_MX_ASDU13_NO_SQ;
            sqIsContinue = 0x00;
        }

        TRACE_DEBUG("max_num: %d sqIsContinue: 0x%x", max_num, sqIsContinue);

        for(i=0; i<num; i++)
        {
            // TRACE_DEBUG("obj_mx[i].gin = %d ", obj_mx[i].gin);

            if(obj_mx[i].gin - last_gin != 1)
            {
                TRACE_DEBUG("last_gin = %x, curr_gin = %x\n",last_gin,obj_mx[i].gin);
                if(cnt > 0)
                {
                    frame_num = cnt / max_num;
                    mod_val   = cnt % max_num;
                    if(mod_val != 0)
                    {
                        frame_num ++;
                    }
                    TRACE_DEBUG("TI=100 frame_num = %d, mod_val = %d, cnt = %d, max_num = %d\n",frame_num,mod_val,cnt,max_num);
                    for(j=0; j<frame_num; j++)
                    {
                        if((j == frame_num-1) && (mod_val != 0))
                        {
                            obj_num = mod_val;
                        }
                        else
                        {
                            obj_num = max_num;
                        }
                        k = max_num * j;
                        if(type_mx == 0)
                        {
                            asdu = makeAsdu9_60870((sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                        }
                        else
                        {
                            asdu = makeAsdu13_60870(dapp, (sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                        }
                        //TRACE_DEBUG("ASDU 100 MX frame %d len = %d\n",j,asdu.len);
                        pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                    }
                }
                start_data = &(g_MOD_DATAMANAGE_60870.obj_mx[i]);
                cnt = 1;
            }
            else
            {
                cnt ++;
            }
            last_gin = obj_mx[i].gin;
        }
        if(cnt > 0)
        {
            frame_num = cnt / max_num;
            mod_val   = cnt % max_num;
            if(mod_val != 0)
            {
                frame_num ++;
            }
            TRACE_DEBUG("frame_num: %d  mod_val: %d", frame_num, mod_val);
            for(j=0; j<frame_num; j++)
            {
                if((j == frame_num-1) && (mod_val != 0))
                {
                    obj_num = mod_val;
                }
                else
                {
                    obj_num = max_num;
                }
                k = max_num * j;
                if(type_mx == 0)
                {
                    asdu = makeAsdu9_60870((sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                }
                else
                {
                    asdu = makeAsdu13_60870(dapp, (sqIsContinue|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(start_data[k]));
                }
                //TRACE_DEBUG("ASDU 100 MX frame %d len = %d\n",j,asdu.len);
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
            }
        }

//
//        for(i=0; i<frame_num; i++)
//        {
//            if((i == frame_num-1) && (mod_val != 0))
//            {
//                obj_num = mod_val;
//            }
//            else
//            {
//                obj_num = max_num;
//            }
//            k = max_num * i;
//            //TRACE_DEBUG("ASDU 100 MX frame %d obj_num = %d\n",i,obj_num);
//            if(type_mx == 0)
//            {
//                asdu = makeAsdu9_60870((0x80|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(g_MOD_DATAMANAGE_60870.obj_mx[k]));
//            }
//            else
//            {
//                asdu = makeAsdu13_60870((0x80|obj_num),ASDU_COT_60870_M_INTROGEN,addr_dev,str,priority,&(g_MOD_DATAMANAGE_60870.obj_mx[k]));
//            }
//            //TRACE_DEBUG("ASDU 100 MX frame %d len = %d\n",i,asdu.len);
//            pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
//            //TRACE_DEBUG("ASDU 100 MX frame %d len = %d\n",i,asdu.len);
//        }
    }
}
//?????????????
void pushEnerApduToSendQueue_CALL_ALL_60870(QUEUE_ASDU_60870 *queue_asdu_send,UINT8 priority,INT8 qoi,UINT16 addr_dev,STR_ASDU_60870 *str)
{
    int frame_num,obj_num,mod_val,i,j,k,max_num;
    OBJ_ASDU_60870 asdu;
    int last_gin,cnt,num;
    OBJ_DATA *start_data,*obj_ener;

    max_num   = MAX_NUM_ENER_ASDU206_SQ;

    TRACE_DEBUG("ASDU101 QOI = %d\n",qoi);
    if(qoi == ASDU101_QCC_60870_RQT_GEN)
    {
        num = g_MOD_DATAMANAGE_60870.num_obj_ener;
        last_gin = -2;
        obj_ener = g_MOD_DATAMANAGE_60870.obj_ener;
        cnt = 0;
        start_data = obj_ener;

        for(i=0; i<num; i++)
        {
            if(obj_ener[i].gin - last_gin != 1)
            {
                //TRACE_DEBUG("last_gin = %x, curr_gin = %x\n",last_gin,obj_ener[i].gin);
                if(cnt > 0)
                {
                    frame_num = cnt / max_num;
                    mod_val   = cnt % max_num;
                    if(mod_val != 0)
                    {
                        frame_num ++;
                    }
                    //TRACE_DEBUG("TI=100 frame_num = %d, mod_val = %d, cnt = %d, max_num = %d\n",frame_num,mod_val,cnt,max_num);
                    for(j=0; j<frame_num; j++)
                    {
                        if((j == frame_num-1) && (mod_val != 0))
                        {
                            obj_num = mod_val;
                        }
                        else
                        {
                            obj_num = max_num;
                        }
                        k = max_num * j;
                        TRACE_DEBUG("ASDU 101 ENER frame %d obj_num = %d\n",i,obj_num);
                        asdu = makeAsdu206_60870((0x80|obj_num),ASDU_COT_60870_M_REQCOGEN,addr_dev,str,priority,&(start_data[k]));
                        TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                        pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                        TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                        pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                    }
                }
                start_data = &(g_MOD_DATAMANAGE_60870.obj_ener[i]);
                cnt = 1;
            }
            else
            {
                cnt ++;
            }
            last_gin = obj_ener[i].gin;
        }
        if(cnt > 0)
        {
            frame_num = cnt / max_num;
            mod_val   = cnt % max_num;
            if(mod_val != 0)
            {
                frame_num ++;
            }
            for(j=0; j<frame_num; j++)
            {
                if((j == frame_num-1) && (mod_val != 0))
                {
                    obj_num = mod_val;
                }
                else
                {
                    obj_num = max_num;
                }
                k = max_num * j;
                TRACE_DEBUG("ASDU 101 ENER frame %d obj_num = %d\n",i,obj_num);
                asdu = makeAsdu206_60870((0x80|obj_num),ASDU_COT_60870_M_REQCOGEN,addr_dev,str,priority,&(start_data[k]));
                TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
            }
        }
    }

//    frame_num = g_MOD_DATAMANAGE_60870.num_obj_ener / max_num;
//    mod_val   = g_MOD_DATAMANAGE_60870.num_obj_ener % max_num;
//
//    if(mod_val != 0)
//    {
//        frame_num ++;
//    }
//    TRACE_DEBUG("ASDU101 QOI = %d\n",qoi);
//    if(qoi == ASDU101_QCC_60870_RQT_GEN)
//    {
//        for(i=0; i<frame_num; i++)
//        {
//            if((i == frame_num-1) && (mod_val != 0))
//            {
//                obj_num = mod_val;
//            }
//            else
//            {
//                obj_num = max_num;
//            }
//            k = max_num * i;
//            TRACE_DEBUG("ASDU 101 ENER frame %d obj_num = %d\n",i,obj_num);
//            asdu = makeAsdu206_60870((0x80|obj_num),ASDU_COT_60870_M_REQCOGEN,addr_dev,str,priority,&(g_MOD_DATAMANAGE_60870.obj_ener[k]));
//            TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
//            pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
//            TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
//        }
//    }
}
void pushEnerWSApduToSendQueue_CALL_ALL_60870(QUEUE_ASDU_60870 *queue_asdu_send,UINT8 priority,INT8 qoi,UINT16 addr_dev,STR_ASDU_60870 *str)
{
    int frame_num,obj_num,mod_val,i,j,k,max_num;
    OBJ_ASDU_60870 asdu;
    int last_gin,cnt,num;
    OBJ_DATA *start_data,*obj_ener;

    max_num   = MAX_NUM_ENER_ASDU207_SQ;

    TRACE_DEBUG("ASDU101 QOI = %d\n",qoi);
    if(qoi == ASDU101_QCC_60870_RQT_GEN)
    {
        num = g_MOD_DATAMANAGE_60870.num_obj_ener;
        last_gin = -2;
        obj_ener = g_MOD_DATAMANAGE_60870.obj_ener;
        cnt = 0;
        start_data = obj_ener;

        for(i=0; i<num; i++)
        {
            if(obj_ener[i].gin - last_gin != 1)
            {
                //TRACE_DEBUG("last_gin = %x, curr_gin = %x\n",last_gin,obj_ener[i].gin);
                if(cnt > 0)
                {
                    frame_num = cnt / max_num;
                    mod_val   = cnt % max_num;
                    if(mod_val != 0)
                    {
                        frame_num ++;
                    }
                    //TRACE_DEBUG("TI=100 frame_num = %d, mod_val = %d, cnt = %d, max_num = %d\n",frame_num,mod_val,cnt,max_num);
                    for(j=0; j<frame_num; j++)
                    {
                        if((j == frame_num-1) && (mod_val != 0))
                        {
                            obj_num = mod_val;
                        }
                        else
                        {
                            obj_num = max_num;
                        }
                        k = max_num * j;
                        TRACE_DEBUG("ASDU 101 ENER frame %d obj_num = %d\n",i,obj_num);
                        asdu = makeAsdu207_60870((0x80|obj_num),ASDU_COT_60870_M_REQCOGEN,addr_dev,str,priority,&(start_data[k]));
                        TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                        pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                        TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                    }
                }
                start_data = &(g_MOD_DATAMANAGE_60870.obj_ener[i]);
                cnt = 1;
            }
            else
            {
                cnt ++;
            }
            last_gin = obj_ener[i].gin;
        }
        if(cnt > 0)
        {
            frame_num = cnt / max_num;
            mod_val   = cnt % max_num;
            if(mod_val != 0)
            {
                frame_num ++;
            }
            for(j=0; j<frame_num; j++)
            {
                if((j == frame_num-1) && (mod_val != 0))
                {
                    obj_num = mod_val;
                }
                else
                {
                    obj_num = max_num;
                }
                k = max_num * j;
                TRACE_DEBUG("ASDU 101 ENER frame %d obj_num = %d\n",i,obj_num);
                asdu = makeAsdu207_60870((0x80|obj_num),ASDU_COT_60870_M_REQCOGEN,addr_dev,str,priority,&(start_data[k]));
                TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
            }
        }
    }

//    frame_num = g_MOD_DATAMANAGE_60870.num_obj_ener / max_num;
//    mod_val   = g_MOD_DATAMANAGE_60870.num_obj_ener % max_num;
//
//    if(mod_val != 0)
//    {
//        frame_num ++;
//    }
//    TRACE_DEBUG("ASDU101 QOI = %d\n",qoi);
//    if(qoi == ASDU101_QCC_60870_RQT_GEN)
//    {
//        for(i=0; i<frame_num; i++)
//        {
//            if((i == frame_num-1) && (mod_val != 0))
//            {
//                obj_num = mod_val;
//            }
//            else
//            {
//                obj_num = max_num;
//            }
//            k = max_num * i;
//            TRACE_DEBUG("ASDU 101 ENER frame %d obj_num = %d\n",i,obj_num);
//            asdu = makeAsdu207_60870((0x80|obj_num),ASDU_COT_60870_M_REQCOGEN,addr_dev,str,priority,&(g_MOD_DATAMANAGE_60870.obj_ener[k]));
//            TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
//            pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
//            TRACE_DEBUG("ASDU 101 ENER frame %d len = %d\n",i,asdu.len);
//        }
//    }
}


/**
 * @brief  
 */
void procAsdu48_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    DESCRIPTION *p_desc;//getDeviceSettingDesc(int grp,int section, int no);
    int pt,len,section,idx;
    UINT32 cot,addr;
    FLOAT32 val_f,val_fact;
    VAL_8B val;
    OBJ_SG *pt_sg;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
        UINT16 sg_idx = addr - dp->start_addr_sg;
        if((sg_idx < 0) || (sg_idx > dp->sg_refer_table->num))  /*???????????????*/
        {
            TRACE_DEBUG("msg addr error");
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR),asdu_recv,queue_asdu_send);
            return;
        }
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);   /*??????*/

        pt += len;
        val.uc[0] = asdu_recv->val[pt++];   /*???*/
        val.uc[1] = asdu_recv->val[pt++];
        val_f = (val.s[0] * 1.0) /32767.0;
        if(addr >= dp->start_addr_sg)
        {
            section = (INT32)(dp->obj_section.val.value.f_value);

            idx = getIdxFromSgArray(addr,dp->obj_sg,dp->num_obj_sg);
            pt_sg = &(dp->obj_sg[idx]);

            p_desc = getDeviceSettingDesc(pt_sg->info.grp,section,pt_sg->info.inf);
            val.f = (p_desc->config.d_float.max - p_desc->config.d_float.min) / 2.0 * (val_f + 1.0) + p_desc->config.d_float.min;
            pt_sg->val = setVALUE(pt_sg->dt,&val);

            /*?????*/
            setDeviceSettingValue(pt_sg->info.grp,section,pt_sg->info.inf,&(pt_sg->val));
            saveSettingValue(1);
            TRACE_DEBUG("set SG %04x val = %f\n",addr,val.f);
        }
        else if(addr >= dp->start_addr_ener) 
        {
            TRACE_DEBUG("set ENER %04x val = %f, no deal.\n",addr,val.f);
        }
        else if(addr >= dp->start_addr_co) 
        {
            TRACE_DEBUG("set CO %04x val = %f, no deal.\n",addr,val.f);
        }
        else if(addr >= dp->start_addr_mx) 
        {
            idx = getIdxFromDataArray(addr,dp->obj_mx,dp->num_obj_mx);

            p_desc = dp->obj_mx[idx].desc;
            val_fact = (p_desc->config.d_float.max - p_desc->config.d_float.min) / 2.0 * (val_f + 1.0) + p_desc->config.d_float.min;

            dp->obj_mx[idx].val.f = val_fact;
            TRACE_DEBUG("set MX %04x val = %f\n",addr,val.f);
        }
        else
        {
            TRACE_DEBUG("set ST %04x val = %f, no deal.\n",addr,val.f);
        }

        //pushEnerApduToSendQueue_CALL_ALL_60870(queue_asdu_send,asdu_recv->priority,qoi,addr_dev,str);
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,asdu_recv,queue_asdu_send);
        break;
    case ASDU_COT_60870_C_STOP_ACT:
        responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        break;
    }
}

//??? ?????? ???????
//void procAsdu50_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
//{
//    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
//    int pt,len,section,idx;
//    UINT32 cot,addr;
//    VAL_8B val;
//    OBJ_SG *pt_sg;

//    if((asdu_recv->vsq & 0x7f) != 0x01)
//    {
//        return;
//    }

//    pt  = str->pt_cot;
//    len = str->len_cot;
//    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

//    switch(cot)
//    {
//    case ASDU_COT_60870_C_ACT:
//        //???????
//        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
//        //???????????
//        pt  = str->pt_msg;
//        len = str->len_msg_addr;
//        addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
//        pt += len;
//        val.uc[0] = asdu_recv->val[pt++];
//        val.uc[1] = asdu_recv->val[pt++];
//        val.uc[2] = asdu_recv->val[pt++];
//        val.uc[3] = asdu_recv->val[pt++];
//        if(addr >= dp->start_addr_sg) //?????
//        {
//            idx = getIdxFromSgArray(addr,dp->obj_sg,dp->num_obj_sg);
//            pt_sg = &(dp->obj_sg[idx]);
//            pt_sg->val = setVALUE(pt_sg->dt,&val);
//            //?????
//            section = (INT32)(dp->obj_section.val.value.f_value);
//            setDeviceSettingValue(pt_sg->info.grp,section,pt_sg->info.inf,&(pt_sg->val));
//            saveSettingValue(1);
//            TRACE_DEBUG("set SG %04x val = %f\n",addr,val.f);
//        }
//        else if(addr >= dp->start_addr_ener) //????? ??????
//        {
//            TRACE_DEBUG("set ENER %04x val = %f, no deal.\n",addr,val.f);
//        }
//        else if(addr >= dp->start_addr_co) //????? ??????
//        {
//            TRACE_DEBUG("set CO %04x val = %f, no deal.\n",addr,val.f);
//        }
//        else if(addr >= dp->start_addr_mx) //?????
//        {
//            idx = getIdxFromDataArray(addr,dp->obj_mx,dp->num_obj_mx);
//            dp->obj_mx[idx].val.f = val.f;
//            TRACE_DEBUG("set MX %04x val = %f\n",addr,val.f);
//        }
//        else//????? ??????
//        {
//            TRACE_DEBUG("set ST %04x val = %f, no deal.\n",addr,val.f);
//        }

//        //pushEnerApduToSendQueue_CALL_ALL_60870(queue_asdu_send,asdu_recv->priority,qoi,addr_dev,str);
//        //??????
//        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,asdu_recv,queue_asdu_send);
//        break;
//    case ASDU_COT_60870_C_STOP_ACT:
//        //???????
//        responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
//        break;
//    }
//}


void procAsdu50_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    #if 0
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    int pt,len;
    UINT32 cot,addr;
    VAL_8B val;
    INT32 i;
    char sel;
    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        pt  = str->pt_msg;
        len = str->len_msg_addr;
        addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
        pt += len;
        val.uc[0] = asdu_recv->val[pt++];
        val.uc[1] = asdu_recv->val[pt++];
        val.uc[2] = asdu_recv->val[pt++];
        val.uc[3] = asdu_recv->val[pt++];
        TRACE_DEBUG("addr =%d , dp->start_addr_yt=%d\n ",addr,  dp->start_addr_yt);

        sel = (asdu_recv->val[pt] >> 7) & 0x01;
        if(sel == 0)
        {
            if(addr >= dp->start_addr_yt)
            {
                for(i=0; i<MAX_NUM_YS; i++)
                {
                    if(addr==(dp->start_addr_yt+i))
                    {

                        dp->common_yt[i]= val.f;
                        dp->common_yt_cnt[i]++;

                        writeOutVarVal(& dp->common_yt[i] );
                        writeOutVarVal(&dp->common_yt_cnt[i] );


                        TRACE_DEBUG("set MX %04x val = %f  \n",addr,val.f);

                    }
                }
            }



            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,asdu_recv,queue_asdu_send);
        }
        break;
    case ASDU_COT_60870_C_STOP_ACT:
        responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        break;
    }
    #endif

    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    int pt,len;
    UINT32 cot,addr,sg_idx,idx,section;
    VAL_8B val;
    INT32 i;
    char sel;
    OBJ_SG *pt_sg;
    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    switch (cot)
    {
    case ASDU_COT_60870_C_ACT:
        {
            pt = str->pt_msg;
            len = str->len_msg_addr;
            addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]), len);

            sg_idx = addr - dp->start_addr_sg;
            if((sg_idx < 0) || (sg_idx > dp->sg_refer_table->num))
            {
                TRACE_DEBUG("msg addr error");
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR),asdu_recv,queue_asdu_send);
                return;
            }

            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);

            dp->obj_section.info = *getSettingInfoByName("B01.MACRO_SECTION");
            dp->obj_section.val = *getDeviceSettingValue(dp->obj_section.info.grp,dp->obj_section.info.section,dp->obj_section.info.inf);

            pt += len;
            val.uc[0] = asdu_recv->val[pt++];
            val.uc[1] = asdu_recv->val[pt++];
            val.uc[2] = asdu_recv->val[pt++];
            val.uc[3] = asdu_recv->val[pt++];
            TRACE_DEBUG("addr =%d , dp->start_addr_sg=%d\n ",addr,  dp->start_addr_sg);

            sel = (asdu_recv->val[pt] >> 7) & 0x01;  //sel=1 ???
            TRACE_DEBUG("sel=%d\n ", sel);

            if(sel == 0)
            {
                //??????
                if(addr >= dp->start_addr_sg) //?????
                {
                    idx = getIdxFromSgArray(addr-dp->start_addr_sg,dp->obj_sg,dp->num_obj_sg);
                    TRACE_DEBUG("addr =%d ,dp->num_obj_sg=%d, idx=%d\n ",addr, dp->num_obj_sg,idx);

                    pt_sg = &(dp->obj_sg[idx]);
                    pt_sg->val = setVALUE(pt_sg->dt,&val);
                    section = (int32)(dp->obj_section.val.value.f_value);
                    setDeviceSettingValue(pt_sg->info.grp,section,pt_sg->info.inf,&(pt_sg->val));
                    saveSettingValue(1);
                    TRACE_DEBUG("set SG %04x val = %f\n",addr,val.f);
                    responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,asdu_recv,queue_asdu_send);
                    return;
                }
            }
        }
        break;
    
    default:
        break;
    }
}

/**
 * @brief   检查asdu公共地址是否有效
 */
static UINT8 CS101_ASDU_commodAddressIsValid(APP_60870 *dapp, UINT16 addr_device, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send, STR_ASDU_60870 *str)
{
    UINT16 len = str->len_com_addr;
    UINT16 pt = str->pt_com_addr;
    UINT16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]), len);

    
    TRACE_DEBUG("caa: %d", caa);
    if(addr_device != caa)
    {
        if((caa == 0xffff) || (caa == 0xff) || (caa == 0xff00))      /*如果消息时广播地址，用本地公共地址响应*/
        {
            asdu_recv->val[pt] = addr_device & 0xff;
            asdu_recv->val[pt + 1] = (addr_device / 256 )&0xff;
        }
        // if((asdu_recv->type == ASDU_TYPE_60870_TEST) || (asdu_recv->type == ASDU_TYPE_60870_CMD_SP))
        // {
            asdu_recv->priority = APDU_PRIORITY_LINK;


            if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
            {
                //使用安全扩展主动模式响应
                Uint8 pt_caa = str->pt_com_addr;
                Uint16 len_caa = str->len_com_addr;
                Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR), caa, asdu_recv);
            }
            else
            {
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR), asdu_recv, queue_asdu_send);
            }
            return 0;
        // }
    }
    return 1;
}

/**
 * @brief   检查asdu信息体地址是否有效
 */
static UINT8 CS101_ASDU_infomationAddressIsValid(APP_60870 *dapp, UINT16 addr, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send, STR_ASDU_60870 *str)
{
    UINT16 len = str->len_msg_addr;
    UINT16 pt = str->pt_msg;
    UINT16 infomationAddr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]), len);
    TRACE_DEBUG("infomationAddr: %d", infomationAddr);
    if(infomationAddr != addr)
    {
        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
        {
            //使用安全扩展主动模式响应
            Uint8 pt_caa = str->pt_com_addr;
            Uint16 len_caa = str->len_com_addr;
            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR), caa, asdu_recv);
        }
        else
        {
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR), asdu_recv, queue_asdu_send);
        }

        return 0;
    }
    return 1;
}


/**
 * @brief   总召唤命令
 */
void procAsdu100_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,UINT8 *flag_init,INT32 addr_dev,STR_ASDU_60870 *str)
{
    int pt,len;
    UINT8 cot;
    UINT32 inf_addr;
    INT8 qoi;
    UINT8 origAddr = 0;

    if((asdu_recv->vsq & 0x7f) != 0x01)   
    {
        return;
    }
    //TRACE_DEBUG("flag_init = %x\n",*flag_init);
    if(*flag_init == 0x55)
    {
        asdu_recv->priority = APDU_PRIORITY_CALL_ALL_INIT;
        //*flag_init = 0xaa;
        TRACE_DEBUG("flag_init chg to %x\n",*flag_init);
    }
    else
    {
        asdu_recv->priority = APDU_PRIORITY_CALL_ALL;
    }

    // TRACE_DEBUG("pt_cot = %d pt_com_addr = %d pt_msg_addr = %d", str->pt_cot, str->pt_com_addr, str->pt_msg);
    // TRACE_DEBUG("pt_cot_len = %d pt_com_addr_len = %d pt_msg_addr_len = %d", str->len_cot, str->len_com_addr, str->len_msg_addr);

    // dapp->GI_deAction = 0;
    pt  = str->pt_cot;
    len = str->len_cot;
    if(len == 1)
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
    }
    else
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
        dapp->origin_addr = (getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) >> 8) & 0xff;
    }

    // cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);    

    pt = str->pt_msg;
    len = str->len_msg_addr;
    inf_addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);  
    if(inf_addr != 0)
    {
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR), asdu_recv,queue_asdu_send);
        return;
    }

    pt  = str->pt_msg + str->len_msg_addr;
    qoi = asdu_recv->val[pt];   
    TRACE_DEBUG("pt = %d qoi = %d\n",pt,qoi);
    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:          
        if(CS101_ASDU_commodAddressIsValid(dapp, dapp->addr_device, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow CAA"); break;
        }

        if(CS101_ASDU_infomationAddressIsValid(dapp, 0, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow infomation Addr"); break;
        }
        if(asdu_recv->priority == APDU_PRIORITY_CALL_ALL)
        /*构造总召唤响应*/
        {
            asdu_recv->priority = APDU_PRIORITY_CALL_ALL - 1;
            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);   
            asdu_recv->priority = APDU_PRIORITY_CALL_ALL;
        }
        else
        {
            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        }
        pushStApduToSendQueue_CALL_ALL_60870(dapp, queue_asdu_send,asdu_recv->priority,qoi,addr_dev,str);
        pushMxApduToSendQueue_CALL_ALL_60870(dapp, queue_asdu_send,asdu_recv->priority,qoi,addr_dev,str);
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,asdu_recv,queue_asdu_send);           
        break;
    case ASDU_COT_60870_C_STOP_ACT:        
        dapp->GI_revocation = 1;    /*总召唤撤销*/
        TRACE_DEBUG("GI revocation");
        responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        break;
    default:        
        TRACE_DEBUG("UNKNOW COT = %d",cot);
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}

/**
 * @brief   
 */
void procAsdu101_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,INT32 addr_dev,STR_ASDU_60870 *str)
{
    int pt,len;
    UINT32 cot;
    INT8 qoi;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }

    asdu_recv->priority = APDU_PRIORITY_CALL_ALL;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    pt  = str->pt_msg + str->len_msg_addr;
    qoi = asdu_recv->val[pt];

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        pushEnerApduToSendQueue_CALL_ALL_60870(queue_asdu_send,asdu_recv->priority,qoi,addr_dev,str);
        //pushEnerWSApduToSendQueue_CALL_ALL_60870(queue_asdu_send,asdu_recv->priority,qoi,addr_dev,str);
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,asdu_recv,queue_asdu_send);
        break;
    case ASDU_COT_60870_C_STOP_ACT:
        break;
    }
}


/**
 * @brief   时钟同步处理器
 */
void procAsdu103_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    OBJ_TIME time;
    int pt,len;
    UINT8 cot;
    UINT8 origAddr = 0; //源地址

    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    asdu_recv->priority = APDU_PRIORITY_TIME_SYNC;

    pt  = str->pt_cot;
    len = str->len_cot;
    if(len == 1)
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
    }
    else
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
        origAddr = (getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) >> 8) & 0xff;
    }
    TRACE_DEBUG("time sync >> [cot: %d]  [origAddr: %d]", cot, origAddr);

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:  

        if(CS101_ASDU_commodAddressIsValid(dapp, dapp->addr_device, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow CAA"); break;
        }

        if(CS101_ASDU_infomationAddressIsValid(dapp, 0, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow infomation Addr"); break;
        }

        /*获取时标*/
        len = str->len_msg_addr;
        pt = str->pt_msg + len;
        if(getObjTimeFrom60870(&time,(char *)&(asdu_recv->val[pt])) < 0)    /*时间格式检查*/
        {
            TRACE_DEBUG("60870 recv time err: IV=%x, %d-%d-%d %d:%d:%d:%d\n",
                   (asdu_recv->val[pt + 2] & 0x80),time.year,time.mon,time.day,time.hour,time.min,time.sec,time.ms);
            
            if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
            {
                //使用安全扩展主动模式响应
                Uint8 pt_caa = str->pt_com_addr;
                Uint16 len_caa = str->len_com_addr;
                Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
            }
            else
            {
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
            }
        }
        else
        {
            OBJ_TIME curTime;
            getSysTime(&curTime);
            TRACE_DEBUG("year: %d month: %d day: %d hour: %d min: %d msec: %d", curTime.year, 
                                                                                curTime.mon,
                                                                                curTime.day,
                                                                                curTime.min,
                                                                                curTime.sec,
                                                                                curTime.ms);

            curTime.ms -= 1;   
            UINT16 cp56ms = curTime.ms + curTime.sec * 1000;
            asdu_recv->val[pt + 0] = cp56ms & 0xff;
            asdu_recv->val[pt + 1] = (cp56ms >> 8) & 0xff;
            asdu_recv->val[pt + 2] =  curTime.min & 0x3f;
            if(dp->ucClockSyncExpired == 1)
            {
                TRACE_DEBUG("Timestamp Is Invalid");
                asdu_recv->val[pt + 2] |= 0x80;
            }
            asdu_recv->val[pt + 3] = curTime.hour & 0x1f;
            asdu_recv->val[pt + 4] = curTime.day & 0x1f;
            asdu_recv->val[pt + 5] = curTime.mon & 0x0f;
            asdu_recv->val[pt + 6] = ((curTime.year - 2000) & 0x7f);

            if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
            {
                //使用安全扩展主动模式响应
                Uint8 pt_caa = str->pt_com_addr;
                Uint16 len_caa = str->len_com_addr;
                Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_ACT_CONFIRM, caa, asdu_recv);
            }
            else
            {
                responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
            }

            if(*(g_MOD_DATAMANAGE_60870.extern_set_time_enable)&0x01)
            {
                setSysTime(&time);
                struct timeval tv;
                gettimeofday(&tv, NULL);

                g_MOD_DATAMANAGE_60870.set_time_count++;
                writeOutVarVal(&(g_MOD_DATAMANAGE_60870.set_time_count));
                dp->ucClockSyncFini = 1;                    
                dp->ucClockSyncExpired = 0;
                     
                local_sys_sec = tv.tv_sec;           
                dp->ulClockSyncTimestamp = tv.tv_sec;     
                TRACE_DEBUG("+++ ucClockSyncFini, ulClockSyncTimestamp = %d", dp->ulClockSyncTimestamp);
            }
        }
        break;
    // case ASDU_COT_60870_C_REQUEST:      
    //     getSysTime(&time);
    //     get60870timeFromObj(&time,(char *)&(asdu_recv->val[pt]));
    //     pushAsduToSendQueue_60870(asdu_recv,queue_asdu_send);
    //     break;
    default:      
        TRACE_DEBUG("UNKNOW COT = %d",cot);
        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
        {
            //使用安全扩展主动模式响应
            Uint8 pt_caa = str->pt_com_addr;
            Uint16 len_caa = str->len_com_addr;
            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
            SecurityEx_responseAsduSimple(dapp->security_ex,ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),caa, asdu_recv);
        }
        else
        {   
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        }
        
        break;
    }
}

/**
 * @brief  处理测试命令
 */
void procAsdu104_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    int pt,len;
    UINT32 cot;
    UINT8 origAddr = 0;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    asdu_recv->priority = APDU_PRIORITY_LINK;

    pt  = str->pt_cot;
    len = str->len_cot;
    if(len == 1)
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
    }
    else
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
        origAddr = (getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) >> 8) & 0xff;
    }
    // cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
    

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        if(CS101_ASDU_commodAddressIsValid(dapp, dapp->addr_device, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow CAA"); break;
        }

        if(CS101_ASDU_infomationAddressIsValid(dapp, 0, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow infomation Addr"); break;
        }
        
        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
        {
            //使用安全扩展主动模式响应
            Uint8 pt_caa = str->pt_com_addr;
            Uint16 len_caa = str->len_com_addr;
            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
            SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_ACT_CONFIRM, caa, asdu_recv);
        }
        else
        {
            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        }
        
        break;
    default:  
        TRACE_DEBUG("UNKNOW COT = %d",cot);
        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
        {
            //使用安全扩展主动模式响应
            Uint8 pt_caa = str->pt_com_addr;
            Uint16 len_caa = str->len_com_addr;
            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT), caa, asdu_recv);
        }
        else
        {
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        }
        break;
    }
}

/**
 * @brief   进程复位
 */
void procAsdu105_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    int pt,len;
    UINT32 cot;
    UINT8 origAddr;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    asdu_recv->priority = APDU_PRIORITY_RESET_PROG;

    pt  = str->pt_cot;  //??????????????????е?????
    len = str->len_cot; //????????
    // cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
    if(len == 1)
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
    }
    else
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
        origAddr = (getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) >> 8) & 0xff;
    }

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        if(CS101_ASDU_commodAddressIsValid(dapp, dapp->addr_device, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow CAA"); break;
        }

        if(CS101_ASDU_infomationAddressIsValid(dapp, 0, asdu_recv, queue_asdu_send, str) != 1)
        {
            TRACE_DEBUG("unknow infomation Addr"); break;
        }

        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        break;
    default:       
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}


/**
 * @brief  ASDU45处理器
 */
void procAsdu45_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_CTRL_60870 *ctrl,STR_ASDU_60870 *str)
{
    int start_addr,pt,len;
    UINT32 val,cot,origAddr;
    UINT8  sel,exe;
    MOD_DATAMANAGE_60870 *dp= &g_MOD_DATAMANAGE_60870;
    //OBJ_DATA obj_co_gs;
    //OBJ_TIME time_co;
    COMM2LOGIC comm2logic;
    Uint8 lastUpdateFlag = -1;
    time_t  startTime;

    asdu_recv->priority  = APDU_PRIORITY_REMOTE_CTRL;
    if((asdu_recv->vsq & 0x7f) != 0x01)     
    {
        return;
    }
    pt  = str->pt_cot;
    len = str->len_cot;
    if(len == 1)
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
    }
    else
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
        origAddr = (getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) >> 8) & 0xff;
    }

    getInVarVal((void *)dp->in_remote_ctrl);

    if((dp->onoff_ctrl == 0 && dp->obj_co[start_addr].type == 0) || *dp->in_remote_ctrl == 0)
    {
        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
        {
            //使用安全模式主动模式响应
            Uint8 pt_caa = str->pt_com_addr;
            Uint16 len_caa = str->len_com_addr;
            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),caa, asdu_recv);
        }
        else
        {
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
        }
        TRACE_DEBUG("hard bar is off.%d %d\n",dp->onoff_ctrl,*dp->in_remote_ctrl);
    }
    else
    {
        if((dp->obj_co[start_addr].type == 1))
        {
            TRACE_DEBUG("set signal reset");
            ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_SIGNAL_RESET;
        }
        switch(cot)
        {
        case ASDU_COT_60870_C_ACT:     
            /*檢查公共地址*/
            if(CS101_ASDU_commodAddressIsValid(dapp, dapp->addr_device, asdu_recv, queue_asdu_send, str) != 1)
            {
                TRACE_DEBUG("unknow CAA");
                break;
            }      

            pt  = str->pt_msg;
            len = str->len_msg_addr;
            val = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len); 
            
            pt += len;
            sel = (asdu_recv->val[pt] >> 7) & 0x01;     
            exe = asdu_recv->val[pt] & 0x01;            

            TRACE_EXCEPTION("Remote ctrl obj idx=%d, sel=%d, exe=%d, total_sta=%d\n",start_addr,sel,exe,ctrl->flag_remote_ctrl);//TRACE_DEBUG("Remote ctrl obj idx=%d, sel=%d, exe=%d, total_sta=%d, obj_sta=%d\n",start_addr,sel,exe,ctrl->flag_remote_ctrl,dp->obj_co[start_addr].q.ui);

            start_addr = val - dp->start_addr_co;       
            TRACE_EXCEPTION("Val = %d  startAddr = %d addr = %d num = %d", val, dp->start_addr_co, start_addr, dp->num_co_in_co_refer);

            if((start_addr < 0 || start_addr >= dp->co_refer_table->num))       
            {
                if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                {
                    //使用安全模式主动模式响应
                    Uint8 pt_caa = str->pt_com_addr;
                    Uint16 len_caa = str->len_com_addr;
                    Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                    SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR), caa, asdu_recv);
                }
                else
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR),asdu_recv,queue_asdu_send);
                }
                TRACE_DEBUG("Remote ctrl obj idx over rank. %08x %08x %d\n",val,dp->start_addr_co,start_addr);
                break;
            }
            
            switch(ctrl->flag_remote_ctrl)
            {
            case APDU_REMOTE_CTRL_NULL:         
                if((sel == 1) && ((exe == 0) || (exe == 1)))
                {
                    TRACE_DEBUG("dp->obj_co[start_addr].q.ui = %d", dp->obj_co[start_addr].q.ui);
                    switch(dp->obj_co[start_addr].q.ui)
                    {
                    default:
                    case APDU_REMOTE_CTRL_NULL:
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_SEL;
                        ctrl->idx_obj_co = start_addr;
                        ctrl->cnt_remote_ctrl = local_sys_sec;

                        dp->obj_co[start_addr].val.ui = exe;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_SEL;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        dp->ctrl_sel_behavior = exe;       
                        dp->ctrl_sel_tv = time(NULL);      

                        if(dp->obj_co[start_addr].type == 0)   
                        {
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            TRACE_DEBUG("comm2logic.link_addr: %d", comm2logic.link_addr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_SEL;

                            if(exe == APDU_SCO_OPEN)
                            {
                                comm2logic.cmd = 1;
                            }
                            else if(exe == APDU_SCO_CLOSE)
                            {
                                comm2logic.cmd = 2;
                            }
                            else
                            {
                                comm2logic.cmd = 3;
                            }
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            
                            TRACE_DEBUG("comm2logic >> console_id = %d comm_id = %d type = %d control_location = %d control_value = %d", 
                                        comm2logic.console_id,
                                        comm2logic.comm_id,
                                        comm2logic.type,
                                        comm2logic.control_location,
                                        comm2logic.control_value
                                        );

                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {
                        }
                        else if(dp->obj_co[start_addr].type == 2)
                        {
                            if(exe == APDU_SCO_OPEN)
                            {
                                dp->obj_co[start_addr].val_sg.value.f_value = 0;
                            }
                            else if(exe == APDU_SCO_CLOSE)
                            {
                                dp->obj_co[start_addr].val_sg.value.f_value = 1;
                            }
                            setDeviceSettingValue(dp->obj_co[start_addr].info.grp,dp->obj_co[start_addr].info.section,dp->obj_co[start_addr].info.inf,&(dp->obj_co[start_addr].val_sg));

                            dp->obj_co[start_addr].q_sg.ui |= QUAL_CHG;
                        }
                        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                        {
                            //使用安全模式主动模式响应
                            Uint8 pt_caa = str->pt_com_addr;
                            Uint16 len_caa = str->len_com_addr;
                            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                            SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_ACT_CONFIRM, caa, asdu_recv);
                        }
                        else{
                            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                        }
                        
                        //insertOneCoIntoHisTbl(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_SEL,exe);
                        //insertOneCoToFile_60870(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_SEL,exe);
                        TRACE_DEBUG("Remote ctrl obj select. idx = %d\n",start_addr);
                        break;
                    case APDU_REMOTE_CTRL_SEL:
                    case APDU_REMOTE_CTRL_EXE:
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_NULL;
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                        {
                            //使用安全模式主动模式响应
                            Uint8 pt_caa = str->pt_com_addr;
                            Uint16 len_caa = str->len_com_addr;
                            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
                        }
                        else
                        {
                            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                        }
                        TRACE_DEBUG("Remote ctrl obj busy. idx = %d, sta = %d\n",start_addr,dp->obj_co[start_addr].q.ui);
                        break;
                    }
                }
                else
                {
                    if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                    {
                        //使用安全模式主动模式响应
                        Uint8 pt_caa = str->pt_com_addr;
                        Uint16 len_caa = str->len_com_addr;
                        Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                        SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
                    }
                    else
                    {
                        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                    }
                    TRACE_DEBUG("Remote ctrl can not exe before sel.\n");
                }
                break;
            case APDU_REMOTE_CTRL_SEL:      
                TRACE_DEBUG("idx_obj_co: %d  start_addr: %d  sel: %d  ctrl_sel_behavior = %d ext = %d ctrl_timeout: %d", 
                    ctrl->idx_obj_co,
                    start_addr,
                    sel,
                    dp->ctrl_sel_behavior, 
                    exe,
                    dp->ctrl_timeout);

                TRACE_DEBUG("time diff = %d", time(NULL) - dp->ctrl_sel_tv);

                if((ctrl->idx_obj_co != start_addr)||(sel == 1) || (dp->ctrl_sel_behavior != exe) || ((time(NULL) - dp->ctrl_sel_tv) > dp->ctrl_timeout))
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[ctrl->idx_obj_co].q.ui = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[ctrl->idx_obj_co].t = g_OBJ_TIME;//time_co;
                    dp->obj_co[ctrl->idx_obj_co].val.ui = 0;

                    if((time(NULL) - dp->ctrl_sel_tv) > dp->ctrl_timeout)
                    {
                        TRACE_DEBUG("+++ remote control timeout");
                    }
                    if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                    {
                        //使用安全模式主动模式响应
                        Uint8 pt_caa = str->pt_com_addr;
                        Uint16 len_caa = str->len_com_addr;
                        Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                        SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
                    }
                    else
                    {
                        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                    }
//                    insertOneCoIntoHisTbl(&(dp->obj_co[ctrl->idx_obj_co]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //insertOneCoToFile_60870(&(dp->obj_co[ctrl->idx_obj_co]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //makeHisFile_CO_60870();
                    TRACE_DEBUG("Remote ctrl double sel or obj idx changed, so cancel.\n");
                }
                else
                {
                    TRACE_DEBUG("exe = %d", exe);
                    if(exe == APDU_SCO_OPEN)    
                    {
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].val.ui = exe;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        TRACE_DEBUG("YK Exec OPEN >>");

                        if(dp->obj_co[start_addr].type == 0)
                        {
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_EXE;
                            comm2logic.cmd = 1;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            
                            TRACE_DEBUG("comm2logic >> console_id = %d comm_id = %d type = %d control_location = %d control_value = %d", 
                                        comm2logic.console_id,
                                        comm2logic.comm_id,
                                        comm2logic.type,
                                        comm2logic.control_location,
                                        comm2logic.control_value
                                        );

                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {
                            dp->out_reset = 0;
                            writeOutVarVal(&(dp->out_reset));
                        }
                        else if(dp->obj_co[start_addr].type == 2) 
                        {
                            if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                            {
                                dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                            }
                            saveSettingValue(1);
                        }
                        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                        {
                            //使用安全模式主动模式响应
                            Uint8 pt_caa = str->pt_com_addr;
                            Uint16 len_caa = str->len_com_addr;
                            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                            SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_ACT_CONFIRM, caa, asdu_recv);
                        }
                        else
                        {
                            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                        }
                        TRACE_DEBUG("Remote ctrl OPEN. idx = %d\n",ctrl->idx_obj_co);
                    }
                    else if(exe == APDU_SCO_CLOSE)  
                    {
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].val.ui = exe;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        TRACE_DEBUG("YK Exec CLOSE >>");

                        if(dp->obj_co[start_addr].type == 0) 
                        {
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_EXE;
                            comm2logic.cmd = 2;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            lastUpdateFlag = dp->obj_co[start_addr].ptr->update_flag;

                            TRACE_DEBUG("comm2logic >> console_id = %d comm_id = %d type = %d control_location = %d control_value = %d", 
                                        comm2logic.console_id,
                                        comm2logic.comm_id,
                                        comm2logic.type,
                                        comm2logic.control_location,
                                        comm2logic.control_value
                                        );

                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {
                            dp->out_reset = 1;
                            writeOutVarVal(&(dp->out_reset));
                        }
                        else if(dp->obj_co[start_addr].type == 2) 
                        {
                            if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                            {
                                dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                            }
                            saveSettingValue(1);
                        }
                        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                        {
                            //使用安全模式主动模式响应
                            Uint8 pt_caa = str->pt_com_addr;
                            Uint16 len_caa = str->len_com_addr;
                            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                            SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                            SecurityEx_responseAsduSimple(dapp->security_ex,ASDU_COT_60870_M_ACT_CONFIRM, caa, asdu_recv);
                        }
                        else
                        {
                            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                        }
                        
                        TRACE_DEBUG("Remote ctrl CLOSE. idx = %d\n",(ctrl->idx_obj_co+1));
//                        if(ctrl->idx_obj_co == SADDR_ONOFF_CTRL)
//                        {
//                            dp->onoff_ctrl = 1;
//                        }
                    }
                    else       
                    {
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                        dp->obj_co[start_addr].val.ui = 0;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_NULL;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        if(dp->obj_co[start_addr].type == 0)
                        {
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_CANSEL;
                            comm2logic.cmd = 4;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {
                            dp->out_reset = 0;
                            writeOutVarVal(&(dp->out_reset));
                        }
                        else if(dp->obj_co[start_addr].type == 2)
                        {
                            if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                            {
                                dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                            }
                            saveSettingValue(0);
                        }
                        if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                        {
                            //使用安全模式主动模式响应
                            Uint8 pt_caa = str->pt_com_addr;
                            Uint16 len_caa = str->len_com_addr;
                            Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                            SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
                        }
                        else
                        {   
                            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                        }
                        
                        TRACE_DEBUG("Remote ctrl EXE NULL. idx = %d\n",ctrl->idx_obj_co);
                    }
                    ctrl->cnt_remote_ctrl = local_sys_sec;//time(NULL);
                    //insertOneCoIntoHisTbl(&(dp->obj_co[ctrl->idx_obj_co]),APDU_REMOTE_CTRL_EXE,exe);
                    //insertOneCoToFile_60870(&(dp->obj_co[ctrl->idx_obj_co]),APDU_REMOTE_CTRL_EXE,exe);
                    //makeHisFile_CO_60870();
                    //updateItemsInRtTblByID(NAME_TBL_RT_CO,&(dp->obj_co[ctrl->idx_obj_co]),2);
                    //setMultiObjData_hiredis(&(dp->obj_co[ctrl->idx_obj_co]),2);
                }
                break;
            case APDU_REMOTE_CTRL_EXE: 
                if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                {
                    //使用安全模式主动模式响应
                    Uint8 pt_caa = str->pt_com_addr;
                    Uint16 len_caa = str->len_com_addr;
                    Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                    SecurityEx_responseAsduSimple(dapp->security_ex,ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
                }  
                else
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                }
                TRACE_DEBUG("Remote ctrl total busy. idx = %d, sta = %d\n",start_addr,ctrl->flag_remote_ctrl);
                break;
             
            case APDU_REMOTE_CTRL_SIGNAL_RESET:       
            {
                if((sel == 0) && (exe == APDU_SCO_CLOSE))
                {
                    TRACE_DEBUG("RESET SIGNAL");
                    struct timespec lv_elapse_time;
                    dp->signal_reset_out = 1;
                    writeOutVarVal(&(dp->signal_reset_out));
                    
                    lv_elapse_time.tv_sec  = 0;
                    lv_elapse_time.tv_nsec = 200000000;
                    nanosleep(&lv_elapse_time, NULL);

                    dp->signal_reset_out = 0;
                    writeOutVarVal(&(dp->signal_reset_out));
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                }
                if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                {
                    //使用安全模式主动模式响应
                    Uint8 pt_caa = str->pt_com_addr;
                    Uint16 len_caa = str->len_com_addr;
                    Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                    SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                    SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_ACT_CONFIRM, caa, asdu_recv);
                } 
                {
                    responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                }
                break;
            }   
            default:    break;
            }
            break;
        case ASDU_COT_60870_C_STOP_ACT:   
            /*檢查公共地址*/
            if(CS101_ASDU_commodAddressIsValid(dapp, dapp->addr_device, asdu_recv, queue_asdu_send, str) != 1)
            {
                TRACE_DEBUG("unknow CAA");
                break;;
            }

            pt  = str->pt_msg;
            len = str->len_msg_addr;
            val = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);       

            start_addr = val - dp->start_addr_co;       
            TRACE_DEBUG("Val = %d  startAddr = %d addr = %d num = %d", val, dp->start_addr_co, start_addr, dp->num_co_in_co_refer);

            if((start_addr < 0 || start_addr >= dp->co_refer_table->num))       
            {
                if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                {
                    //使用安全模式主动模式响应
                    Uint8 pt_caa = str->pt_com_addr;
                    Uint16 len_caa = str->len_com_addr;
                    Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                    SecurityEx_responseAsduSimple(dapp->security_ex,ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR), caa, asdu_recv);
                } 
                else
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR),asdu_recv,queue_asdu_send);
                }
                TRACE_DEBUG("Remote ctrl obj idx over rank. %08x %08x %d\n",val,dp->start_addr_co,start_addr);
                break;
            }

            switch(ctrl->flag_remote_ctrl)
            {
            default:
            case APDU_REMOTE_CTRL_NULL:   
                if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                {
                    //使用安全模式主动模式响应
                    Uint8 pt_caa = str->pt_com_addr;
                    Uint16 len_caa = str->len_com_addr;
                    Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                    SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM), caa, asdu_recv);
                } 
                else
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                } 
                TRACE_DEBUG("Remote ctrl not selected. idx = %d, sta = %d\n",start_addr,ctrl->flag_remote_ctrl);
                break;
            case APDU_REMOTE_CTRL_SEL:  
                if((ctrl->idx_obj_co != start_addr)  || ( dp->ctrl_sel_behavior != exe ))
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_NULL;
                    if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                    {
                        //使用安全模式主动模式响应
                        Uint8 pt_caa = str->pt_com_addr;
                        Uint16 len_caa = str->len_com_addr;
                        Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                        SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                        SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_STOP_ACT_CONFIRM, caa, asdu_recv);
                    } 
                    else
                    {   
                        // responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                        responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                    }
                    TRACE_DEBUG("Remote ctrl obj idx changed, so cancel stop.\n");
                }
                else
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    ctrl->cnt_remote_ctrl  = local_sys_sec;
                    dp->obj_co[start_addr].val.ui = 0;
                    dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                    if(dp->obj_co[start_addr].type == 0)        
                    {
                        comm2logic.console_id = 0;
                        comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                        comm2logic.comm_id = IEC101_COMM_ID;
                        comm2logic.type = APDU_REMOTE_CTRL_CANSEL;
                        comm2logic.cmd = 4;
                        comm2logic.control_location = GWS_LOC;
                        comm2logic.control_value = 0;
                        sendDigitalOrder(&comm2logic);
                    }
                    else if(dp->obj_co[start_addr].type == 1) 
                    {
                        dp->out_reset = 0;
                        writeOutVarVal(&(dp->out_reset));
                    }
                    else if(dp->obj_co[start_addr].type == 2) 
                    {
                        saveSettingValue(0);
                    }


                    //updateItemsInRtTblByID(NAME_TBL_RT_CO,&(dp->obj_co[ctrl->idx_obj_co]),1);
                    //setOneObjData_hiredis(&(dp->obj_co[ctrl->idx_obj_co]));
                    if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                    {
                        //使用安全模式主动模式响应
                        Uint8 pt_caa = str->pt_com_addr;
                        Uint16 len_caa = str->len_com_addr;
                        Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                        SecurityEX_increaseSessionKeyChangesCnt(dapp->security_ex);
                        SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_60870_M_STOP_ACT_CONFIRM, caa, asdu_recv);
                    } 
                    else
                    {
                        responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                    }
                    
                    //insertOneCoIntoHisTbl(&(dp->obj_co[ctrl->idx_obj_co]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //insertOneCoToFile_60870(&(dp->obj_co[ctrl->idx_obj_co]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //makeHisFile_CO_60870();

                }
                break;
            case APDU_REMOTE_CTRL_EXE:
                if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
                {
                    //使用安全模式主动模式响应
                    Uint8 pt_caa = str->pt_com_addr;
                    Uint16 len_caa = str->len_com_addr;
                    Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                    SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),caa, asdu_recv);
                } 
                else
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                }
                TRACE_DEBUG("Remote ctrl total busy. idx = %d, sta = %d\n",start_addr,ctrl->flag_remote_ctrl);
                break;
            }
            break;
        default:     
            TRACE_DEBUG("UNKNOW COT = %d",cot);
            if((dapp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dapp->security_ex) == 1))
            {
                //使用安全模式主动模式响应
                Uint8 pt_caa = str->pt_com_addr;
                Uint16 len_caa = str->len_com_addr;
                Uint16 caa = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_caa]),len_caa);
                SecurityEx_responseAsduSimple(dapp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT), caa, asdu_recv);
            }  
            else
            {
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
            }
            TRACE_DEBUG("unknown cot.\n");
            break;
        }
    }
    ctrl->asdu_remote_ctrl = *asdu_recv;
}


/**
 * @brief   
 */
void procAsdu46_60870(APP_60870 *dapp, OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_CTRL_60870 *ctrl,STR_ASDU_60870 *str)
{
    int start_addr,pt,len;
    UINT32 val,cot, origAddr;
    UINT8  sel,exe;
    MOD_DATAMANAGE_60870 *dp= &g_MOD_DATAMANAGE_60870;
    //OBJ_DATA obj_co_gs;
//    OBJ_TIME time_co;
    COMM2LOGIC comm2logic;

    asdu_recv->priority  = APDU_PRIORITY_REMOTE_CTRL;
    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    pt  = str->pt_cot;
    len = str->len_cot;
    if(len == 1)
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
    }
    else
    {
        cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) & 0xff;
        origAddr = (getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len) >> 8) & 0xff;
    }
    // cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
    
    pt  = str->pt_msg;
    len = str->len_msg_addr;
    val = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
    start_addr = val - dp->start_addr_co;

    /*??????????????? */
    if(start_addr < 0 || start_addr >= dp->co_refer_table->num)
    {
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_INF_ADDR),asdu_recv,queue_asdu_send);
        TRACE_DEBUG("Remote ctrl obj idx over rank. %08x %08x %d %d\n",val,dp->start_addr_co,start_addr, dp->num_obj_co);
        return;
    }
    pt += len;
    //dp->idx_obj_co = start_addr;
    //
    sel = (asdu_recv->val[pt] >> 7) & 0x01;
    exe = asdu_recv->val[pt] & 0x03;

//    getSysTime(&time_co);
//    obj_co_gs.val = newVar_I(0);
//    obj_co_gs.q.ui = 0;
//    obj_co_gs.t = time_co;
    //TRACE_DEBUG("Remote ctrl obj idx=%d, dev_id=%d, dev_no=%d, id=%d, sel=%d, exe=%d, total_sta=%d, obj_sta=%d\n",start_addr,dp->obj_co[start_addr].dev_id,dp->obj_co[start_addr].dev_no,dp->obj_co[start_addr].id,sel,exe,ctrl->flag_remote_ctrl,dp->obj_co[start_addr].q.ui);

    getInVarVal((void *)dp->in_remote_ctrl);
    if((dp->onoff_ctrl == 0 && dp->obj_co[start_addr].type == 0) || *dp->in_remote_ctrl == 0)
    {
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
        TRACE_DEBUG("soft bar is off.%d %d\n",dp->onoff_ctrl,*dp->in_remote_ctrl);
    }
    else
    {
        switch(cot)
        {
        case ASDU_COT_60870_C_ACT:      //??????
            switch(ctrl->flag_remote_ctrl)
            {
            default:
            case APDU_REMOTE_CTRL_NULL:
                if((sel == 1) && ((exe == 0) || (exe == 1)))        //?ж????????????
                {
                    switch(dp->obj_co[start_addr].q.ui)
                    {
                    default:
                    case APDU_REMOTE_CTRL_NULL:     //???????
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_SEL;
                        ctrl->idx_obj_co = start_addr;
                        ctrl->cnt_remote_ctrl = local_sys_sec;
                        dp->obj_co[start_addr].val.ui = exe;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_SEL;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        dp->ctrl_sel_behavior = exe;        //???????????? on/off
                        dp->ctrl_sel_tv = time(NULL);       //????????????????λS

                        if(dp->obj_co[start_addr].type == 0)    //??????
                        {
                            /*??????????????*/
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_SEL;
                            if(exe == APDU_DCO_OPEN)
                            {
                                comm2logic.cmd = 1;
                            }
                            else if(exe == APDU_DCO_CLOSE)
                            {
                                comm2logic.cmd = 2;
                            }
                            else
                            {
                                comm2logic.cmd = 3;
                            }
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {

                        }
                        else if(dp->obj_co[start_addr].type == 2) 
                        {
                            if(exe == APDU_DCO_OPEN)
                            {
                                dp->obj_co[start_addr].val_sg.value.f_value = 0;
                            }
                            else if(exe == APDU_DCO_CLOSE)
                            {
                                dp->obj_co[start_addr].val_sg.value.f_value = 1;
                            }
                            setDeviceSettingValue(dp->obj_co[start_addr].info.grp,dp->obj_co[start_addr].info.section,dp->obj_co[start_addr].info.inf,&(dp->obj_co[start_addr].val_sg));

                            dp->obj_co[start_addr].q_sg.ui |= QUAL_CHG;
                        }

                        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                        //insertOneCoIntoHisTbl(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_SEL,exe);
                        //insertOneCoToFile_60870(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_SEL,exe);
                        TRACE_DEBUG("Remote ctrl obj select. idx = %d\n",start_addr);
                        break;
                    case APDU_REMOTE_CTRL_SEL:  //??????
                    case APDU_REMOTE_CTRL_EXE:  //??????
                        //ctrl->flag_remote_ctrl = dp->obj_co[start_addr].q.ui;
                        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                        TRACE_DEBUG("Remote ctrl obj busy. idx = %d, sta = %d\n",start_addr,dp->obj_co[start_addr].q.ui);
                        break;
                    }
                }
                else
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                    TRACE_DEBUG("Remote ctrl can not exe before sel.\n");
                }
                break;
            case APDU_REMOTE_CTRL_SEL:      
                if((ctrl->idx_obj_co != start_addr)||(sel == 1) || (dp->ctrl_sel_behavior != exe) || ((time(NULL) - dp->ctrl_sel_tv) > dp->ctrl_timeout))
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[ctrl->idx_obj_co].val.ui = 0;
                    dp->obj_co[ctrl->idx_obj_co].q.ui = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[ctrl->idx_obj_co].t = g_OBJ_TIME;//time_co;

                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                    //insertOneCoIntoHisTbl(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //insertOneCoToFile_60870(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //makeHisFile_CO_60870();
                    TRACE_DEBUG("Remote ctrl double sel or obj idx changed, so cancel.\n");
                }
                else
                {
                    if(exe == APDU_DCO_OPEN)
                    {
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].val.ui = exe;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        if(dp->obj_co[start_addr].type == 0) 
                        {
                            /*????????????*/
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_EXE;
                            comm2logic.cmd = 1;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {
                            dp->out_reset = 0;
                            writeOutVarVal(&(dp->out_reset));
                        }
                        else if(dp->obj_co[start_addr].type == 2) 
                        {
                            if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                            {
                                dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                            }
                            saveSettingValue(1);
                        }

                        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                        TRACE_DEBUG("Remote ctrl OPEN. idx = %d\n",ctrl->idx_obj_co);
//                        if(ctrl->idx_obj_co == SADDR_ONOFF_CTRL)
//                        {
//                            dp->onoff_ctrl = 0;
//                        }
                    }
                    else if(exe == APDU_DCO_CLOSE)
                    {
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].val.ui = exe;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_EXE;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                        if(dp->obj_co[start_addr].type == 0)
                        {
                            /*????????????*/
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_EXE;
                            comm2logic.cmd = 2;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) 
                        {
                            dp->out_reset = 1;
                            writeOutVarVal(&(dp->out_reset));
                        }
                        else if(dp->obj_co[start_addr].type == 2) 
                        {
                            if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                            {
                                dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                            }
                            saveSettingValue(1);
                        }

                        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                        TRACE_DEBUG("Remote ctrl CLOSE. idx = %d\n",(ctrl->idx_obj_co+1));
//                        if(ctrl->idx_obj_co == SADDR_ONOFF_CTRL)
//                        {
//                            dp->onoff_ctrl = 1;
//                        }
                    }
                    else
                    {
                        ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                        dp->obj_co[start_addr].val.ui = 0;
                        dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_NULL;
                        dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;
                        if(dp->obj_co[start_addr].type == 0) 
                        {
                            /*??????????????*/
                            comm2logic.console_id = 0;
                            comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                            comm2logic.comm_id = IEC101_COMM_ID;
                            comm2logic.type = APDU_REMOTE_CTRL_CANSEL;
                            comm2logic.cmd = 4;
                            comm2logic.control_location = GWS_LOC;
                            comm2logic.control_value = 0;
                            sendDigitalOrder(&comm2logic);
                        }
                        else if(dp->obj_co[start_addr].type == 1) // ????
                        {
                            dp->out_reset = 0;
                            writeOutVarVal(&(dp->out_reset));
                        }
                        else if(dp->obj_co[start_addr].type == 2) // ?????
                        {
                            if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                            {
                                dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                            }
                            saveSettingValue(0);
                        }


                        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                        TRACE_DEBUG("Remote ctrl EXE NULL. idx = %d\n",ctrl->idx_obj_co);
                    }
                    ctrl->cnt_remote_ctrl = local_sys_sec;//time(NULL);
                    //insertOneCoIntoHisTbl(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_EXE,exe);
                    //insertOneCoToFile_60870(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_EXE,exe);
                    //makeHisFile_CO_60870();
                    //updateItemsInRtTblByID(NAME_TBL_RT_CO,&(dp->obj_co[ctrl->idx_obj_co]),2);
                    //setMultiObjData_hiredis(&(dp->obj_co[ctrl->idx_obj_co]),2);
                }
                break;
            case APDU_REMOTE_CTRL_EXE:
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                TRACE_DEBUG("Remote ctrl total busy. idx = %d, sta = %d\n",start_addr,ctrl->flag_remote_ctrl);
                break;
            }
            break;
        case ASDU_COT_60870_C_STOP_ACT:     //??????
            switch(ctrl->flag_remote_ctrl)
            {
            default:
            case APDU_REMOTE_CTRL_NULL:
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                TRACE_DEBUG("Remote ctrl not selected. idx = %d, sta = %d\n",start_addr,ctrl->flag_remote_ctrl);
                break;
            case APDU_REMOTE_CTRL_SEL:      //?????????
                if(ctrl->idx_obj_co != start_addr)
                {
                    responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                    TRACE_DEBUG("Remote ctrl obj idx changed, so cancel stop.\n");
                }
                else
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    ctrl->cnt_remote_ctrl  = local_sys_sec;
                    
                    dp->obj_co[start_addr].val.ui = 0;
                    dp->obj_co[start_addr].q.ui = APDU_REMOTE_CTRL_NULL;
                    dp->obj_co[start_addr].t = g_OBJ_TIME;//time_co;

                    if(dp->obj_co[start_addr].type == 0) 
                    {
                        /*??????????????*/
                        comm2logic.console_id = 0;
                        comm2logic.link_addr = (Uint32)(dp->obj_co[start_addr].ptr);
                        comm2logic.comm_id = IEC101_COMM_ID;
                        comm2logic.type = APDU_REMOTE_CTRL_CANSEL;
                        comm2logic.cmd = 4;
                        comm2logic.control_location = GWS_LOC;
                        comm2logic.control_value = 0;
                        sendDigitalOrder(&comm2logic);
                    }
                    else if(dp->obj_co[start_addr].type == 1) 
                    {
                        dp->out_reset = 0;
                        writeOutVarVal(&(dp->out_reset));
                    }
                    else if(dp->obj_co[start_addr].type == 2) 
                    {
                        if((dp->obj_co[start_addr].q_sg.ui & QUAL_CHG) != 0)
                        {
                            dp->obj_co[start_addr].q_sg.ui &= (~ QUAL_CHG);
                        }
                        saveSettingValue(0);
                    }

                    responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                    //insertOneCoIntoHisTbl(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_CANSEL,exe);
                    //insertOneCoToFile_60870(&(dp->obj_co[start_addr]),APDU_REMOTE_CTRL_CANSEL,exe);
                }
                break;
            case APDU_REMOTE_CTRL_EXE:
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                TRACE_DEBUG("Remote ctrl total busy. idx = %d, sta = %d\n",start_addr,ctrl->flag_remote_ctrl);
                break;
            }
            break;
        default:         
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
            break;
        }
    }
    ctrl->asdu_remote_ctrl = *asdu_recv;
    //freeVar(obj_co_gs.val);
}


void procAsdu200_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    //OBJ_SG sg;
    VAL_8B val;
    char msg_buff[256];
    int pt,len;
    UINT32 cot;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    asdu_recv->priority = APDU_PRIORITY_SG_PROC;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    len = str->len_msg_addr;
    pt  = str->pt_msg + len;

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        //dp->obj_section.val = *getDeviceSettingValue(dp->obj_section.info->grp,dp->obj_section.info->section,dp->obj_section.info->inf);
        val.ui = asdu_recv->val[pt] + (asdu_recv->val[pt + 1] << 8);
        if(val.ui > g_MOD_DATAMANAGE_60870.max_section || val.ui < 1)
        {
            TRACE_DEBUG("sg_grp over range. val = %d, max = %d, min = %d\n",val.ui,g_MOD_DATAMANAGE_60870.max_section,1);
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
        }
        else
        {
            //setSgByID_8B(val,DT_UINT8,0,SG_RUN_NO,SG_RUN_SET_GRP_NO);
            setDeviceSectionNo(0,val.ui);
            //???????
            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
            sprintf(msg_buff,"sg group changed to %d.",val.ui);
            //insertOneUlog_60870(ULOG_TYPE_60870_ACT_PARA_MODIFY,msg_buff,1);
        }
//        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
//        sprintf(msg_buff,"sg group changed to %d.",val.ui);
//        //insertOneUlog_60870(ULOG_TYPE_60870_ACT_PARA_MODIFY,msg_buff,1);
        break;
    default:         //???????????
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}


void procAsdu201_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,STR_ASDU_60870 *str)
{
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    //OBJ_SG sg;
    VAL_4B val;
    int pt,len;
    UINT32 cot;

    if((asdu_recv->vsq & 0x7f) != 0x01)
    {
        return;
    }
    asdu_recv->priority = APDU_PRIORITY_SG_PROC;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    len = str->len_msg_addr;
    pt  = str->pt_msg + len;

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        dp->obj_section.val = *getDeviceSettingValue(dp->obj_section.info.grp,dp->obj_section.info.section,dp->obj_section.info.inf);
        asdu_recv->len += 6;
        val.i = (INT32)(dp->obj_section.val.value.f_value);
        asdu_recv->val[pt++] = val.uc[0];
        asdu_recv->val[pt++] = val.uc[1];
        val.ui = 1;
        asdu_recv->val[pt++] = val.uc[0];
        asdu_recv->val[pt++] = val.uc[1];
        val.ui = dp->max_section;
        asdu_recv->val[pt++] = val.uc[0];
        asdu_recv->val[pt++] = val.uc[1];
        //???????
        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        break;
    default:         //???????????
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}


void procAsdu202_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,INT32 addr_dev,STR_ASDU_60870 *str)
{
    OBJ_ASDU_60870 asdu;
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    OBJ_SG *array_sg = dp->obj_sg;
    VAL_8B val;
    VALUE *pt_val;
    int num,grp,frame_num,max_num,i,k,cnt,data_len;
    int pt,len,pt_continue,pt_recv;
    UINT32 cot,addr;
    UINT8 flag_section_err = 0x55,flag_act_set_with_err_sec = 0x55;

    asdu_recv->priority = APDU_PRIORITY_SG_PROC;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    len = str->len_msg_addr;
    pt  = str->pt_msg;

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        num = asdu_recv->vsq & 0x7f;
        // ?????????
        val.ui = asdu_recv->val[pt] + (asdu_recv->val[pt+1] << 8);

        if(val.ui > dp->max_section || val.ui < 1)
        {
            flag_section_err = 0xaa;
            val.ui = 1;
        }
//        if(val.ui > dp->max_section || val.ui < 1)
//        {
//            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
//        }
//        else
//        {
        grp = val.ui;
        //selectItemsFromSgReferTblByGRP(NAME_TBL_REFER_UPCOM_SG,dp->obj_sg,dp->num_obj_sg,grp);
        // ???????????
        if(num == 0) // ????
        {
            max_num   = dp->num_obj_sg;
            i = 0;
            while(max_num > 0)
            {
                asdu = makeAsdu202_60870(max_num,&frame_num,ASDU_COT_60870_M_ACT_CONFIRM,addr_dev,grp,&(array_sg[i]),str);
                i += frame_num;
                max_num -= frame_num;
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                TRACE_DEBUG("60870 response reading all settings: max_num = %d, frame_num = %d.\n",max_num,frame_num);
            }
        }
        else         // ???????
        {
            asdu.priority  = APDU_PRIORITY_SG_PROC;
            asdu.type      = ASDU_TYPE_60870_READ_SET;
            asdu.vsq       = 0;
            pt  = str->pt_cot;
            len = str->len_cot;
            val.ui = ASDU_COT_60870_M_ACT_CONFIRM;
            pushUINT32ToUINT8Buff(val.ui,&(asdu.val[pt]),len);
            pt  = str->pt_com_addr;
            len = str->len_com_addr;
            val.ui = addr_dev;
            pushUINT32ToUINT8Buff(val.ui,&(asdu.val[pt]),len);

            pt  = str->pt_msg;
            len = str->len_msg_addr;

            asdu.val[pt++]    = grp & 0xff;
            asdu.val[pt++]    = (grp >> 8) & 0xff;
            pt_continue = pt;
            asdu.val[pt++]    = 1;// ??????

            //len = 3;
            pt_recv = str->pt_msg + 2;
            for(cnt=0; cnt<num; cnt++)
            {
                //???????????????????
                addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt_recv]),len);

                //?????????????????????????????
                if(addr >= 0x8220 && flag_section_err == 0xaa)
                {
                    flag_act_set_with_err_sec = 0xaa;
                    break;
                }

                pt_recv += len;

                for(i=0; i<dp->num_obj_sg; i++)
                {
                    if(array_sg[i].gin == addr)
                    {
                        break;
                    }
                }
                if(i >= dp->num_obj_sg)
                {
                    TRACE_DEBUG("No such setting having addr %04x.\n",addr);
                    continue;
                }
                TRACE_DEBUG("read set addr = %04x, logic addr = %d\n",addr,i);
                //TRACE_DEBUG("read set logic addr = %d\n",i);
                //???????????
                //TRACE_DEBUG("sg %d val = %s, old len = %d\t",i,array_sg[i].val,(VAR_HDR(array_sg[i].val))->len);
                pt_val = getDeviceSettingValue(array_sg[i].info.grp,grp,array_sg[i].info.inf);
                data_len = calVarLen(array_sg[i].dt,pt_val->value.s_value,0);//calVarLen(array_sg[i].dt,array_sg[i].val,(VAR_HDR(array_sg[i].val))->len);
                //TRACE_DEBUG("new len = %d\n",data_len);
                if((pt + data_len + len + 2) > 247)//?????????????
                {
                    asdu.len = pt + 2;
                    pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
                    asdu.vsq = 0;
                    pt  = str->pt_msg + 3;
                }
                //???
                val.ui = array_sg[i].gin;
                pushUINT32ToUINT8Buff(val.ui,&(asdu.val[pt]),len);
                pt += len;
                asdu.val[pt++] = getDT60870ByDTDev(array_sg[i].dt);
                asdu.val[pt++] = data_len;
                //TRACE_DEBUG("set %d type = %d, len = %d val = %s\n",i,getDT60870ByDTDev(array_sg[i].dt),data_len,array_sg[i].val);
//                    for(k=0; k<data_len; k++)
//                    {
//                        asdu.val[pt++] = array_sg[i].val[k];
//                    }
                if(array_sg[i].dt == DT_STRING)
                {
                    for(k=0; k<data_len; k++)
                    {
                        asdu.val[pt++] = pt_val->value.s_value[k];//array_sg[i].val.;//array_sg[i].val[k];
                    }
                }
                else
                {
                    val = getVALUE(array_sg[i].dt,pt_val);
                    for(k=0; k<data_len; k++)
                    {
                        asdu.val[pt++] = val.uc[k];//array_sg[i].val.;//array_sg[i].val[k];
                    }
                }

                asdu.vsq ++;
                TRACE_DEBUG("60870 asdu 202: gin = %d, type = %d, len = %d, val = ",array_sg[i].gin,array_sg[i].dt,data_len);
                showVALUE(array_sg[i].dt,pt_val);
                TRACE_DEBUG(".\n");
//                    if(array_sg[i].dev_id > 0)
//                    {
//                        pushMsgSetToRedisList(array_sg[i].dev_id,array_sg[i].dev_no,MSG_SET_READ_ONE,array_sg[i].id);
//                    }
            }

            //
            if(flag_act_set_with_err_sec == 0xaa)
            {
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                break;
            }
            else
            {
                asdu.len = pt + 2;
                asdu.val[pt_continue]    = 0;// ?????
                pushAsduToSendQueue_60870(&asdu,queue_asdu_send);
            }
        }
//        }

        break;
    default:         //???????????
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}


void procAsdu203_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_RW_SG_60870 *rw_sg,STR_ASDU_60870 *str)
{
    MOD_DATAMANAGE_60870 *dp = &g_MOD_DATAMANAGE_60870;
    OBJ_SG *array_sg = dp->obj_sg;
    //OBJ_DATA msg;
    VAL_8B val;
    UINT8 pi;
    int num,grp,i,j,dt,data_len,num_data;
    char msg_buff[256];
    int pt,len;
    UINT32 cot,addr;

//    msg.dt = DT_UINT32;
//    msg.fc = FC_MSG;

    asdu_recv->priority = APDU_PRIORITY_SG_PROC;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    len = str->len_msg_addr;
    pt  = str->pt_msg;

    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        // ???????
        num = asdu_recv->vsq & 0x7f;
        // ?????????
        val.ui = asdu_recv->val[pt] + (asdu_recv->val[pt+1] << 8);
        if(val.ui > dp->max_section || val.ui < 1)  //???E????????
        {
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
        }
        else
        {
            grp = val.ui;
            // ?????????????
            pi = asdu_recv->val[pt+2];
            if(APDU_PI_CR(pi) == 0)
            {
                if(APDU_PI_SE(pi) != 0) //???
                {
                    rw_sg->grp_prefix = grp;
                    rw_sg->flag_modify_sg = APDU_MODIFY_SET_SEL;
                    rw_sg->cnt_modify_sg = local_sys_sec;//time(NULL);
                    //selectItemsFromSgReferTblByGRP(NAME_TBL_REFER_UPCOM_SG,dp->obj_sg,dp->num_obj_sg,grp);
                    //????????????
                    pt = pt + 3;   //???????????
                    for(i=0; i<num; i++)
                    {
                        //???????
                        addr = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);
                        pt += len;
                        //Tag????
                        dt = asdu_recv->val[pt++];
                        //????????
                        data_len = asdu_recv->val[pt++];
                        TRACE_DEBUG("Set Sg addr = %04x\ttype = %d\tlen = %d\t",addr,dt,data_len);
                        //????????
                        for(j=0; j<dp->num_obj_sg; j++)
                        {
                            if(array_sg[j].gin == addr)
                            {
                                break;
                            }
                        }
                        if(j >= dp->num_obj_sg)
                        {
                            TRACE_DEBUG("addr is not in right range.\n");
                            pt += data_len;
                            continue;
                        }
                        TRACE_DEBUG("logic addr = %d\tdt = %d\tval = ",j,array_sg[j].dt);
                        if(array_sg[j].rw.ui & 0x01)//if(array_sg[j].dev_id != 0 && array_sg[j].dev_no != SG_DEV_NO)//????????????????
                        {
                            //???????
                            
                            if(array_sg[j].dt == DT_STRING)
                            {
                                if(data_len >= 32)
                                {
                                    num_data = 31;

                                }
                                else
                                {
                                    num_data = data_len;
                                }
                                memcpy(array_sg[j].val.value.s_value,&(asdu_recv->val[pt]),num_data);
                                array_sg[j].val.value.s_value[num_data] = 0;
                            }
                            else
                            {
                                if(data_len > 8)
                                {
                                    num_data = 8;
                                }
                                else
                                {
                                    num_data = data_len;
                                }
                                memcpy(&(val.c[0]),&(asdu_recv->val[pt]),num_data);
                                array_sg[j].val = setVALUE(array_sg[j].dt,&val);
                                TRACE_DEBUG("Modify Set >> [value = %.2f]", array_sg[j].val.value.f_value);
                            }
                            
                            setDeviceSettingValue(array_sg[j].info.grp,grp,array_sg[j].info.inf,&(array_sg[j].val));
                            showVALUE(array_sg[j].dt,&(array_sg[j].val));
                            array_sg[j].q.ui |= QUAL_CHG;
                        }
                        TRACE_DEBUG("\n");
                        pt += data_len;
                    }
                    responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                }
                else // ???
                {
                    if(rw_sg->flag_modify_sg == APDU_MODIFY_SET_SEL)
                    {
                        if(rw_sg->grp_prefix == grp)
                        {
                            //updateItemsInSgCfgTblByGRP(dp->obj_sg,dp->num_obj_sg,grp);
                            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                            sprintf(msg_buff,"sg para was changed.");
                            //insertOneUlog_60870(ULOG_TYPE_60870_ACT_PARA_MODIFY,msg_buff,1);
                            for(i=0; i<dp->num_obj_sg; i++)
                            {
                                if((array_sg[i].q.ui & QUAL_CHG) != 0)
                                {
                                    array_sg[i].q.ui &= (~ QUAL_CHG);
                                }
                            }
                            saveSettingValue(1);
//                        for(i=0; i<dp->num_obj_msg; i++)
//                        {
//                            if(dp->obj_msg[i].id == DEV_MSG_SG_CHG)
//                            {
//                                getOneObjData_hiredis(&(dp->obj_msg[i]));
//                                if(dp->obj_msg[i].val[0] == 1)
//                                {
//                                    dp->obj_msg[i].val[0] = 2;
//                                }
//                                setOneObjData_hiredis(&(dp->obj_msg[i]));
//                            }
//                        }
                        }
                        else
                        {
                            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                        }
                    }
                    else
                    {
                        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
                    }
                    rw_sg->flag_modify_sg = APDU_MODIFY_SET_NULL;
                    //rw_sg->cnt_modify_sg = time(NULL);
                }
            }
            else
            {
                responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),asdu_recv,queue_asdu_send);
            }
        }
        break;
    case ASDU_COT_60870_C_STOP_ACT: // ??????
        pi = asdu_recv->val[pt+2];
        if(APDU_PI_SE(pi)==0 && APDU_PI_CR(pi)!=0)
        {
            //asdu_recv->val[2] = pi | APDU_PI_CR(0xff);
            responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        }
        else
        {
            responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_STOP_ACT_CONFIRM),asdu_recv,queue_asdu_send);
            saveSettingValue(0);
        }
        rw_sg->flag_modify_sg = APDU_MODIFY_SET_NULL;
        //rw_sg->cnt_modify_sg = time(NULL);
        break;
    default:         //???????????
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}


void procAsdu210_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,OBJ_RW_FILE_60870 *file_trans,STR_ASDU_60870 *str)
{
    UINT8 scq,foid,flag_call,to_be_continue,crc;
    int ret;
    UINT32 data_len,cnt_num=0,cnt_data=0,len_tmp;
    int num=0,i,j;
    char var[256];
    char path[128];
    char name[128];
    OBJ_TIME start_time,end_time;
    OBJ_FILE_60870 array_file[MAX_NUM_TRANS_FILES];
    int pt,len,flag_read_wave=0;
    UINT32 cot;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    len = str->len_msg_addr;
    pt  = str->pt_msg + len;

    //????????????????
    scq = asdu_recv->val[pt];
    if(scq != 2)
    {
        asdu_recv->priority = APDU_PRIORITY_TRANS_FILES;
        responseAsduSimple_60870(ASDU_COT_N(cot),asdu_recv,queue_asdu_send);
        return;
    }

    sprintf(var,"%s","./");
    //??????????
    foid = asdu_recv->val[pt + 1];

    //???????????????
    switch(cot)
    {
    case ASDU_COT_60870_C_REQUEST: //????? ???????
        switch(foid)
        {
        case APDU_FOID_DIR_R:      // ????
            asdu_recv->priority = APDU_PRIORITY_CALL_FILES;
            data_len = asdu_recv->val[pt + 6];
            if(data_len == 0)
            {
                //var = setVar_S(var,APDU_DEF_PATH);
                sprintf(var,"%s",APDU_DEF_PATH);
            }
            else
            {
                memcpy(var,&(asdu_recv->val[pt + 7]),data_len);
                var[data_len] = 0;
                if(strstr(var,"COMTRADE") != NULL)
                {
                    sprintf(var,"wave");
                    flag_read_wave = 1;
                }
                sprintf(path,"./%s/",var);
                sprintf(var,"%s",path);
                //var = setVar_B(var,path,strlen(path));
            }
            flag_call = asdu_recv->val[pt + data_len + 7];
            TRACE_DEBUG("Read DIR: Path = %s, ",var);
            //file_trans->path_dir = setVar_S(file_trans->path_dir,var);
            sprintf(file_trans->path_dir,"%s",var);
            memset(array_file,0,(sizeof(OBJ_FILE_60870) * MAX_NUM_TRANS_FILES));
            if(flag_call == 0) // ??????????????
            {
                TRACE_DEBUG("Call all , ");
                //???????
                asdu_recv->val[pt + 1] = APDU_FOID_DIR_R_CONFIRM;
                //??ID
                asdu_recv->val[pt + 3] = 0;
                asdu_recv->val[pt + 4] = 0;
                asdu_recv->val[pt + 5] = 0;
                asdu_recv->val[pt + 6] = 0;
                //??????
                num = readDir(var,array_file,NULL,NULL);
                if(num < 0)
                {
                    num = 0;
                    //???????
                    asdu_recv->val[pt + 2] = APDU_FOID_FAILURE;
                    TRACE_DEBUG("Failure.\n");
                }
                else
                {
                    //???????
                    asdu_recv->val[pt + 2] = APDU_FOID_SUCCESS;
                    TRACE_DEBUG("Success. File Num = %d\n",num);
                }
                cnt_num = 0;
                cnt_data = pt + 9;
                for(i=0; i<num; i++)
                {
                    if(flag_read_wave == 1)
                    {
                        if(strstr(array_file[i].name,".CFG") == NULL && strstr(array_file[i].name,".DAT") == NULL)
                        {
                            continue;
                        }
                    }

                    data_len = strlen(array_file[i].name);//VAR_HDR(array_file[i].name)->len;
                    TRACE_DEBUG("File name = %s, len = %d, size = %d\n",array_file[i].name,data_len,array_file[i].size.i);
                    if((cnt_data + data_len + 13) > 247) // ??????????????
                    {
                        //??????????????????????????????????????
                        if(cnt_num == 0)
                        {
                            continue;
                        }
                        //???????
                        asdu_recv->val[pt + 7] = 1;
                        //??????????
                        asdu_recv->val[pt + 8] = cnt_num;
                        asdu_recv->len = cnt_data + 2;
                        TRACE_DEBUG("make one frame: asdu len = %d, cnt_data = %d, file num = %d, last file is %s\n",asdu_recv->len,cnt_data,cnt_num,array_file[i].name);
                        pushAsduToSendQueue_60870(asdu_recv,queue_asdu_send);
                        cnt_data = pt + 9;
                        cnt_num = 0;
                    }
                    cnt_num++;
                    asdu_recv->val[cnt_data ++] = data_len;
                    memcpy(&(asdu_recv->val[cnt_data]),array_file[i].name,data_len);
                    cnt_data += data_len;
                    asdu_recv->val[cnt_data ++] = array_file[i].attr;
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[0];
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[1];
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[2];
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[3];
                    get60870timeFromObj(&(array_file[i].time),(char *)&(asdu_recv->val[cnt_data]));
                    cnt_data += 7;
                }
                //???????
                asdu_recv->val[pt + 7] = 0;
                //??????????
                asdu_recv->val[pt + 8] = cnt_num;
                asdu_recv->len = cnt_data + 2;
                TRACE_DEBUG("Read DIR Asdu len = %d\n",asdu_recv->len);
                pushAsduToSendQueue_60870(asdu_recv,queue_asdu_send);
            }
            else               // ?????????????????????
            {
                TRACE_DEBUG("Call part, ");

                ret = getObjTimeFrom60870(&start_time,(char *)&(asdu_recv->val[pt + data_len + 8])) + getObjTimeFrom60870(&end_time,(char *)&(asdu_recv->val[pt + data_len + 15]));
                //showTime(&start_time);
                //showTime(&end_time);
                //TRACE_DEBUG("\n");

                if(ret < 0) // ?????????
                {
                    num = 0;
                    //???????
                    asdu_recv->val[pt + 2] = APDU_FOID_FAILURE;
                    TRACE_DEBUG("Failure. Time format error.\n");
                }
                else
                {
                    //??????
                    num = readDir(var,array_file,&start_time,&end_time);
                    if(num < 0)
                    {
                        num = 0;
                        //???????
                        asdu_recv->val[pt + 2] = APDU_FOID_FAILURE;
                        TRACE_DEBUG("Failure.\n");
                    }
                    else
                    {
                        //???????
                        asdu_recv->val[pt + 2] = APDU_FOID_SUCCESS;
                        TRACE_DEBUG("Success. File Num = %d\n",num);
                    }
                }
#if 1
                //???????
                asdu_recv->val[pt + 1] = APDU_FOID_DIR_R_CONFIRM;

                //??ID
                asdu_recv->val[pt + 3] = 0;
                asdu_recv->val[pt + 4] = 0;
                asdu_recv->val[pt + 5] = 0;
                asdu_recv->val[pt + 6] = 0;

                cnt_num = 0;
                cnt_data = pt + 9;
                for(i=0; i<num; i++)
                {
                    if(flag_read_wave == 1)
                    {
                        if(strstr(array_file[i].name,".CFG") == NULL && strstr(array_file[i].name,".DAT") == NULL)
                        {
                            continue;
                        }
                    }
                    data_len = strlen(array_file[i].name);//VAR_HDR(array_file[i].name)->len;
                    TRACE_DEBUG("File name = %s, len = %d, size = %d\n",array_file[i].name,data_len,array_file[i].size.i);
                    if((cnt_data + data_len + 13) > 247) // ??????????????
                    {
                        //??????????????????????????????????????
                        if(cnt_num == 0)
                        {
                            continue;
                        }
                        //???????
                        asdu_recv->val[pt + 7] = 1;
                        //??????????
                        asdu_recv->val[pt + 8] = cnt_num;
                        asdu_recv->len = cnt_data + 2;
                        pushAsduToSendQueue_60870(asdu_recv,queue_asdu_send);
                        cnt_data = pt + 9;
                        cnt_num = 0;
                    }
                    cnt_num++;
                    asdu_recv->val[cnt_data ++] = data_len;
                    for(j=0; j<data_len; j++)
                    {
                        asdu_recv->val[cnt_data ++] = array_file[i].name[j];
                    }
                    asdu_recv->val[cnt_data ++] = array_file[i].attr;
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[0];
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[1];
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[2];
                    asdu_recv->val[cnt_data ++] = array_file[i].size.uc[3];
                    get60870timeFromObj(&(array_file[i].time),(char *)&(asdu_recv->val[cnt_data]));
                    cnt_data += 7;
                }
                //???????
                asdu_recv->val[pt + 7] = 0;
                //??????????
                asdu_recv->val[pt + 8] = cnt_num;
                asdu_recv->len = cnt_data + 2;
                pushAsduToSendQueue_60870(asdu_recv,queue_asdu_send);
#endif
            }
            break;
        case APDU_FOID_FILE_W_TRANS: // ?????
            asdu_recv->priority = APDU_PRIORITY_CALL_FILES;
            //??????????????
            if(file_trans->foid == APDU_FOID_FILE_W_TRANS)
            {
                file_trans->pt_trans.uc[0] = asdu_recv->val[pt + 6];
                file_trans->pt_trans.uc[1] = asdu_recv->val[pt + 7];
                file_trans->pt_trans.uc[2] = asdu_recv->val[pt + 8];
                file_trans->pt_trans.uc[3] = asdu_recv->val[pt + 9];
                to_be_continue = asdu_recv->val[pt + 10];
                data_len = asdu_recv->len - 2 - str->len_cot - str->len_com_addr - str->len_msg_addr - 12;
                crc = 0;
                for(i=0; i<data_len; i++)
                {
                    crc += asdu_recv->val[pt + 11 + i];
                }
                if(crc == asdu_recv->val[pt + 11 + data_len])
                {
                    ret = write(file_trans->fd,&(asdu_recv->val[pt + 11]),data_len);
                    if(ret < 0)
                    {
                        close(file_trans->fd);
                        file_trans->foid = APDU_FOID_NULL;
                        file_trans->fd = -1;
                        TRACE_DEBUG("Transferring write error. pt = %d, size = %d\n",file_trans->obj_file.name,file_trans->pt_trans.ui,file_trans->size_trans.ui);
                    }
                    file_trans->size_trans.ui += data_len;
                    if(to_be_continue == 0) // ?????
                    {
                        close(file_trans->fd);
                        file_trans->foid = APDU_FOID_NULL;
                        file_trans->fd = -1;
                        TRACE_DEBUG("Transferring finished. file name = %s, recv size = %d, fact size = %d.\n",file_trans->obj_file.name,file_trans->size_trans.ui,file_trans->obj_file.size.ui);
                        asdu_recv->val[pt + 1] = APDU_FOID_FILE_W_TRANS_CONFIRM;
                        asdu_recv->val[pt + 2] = 0;
                        asdu_recv->val[pt + 3] = 0;
                        asdu_recv->val[pt + 4] = 0;
                        asdu_recv->val[pt + 5] = 0;
                        asdu_recv->val[pt + 6] = file_trans->pt_trans.uc[0];
                        asdu_recv->val[pt + 7] = file_trans->pt_trans.uc[1];
                        asdu_recv->val[pt + 8] = file_trans->pt_trans.uc[2];
                        asdu_recv->val[pt + 9] = file_trans->pt_trans.uc[3];
                        if(file_trans->size_trans.ui == file_trans->obj_file.size.ui) // ??????
                        {
                            asdu_recv->val[pt + 10] = 0; // ???
                        }
                        else
                        {
                            asdu_recv->val[pt + 10] = 3; // ?????????
                        }

                        asdu_recv->len = pt + 6 + 11;
                        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);

                        //dp->flag_update = UPDATE_60870_TRANS_FIN;
                        TRACE_DEBUG("UPDATE FILE RECV FINISHED.\n");
                        TRACE_DEBUG("TRANSFER RESULT: type = %d, cot = %d, foid = %d, result = %d.\n",asdu_recv->type,ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv->val[pt + 1],asdu_recv->val[pt + 10]);
                    }
                }
                else
                {
                    close(file_trans->fd);
                    file_trans->foid = APDU_FOID_NULL;
                    file_trans->fd = -1;
                    TRACE_DEBUG("Transfile crc error, so transferring interrupts. recv crc = %02x, cal crc = %02x.\n",asdu_recv->val[pt + 11 + len],crc);
                    asdu_recv->val[pt + 1] = APDU_FOID_FILE_W_TRANS_CONFIRM;
                    asdu_recv->val[pt + 2] = 0;
                    asdu_recv->val[pt + 3] = 0;
                    asdu_recv->val[pt + 4] = 0;
                    asdu_recv->val[pt + 5] = 0;
                    asdu_recv->val[pt + 6] = file_trans->pt_trans.uc[0];
                    asdu_recv->val[pt + 7] = file_trans->pt_trans.uc[1];
                    asdu_recv->val[pt + 8] = file_trans->pt_trans.uc[2];
                    asdu_recv->val[pt + 9] = file_trans->pt_trans.uc[3];
                    asdu_recv->val[pt + 10] = 2;  // ?????? ???????
                    asdu_recv->len = pt + 6 + 11;
                    responseAsduSimple_60870(ASDU_COT_60870_C_REQUEST,asdu_recv,queue_asdu_send);
                }
                file_trans->time_last = time(NULL);
            }
            //??????????????????????????????????????????????????????
            break;
        }
        break;
    case ASDU_COT_60870_C_ACT:     //??????????
        switch(foid)
        {
        case APDU_FOID_FILE_R_ACT:  // ?????????
            data_len = asdu_recv->val[pt + 2];
            //var = setVar_B(var,&(asdu_recv->val[pt + 3]),data_len);
            if(data_len >= 256)
            {
                len_tmp = 255;
            }
            else
            {
                len_tmp = data_len;
            }
            memcpy(var,&(asdu_recv->val[pt + 3]),len_tmp);
            var[len_tmp] = 0;
            sprintf(name,"%s",var);
            if(file_trans->path_dir == NULL)
            {
                sprintf(path,"./%s",var);
            }
            else
            {
                sprintf(path,"%s%s",file_trans->path_dir,var);
            }
            sprintf(var,"%s",path);
            //var = setVar_B(var,path,strlen(path));
            TRACE_DEBUG("Read file active. File name = %s.\n",var);
            asdu_recv->priority = APDU_PRIORITY_TRANS_FILES;
            asdu_recv->val[pt + 1] = APDU_FOID_FILE_R_ACT_CONFIRM;

            ret = readFileStat(var,array_file);
            if(ret < 0) // ??????
            {
                asdu_recv->val[pt + 2] = APDU_FOID_FAILURE;
                asdu_recv->val[pt + 3] = data_len;
                memcpy(&(asdu_recv->val[pt + 4]),name,data_len);
                asdu_recv->val[pt + 4 + data_len] = 0;
                asdu_recv->val[pt + 5 + data_len] = 0;
                asdu_recv->val[pt + 6 + data_len] = 0;
                asdu_recv->val[pt + 7 + data_len] = 0;
                asdu_recv->val[pt + 8 + data_len]  = 0;
                asdu_recv->val[pt + 9 + data_len]  = 0;
                asdu_recv->val[pt + 10 + data_len] = 0;
                asdu_recv->val[pt + 11 + data_len] = 0;
                asdu_recv->len = pt + 12 + data_len + 6;
                responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
            }
            else        // ??????
            {
                asdu_recv->val[pt + 2] = APDU_FOID_SUCCESS;
                asdu_recv->val[pt + 3] = data_len;
                memcpy(&(asdu_recv->val[pt + 4]),name,data_len);
                asdu_recv->val[pt + 4 + data_len] = 0;
                asdu_recv->val[pt + 5 + data_len] = 0;
                asdu_recv->val[pt + 6 + data_len] = 0;
                asdu_recv->val[pt + 7 + data_len] = 0;
                asdu_recv->val[pt + 8 + data_len]  = array_file[0].size.uc[0];
                asdu_recv->val[pt + 9 + data_len]  = array_file[0].size.uc[1];
                asdu_recv->val[pt + 10 + data_len] = array_file[0].size.uc[2];
                asdu_recv->val[pt + 11 + data_len] = array_file[0].size.uc[3];
                asdu_recv->len = pt + 12 + data_len + 6;
                responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                //????????? APDU_FOID_FILE_R_TRANS
                //????????
                sprintf(file_trans->path_file,"%s",var);
                //file_trans->path_file      = setVar_S(file_trans->path_file,var);
                file_trans->foid           = APDU_FOID_FILE_R_TRANS;
                file_trans->obj_file       = array_file[0];
                sprintf(file_trans->obj_file.name,"%s",var);
                //file_trans->obj_file.name  = setVar_S(file_trans->obj_file.name,var);
                file_trans->pt_trans.ui    = 0;
                //?????
                file_trans->fd = open(file_trans->path_file,O_RDONLY);
                if(file_trans->fd < 0) // ?????????
                {
                    file_trans->foid = APDU_FOID_NULL;//???????????????
                }
            }
            break;
        case APDU_FOID_FILE_R_TRANS_CONFIRM: // ????????????
            //??????????
            file_trans->foid      = APDU_FOID_FILE_R_TRANS_CONFIRM;
            if(file_trans->fd > 0)
            {
                close(file_trans->fd);
                file_trans->fd = -1;
            }
            break;
        case APDU_FOID_FILE_W_ACT: // ?????????
            data_len = asdu_recv->val[pt + 2];
            //var = setVar_B(var,&(asdu_recv->val[pt + 3]),data_len);
            if(data_len >= 256)
            {
                len_tmp = 255;
            }
            else
            {
                len_tmp = data_len;
            }
            memcpy(var,&(asdu_recv->val[pt + 3]),len_tmp);
            var[len_tmp] = 0;
            file_trans->obj_file.size.uc[0] = asdu_recv->val[pt + 7 + data_len];
            file_trans->obj_file.size.uc[1] = asdu_recv->val[pt + 8 + data_len];
            file_trans->obj_file.size.uc[2] = asdu_recv->val[pt + 9 + data_len];
            file_trans->obj_file.size.uc[3] = asdu_recv->val[pt + 10 + data_len];
            sprintf(name,"%s",var);
            if(file_trans->path_dir == NULL)
            {
                sprintf(path,"./%s",var);
            }
            else
            {
                sprintf(path,"%s%s",file_trans->path_dir,var);
            }
            sprintf(var,"%s",path);
            //var = setVar_B(var,path,strlen(path));
            TRACE_DEBUG("Write file active. File name = %s.\n",var);
            asdu_recv->priority = APDU_PRIORITY_TRANS_FILES;
            asdu_recv->val[pt + 1] = APDU_FOID_FILE_W_ACT_CONFIRM;
            asdu_recv->val[pt + 2] = APDU_FOID_SUCCESS;
            asdu_recv->val[pt + 3] = data_len;
            memcpy(&(asdu_recv->val[pt + 4]),name,data_len);
            asdu_recv->val[pt + 4 + data_len] = 0;
            asdu_recv->val[pt + 5 + data_len] = 0;
            asdu_recv->val[pt + 6 + data_len] = 0;
            asdu_recv->val[pt + 7 + data_len] = 0;
            asdu_recv->val[pt + 8 + data_len]  = file_trans->obj_file.size.uc[0];
            asdu_recv->val[pt + 9 + data_len]  = file_trans->obj_file.size.uc[1];
            asdu_recv->val[pt + 10 + data_len] = file_trans->obj_file.size.uc[2];
            asdu_recv->val[pt + 11 + data_len] = file_trans->obj_file.size.uc[3];
            asdu_recv->len = pt + 12 + data_len + 6;
            responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
            //????
            sprintf(file_trans->path_file,"%s",var);
            //file_trans->path_file      = setVar_S(file_trans->path_file,var);
            file_trans->foid           = APDU_FOID_FILE_W_TRANS;
            sprintf(file_trans->obj_file.name,"%s",var);
            //file_trans->obj_file.name  = setVar_S(file_trans->obj_file.name,var);
            file_trans->pt_trans.ui    = 0;
            file_trans->time_last      = time(NULL);
            file_trans->size_trans.ui  = 0;
            //?????
            file_trans->fd = open(file_trans->path_file,O_RDWR|O_CREAT,777);
            if(file_trans->fd < 0) // ????????
            {
                file_trans->foid = APDU_FOID_NULL;//???????????????
            }
            break;
        }
        break;
    default:        
        asdu_recv->priority = APDU_PRIORITY_TRANS_FILES;
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
    //freeVar(var);
}


void procAsdu211_60870(OBJ_ASDU_60870 *asdu_recv,QUEUE_ASDU_60870 *queue_asdu_send,UINT8 *flag_update,OBJ_RW_FILE_60870 *file_trans,STR_ASDU_60870 *str)
{
    UINT8 cmd;
    int ret;
    char msg_buff[256];
    //char sql[256];
    char val[256];
    //char md5[256];
    float ver;
    int pt,len;
    UINT32 cot;
//    if(asdu_recv->vsq != 0x00)
//    {
//        return;
//    }
    asdu_recv->priority = APDU_PRIORITY_RESET_PROG;

    pt  = str->pt_cot;
    len = str->len_cot;
    cot = getUINT32FromUINT8Buff(&(asdu_recv->val[pt]),len);

    len = str->len_msg_addr;
    pt  = str->pt_msg + len;

    cmd = asdu_recv->val[pt] & 0x80;
    switch(cot)
    {
    case ASDU_COT_60870_C_ACT:
        if(cmd == 0x80)
        {
            if(*flag_update == UPDATE_60870_NULL)
            {
                *flag_update = UPDATE_60870_TRANS;
                responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                TRACE_DEBUG("UPDATE ACTIVED.\n");
            }
        }
        else
        {
//            if(*flag_update == UPDATE_60870_ACTIVE)
//            {
//                *flag_update = UPDATE_60870_TRANS;
//                //???????
//                responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
//                TRACE_DEBUG("UPDATE START TO TRANS.\n");
//            }else
            if(*flag_update == UPDATE_60870_TRANS_FIN)
            {
                *flag_update = UPDATE_60870_EXEC;
                //asdu_recv->val[pt] = 0x80;
                responseAsduSimple_60870(ASDU_COT_60870_M_ACT_CONFIRM,asdu_recv,queue_asdu_send);
                if(strcmp(file_trans->path_file,"./updata/a.out") != 0)
                {
                    sprintf(msg_buff,"Prog update was executed. But the file name is %s not ./update_file.So update failed.",file_trans->path_file);
                    //insertOneUlog_60870(ULOG_TYPE_60870_ACT_PARA_MODIFY,msg_buff,1);
                }
                else
                {
                    //????????????????????????????????
                    //sprintf(sql,"select val from %s where dev_id = %d and dev_no = %d and id = %d",NAME_TBL_CFG_SG,0,SG_DEV_NO,SG_DEV_SOFT_VER);
                    //prepareAndStepOneSql(NAME_DB_CFG,sql,1,val);
                    sscanf(val,"SV%f",&ver);
                    ver += 0.001;
                    sprintf(val,"SV%2.3f",ver);
                    //sprintf(sql,"update %s set val = '%s' where dev_id = %d and dev_no = %d and id = %d",NAME_TBL_CFG_SG,val,0,SG_DEV_NO,SG_DEV_SOFT_VER);
                    //prepareAndStepOneSql(NAME_DB_CFG,sql,1,val);

                    //getFileMD5(file_trans->path_file,md5);
                    //sprintf(sql,"update %s set val = '%s' where dev_id = %d and dev_no = %d and id = %d",NAME_TBL_CFG_SG,md5,0,SG_DEV_NO,SG_DEV_SOFT_CHK);
                    //prepareAndStepOneSql(NAME_DB_CFG,sql,1,val);

                    sprintf(msg_buff,"Prog update was executed. Ver change from SV%2.3f to SV%2.3f.",(ver - 0.001),ver);
                    //insertOneUlog_60870(ULOG_TYPE_60870_ACT_PARA_MODIFY,msg_buff,1);

                    //ret = system("rm ./SOCDSP");
                    //ret = system("mv ./update_file ./SOCDSP");
                    ret = system("rm ./a.out");
                    ret = system("mv ./updata/a.out ./a.out");
                    ret = system("./a.out");
                    if(ret < 0) {}
                }
                TRACE_DEBUG("UPDATE START TO EXE.\n");
            }
        }
        break;
    case ASDU_COT_60870_C_STOP_ACT:
        if(cmd == 0x00)
        {
            *flag_update = UPDATE_60870_NULL;
            responseAsduSimple_60870(ASDU_COT_60870_M_STOP_ACT_CONFIRM,asdu_recv,queue_asdu_send);
        }
        break;
    default:         
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_COT),asdu_recv,queue_asdu_send);
        break;
    }
}

int initModDataManage_60870(MOD_DATAMANAGE_60870 *dp)
{
    int ret=0,new_gate;

    // initModHistory_60870();

    dp->cnt_check_MX = local_sys_sec;
    dp->ucClockSyncExpired = 1;

    setOtherInfo(dp);
    setSoeMsg(dp);

    setStDtIndex(dp);
    setObjSt(dp);

    ret = parse60870cfg(dp);

    dp->sram_wave_file = (WAVE_FILE *)sramFileGetContent("wavNof.rpt.f");
    dp->wave_addr_gs = dp->sram_wave_file->header.wave_addr;

    dp->hdr_trip_info=(HDR_TRIPINFO *)calloc(1,sizeof(HDR_TRIPINFO)+(MAX_TRIP_ITEM-1)*sizeof(TRIP_ITEM));
    if(dp->hdr_trip_info == NULL)
    {
        return -1;
    }
    dp->hdr_trip_info->max_num=MAX_TRIP_ITEM;
    dp->hdr_trip_info->ref_num=dp->trip_refer_table->num;

    if(dp->fault_info_refer_table == NULL)
    {
        new_gate=MAX_FAULT_INFO-1;
    }
    else
    {
        if(dp->fault_info_refer_table->num == 0)
        {
            new_gate=MAX_FAULT_INFO-1;
        }
        else
        {
            new_gate=dp->fault_info_refer_table->num-1;
        }
    }
    dp->hdr_fault_info=(HDR_FAULTINFO *)calloc(1,sizeof(HDR_FAULTINFO)+new_gate*sizeof(FAULT_ITEM));
    if(dp->hdr_fault_info == NULL)
    {
        return -1;
    }
    dp->hdr_fault_info->max_num=new_gate+1;

    // bin soe
    dp->soe_file = (EVENT_FILE *)sramFileGetContent("evtBin.rpt");
    TRACE_DEBUG("SOE_FILE_SIZE >> [ %d ]", sizeof(dp->soe_file) / sizeof(EVENT_FILE));
    if(dp->soe_file==NULL)
    {
        TRACE_DEBUG("ERROR:sram_binchg_file is NULL!\n");
        return -1;
    }
    dp->soe_rpt_addr_gs = dp->soe_file->header.rpt_addr;

    //trip
    dp->trip_file = (EVENT_FILE *)sramFileGetContent("evtTrip.rpt");
    if(dp->trip_file==NULL)
    {
        printf("ERROR:sram_trip_file_file is NULL!\n");
        return -1;
    }
    dp->trip_rpt_addr_gs = dp->trip_file->header.rpt_addr;

    //self
    dp->self_file = (EVENT_FILE *)sramFileGetContent("evtSelf.rpt");
    if(dp->self_file==NULL)
    {
        printf("ERROR:sram_self_file is NULL!\n");
        return -1;
    }
    dp->self_rpt_addr_gs = dp->self_file->header.rpt_addr;

    if(!dp->fp)
    {
        dp->fp = fopen("/home/wave/s101.log", "a");
        if(dp->fp)
        {
            log_add_fp(dp->fp, LOG_WARN);
        }
    }

    if(newThread(0,40,runModDataManage_60870,dp))
    {
        TRACE_DEBUG("runModDataManage_60870 newThread failed");
        return -1;
    }
#if 0
    MOD_DATAMANAGE_60870  *dp = &g_MOD_DATAMANAGE_60870;
    int i,ret,grp;//,cnt1=0,cnt2=0,cnt3=0;
    //float std_i,std_u,std_p;

    memset(dp,0,sizeof(MOD_DATAMANAGE_60870));

//    num = countItemsInTbl_CFG(NAME_TBL_CFG_DEV_INST);
//    dp->num_obj_msg = num * MAX_MSG_NUM_PER_DEV;
//    if(dp->num_obj_msg > 0)
//    {
//        dp->obj_msg = calloc(dp->num_obj_msg,sizeof(OBJ_DATA));
//        for(i=0; i<dp->num_obj_msg; i++)
//        {
//            dp->obj_msg[i].val = newVar_I(0);
//            dp->obj_msg[i].fc  = FC_MSG;
//            dp->obj_msg[i].dt  = DT_UINT32;
//        }
//        ret = selectItemsFromDevInstTblByNum(dp->obj_msg,num,MAX_MSG_NUM_PER_DEV);
//        TRACE_DEBUG("60870 num_obj_msg = %d\n",dp->num_obj_msg);
//    }

    dp->num_obj_mx = countItemsInTbl_CFG(NAME_TBL_REFER_UPCOM_MX);
    if(dp->num_obj_mx > 0)
    {
        TRACE_DEBUG("60870 num_obj_mx = %d\n",dp->num_obj_mx);
        dp->obj_mx = calloc(dp->num_obj_mx,sizeof(OBJ_DATA));
        dp->obj_mx_gs = calloc(dp->num_obj_mx,sizeof(OBJ_DATA));
        ret = selectItemsWithSaddrFromReferTblByNum(NAME_TBL_REFER_UPCOM_MX,dp->obj_mx,dp->num_obj_mx);
        memcpy(dp->obj_mx_gs,dp->obj_mx,(dp->num_obj_mx * sizeof(OBJ_DATA)));
        TRACE_DEBUG("MX RT NUM = %d\n",ret);
    }
    dp->num_obj_st = countItemsInTbl_CFG(NAME_TBL_REFER_UPCOM_ST);
    if(dp->num_obj_st > 0)
    {
        TRACE_DEBUG("60870 num_obj_st = %d\n",dp->num_obj_st);
        dp->obj_st = calloc(dp->num_obj_st,sizeof(OBJ_DATA));
        selectItemsWithSaddrFromReferTblByNum(NAME_TBL_REFER_UPCOM_ST,dp->obj_st,dp->num_obj_st);
    }
    dp->num_obj_sg = countItemsInTbl_CFG(NAME_TBL_REFER_UPCOM_SG);
    grp = getSetGrpNo();
    if(dp->num_obj_sg > 0)
    {
        TRACE_DEBUG("60870 num_obj_sg = %d\n",dp->num_obj_sg);
        dp->obj_sg = calloc(dp->num_obj_sg,sizeof(OBJ_SG));
        selectItemsWithSaddrFromSgReferTblByGRP(NAME_TBL_REFER_UPCOM_SG,dp->obj_sg,dp->num_obj_sg,grp);
        //writeLog_Plat(_DEBUG_,"read set end.\n");
    }
    dp->num_obj_co = countItemsInTbl_CFG(NAME_TBL_REFER_UPCOM_CO);
    if(dp->num_obj_co > 0)
    {
        TRACE_DEBUG("60870 num_obj_co = %d\n",dp->num_obj_co);
        dp->obj_co = calloc(dp->num_obj_co,sizeof(OBJ_DATA));
        selectItemsWithSaddrFromReferTblByNum(NAME_TBL_REFER_UPCOM_CO,dp->obj_co,dp->num_obj_co);
    }
    dp->num_obj_ener = countItemsInTbl_CFG(NAME_TBL_REFER_UPCOM_ENER);
    if(dp->num_obj_ener > 0)
    {
        TRACE_DEBUG("60870 num_obj_ener = %d\n",dp->num_obj_ener);
        dp->obj_ener = calloc(dp->num_obj_ener,sizeof(OBJ_DATA));
        selectItemsWithSaddrFromReferTblByNum(NAME_TBL_REFER_UPCOM_ENER,dp->obj_ener,dp->num_obj_ener);
    }

    dp->start_addr_st = getSgByID_8B(0,SG_RUN_NO,SG_RUN_60870_ADDR_ST).ui;
    dp->start_addr_mx = getSgByID_8B(0,SG_RUN_NO,SG_RUN_60870_ADDR_MX).ui;
    dp->start_addr_sg = getSgByID_8B(0,SG_RUN_NO,SG_RUN_60870_ADDR_SG).ui;
    dp->start_addr_co = getSgByID_8B(0,SG_RUN_NO,SG_RUN_60870_ADDR_CO).ui;
    dp->start_addr_ener = getSgByID_8B(0,SG_RUN_NO,SG_RUN_60870_ADDR_ENER).ui;

//    dp->start_addr_sg_dev = START_ADDR_60870_SG_DEV;
//    dp->start_addr_sg_run = START_ADDR_60870_SG_RUN;
//    dp->start_addr_sg_set = START_ADDR_60870_SG_SET;

    for(i=0; i<dp->num_obj_mx; i++)
    {
        dp->obj_mx[i].gin = dp->obj_mx[i].gin + dp->start_addr_mx;
        dp->obj_mx[i].val = newVar(8);
        dp->obj_mx[i].fc  = FC_MX;
    }
    for(i=0; i<dp->num_obj_st; i++)
    {
        dp->obj_st[i].gin = dp->obj_st[i].gin + dp->start_addr_st;
        dp->obj_st[i].val = newVar(8);
        dp->obj_st[i].fc  = FC_ST;
    }
    for(i=0; i<dp->num_obj_sg; i++)
    {
        dp->obj_sg[i].max = newVar(8);
        dp->obj_sg[i].min = newVar(8);
        dp->obj_sg[i].def = newVar(8);
        dp->obj_sg[i].val = newVar(8);
        dp->obj_sg[i].gin = dp->obj_sg[i].gin + dp->start_addr_sg;
        dp->obj_sg[i].fc  = FC_SG;
//        if(dp->obj_sg[i].dev_id == 0)
//        {
//            switch(dp->obj_sg[i].dev_no)
//            {
//            case 0:
//                dp->obj_sg[i].gin = dp->start_addr_sg_dev + cnt1;
//                cnt1 ++;
//                break;
//            case 1:
//                dp->obj_sg[i].gin = dp->start_addr_sg_run + cnt2;
//                cnt2 ++;
//                break;
//            default:
//                dp->obj_sg[i].gin = dp->start_addr_sg_set + cnt3;
//                cnt3 ++;
//                break;
//            }
//        }
    }
    //dp->num_obj_sg_dev = cnt1;
    //dp->num_obj_sg_run = cnt2;
    //dp->num_obj_sg_set = cnt3;

    for(i=0; i<dp->num_obj_co; i++)
    {
        dp->obj_co[i].gin = dp->obj_co[i].gin + dp->start_addr_co;
        dp->obj_co[i].val = newVar(8);
        dp->obj_co[i].fc  = FC_CO;
    }
    for(i=0; i<dp->num_obj_ener; i++)
    {
        dp->obj_ener[i].gin = dp->obj_ener[i].gin + dp->start_addr_ener;
        dp->obj_ener[i].val = newVar(8);
        dp->obj_ener[i].fc  = FC_MX;
    }

    dp->type_mx = getSgByID_8B(0,SG_RUN_NO,SG_RUN_UPCOM_MX_TYPE).uc[0];
    dp->reset_cause = getSgByID_8B(0,SG_RUN_NO,SG_RUN_RESET_CAUSE).uc[0];
    dp->period_check_MX = getSgByID_8B(0,SG_RUN_NO,SG_RUN_PERIOD_CHECK_MX).ui;
    dp->cnt_check_MX = time(NULL);
    TRACE_DEBUG("60870 MX TYPE = %d, reset cause = %d, period check mx = %d\n",dp->type_mx,dp->reset_cause,dp->period_check_MX);

//    std_i = getSgByID_8B(0,SG_RUN_NO,SG_RUN_Un_PRI).f;
//    std_u = getSgByID_8B(0,SG_RUN_NO,SG_RUN_In_PRI).f;
//    std_p = std_i * std_u;
//    dp->dead_zone[DEAD_ZONE_I] = std_i * getSgByID_8B(0,SG_OTHER_NO,SG_OTHER_DEAD_ZONE_I).f * 0.01;
//    dp->dead_zone[DEAD_ZONE_U_AC] = std_u * getSgByID_8B(0,SG_OTHER_NO,SG_OTHER_DEAD_ZONE_U_AC).f * 0.01;
//    dp->dead_zone[DEAD_ZONE_POWER] = std_p * getSgByID_8B(0,SG_OTHER_NO,SG_OTHER_DEAD_ZONE_POWER).f * 0.01;
//    dp->dead_zone[DEAD_ZONE_U_DC] = 5 * getSgByID_8B(0,SG_OTHER_NO,SG_OTHER_DEAD_ZONE_U_DC).f * 0.01;
//    dp->dead_zone[DEAD_ZONE_FREQ] = 50 * getSgByID_8B(0,SG_OTHER_NO,SG_OTHER_DEAD_ZONE_FREQ).f * 0.01;
//    dp->dead_zone[DEAD_ZONE_COS] = getSgByID_8B(0,SG_OTHER_NO,SG_OTHER_DEAD_ZONE_COS).f * 0.01;
//    TRACE_DEBUG("60870 DEAD_ZONE: \n");
//    for(i=0; i<MAX_DEAD_ZONE_NUM; i++)
//    {
//        TRACE_DEBUG("*** 01: %f\n",dp->dead_zone[i]);
//    }
    //ret = selectItemsFromRtTblByNum(NAME_TBL_RT_MX,dp->obj_mx,dp->num_obj_mx);
    ret = getMultiObjData_hiredis(dp->obj_mx,dp->num_obj_mx);
    TRACE_DEBUG("MX RT NUM = %d\n",ret);
    //ret = selectItemsFromRtTblByNum(NAME_TBL_RT_ST,dp->obj_st,dp->num_obj_st);
    ret = getMultiObjData_hiredis(dp->obj_st,dp->num_obj_st);
    TRACE_DEBUG("ST RT NUM = %d\n",ret);
    //ret = selectItemsFromRtTblByNum(NAME_TBL_RT_CO,dp->obj_co,dp->num_obj_co);
    ret = getMultiObjData_hiredis(dp->obj_co,dp->num_obj_co);
    TRACE_DEBUG("CO RT NUM = %d\n",ret);
    ret = getMultiObjData_hiredis(dp->obj_ener,dp->num_obj_ener);
    TRACE_DEBUG("ENER RT NUM = %d\n",ret);
    //refreshSoe_60870(dp);
#endif
    return ret;
}

UINT8 getResetCause_60870()
{
    return g_MOD_DATAMANAGE_60870.reset_cause;
}

void  setResetCause_60870(UINT8 coi)
{
    //VAL_8B val;
    //val.uc[0] = coi;
    //setSgByID_8B(val,DT_UINT8,0,SG_RUN_NO,SG_RUN_RESET_CAUSE);
}

//void pushEventChgSoeTo60870(ONE_EVENT *event,int num)
//{
//    MOD_DATAMANAGE_60870  *dp = &g_MOD_DATAMANAGE_60870;
//    int i,pt = dp->pt_obj_soe;
//
//    for(i=0; i<num; i++)
//    {
//        dp->obj_soe[pt]    = event[i].obj_st;
//        //TRACE_DEBUG("event chg soe gin = %x val = %d %d\n",dp->obj_soe[pt].gin,dp->obj_soe[pt].val[0],event[i].obj_st.val[0]);
//        pt = (pt + 1) % NUM_OBJ_SOE_60870;
//    }
//
//    dp->pt_obj_soe = pt;
//}

void pushSoeTo60870(OBJ_DATA *soe,int num)
{
    MOD_DATAMANAGE_60870  *dp = &g_MOD_DATAMANAGE_60870;
    int i,pt = dp->pt_obj_soe;

    for(i=0; i<num; i++)
    {
        dp->obj_soe[pt] = soe[i];
        pt = (pt + 1) % NUM_OBJ_SOE_60870;
    }

    dp->pt_obj_soe = pt;
}

void pushEventTo60870(ONE_EVENT *event,int num)
{
    MOD_DATAMANAGE_60870  *dp = &g_MOD_DATAMANAGE_60870;
    int i,pt = dp->pt_obj_event;

    for(i=0; i<num; i++)
    {
        dp->obj_event[pt] = event[i];
        TRACE_DEBUG("104 get event st num = %d mx num = %d\n",dp->obj_event[pt].num_trip,dp->obj_event[pt].num_fault);
        pt = (pt + 1) % NUM_OBJ_EVENT_60870;
    }

    dp->pt_obj_event = pt;
}

void refreshOtherSoe_60870(MOD_DATAMANAGE_60870  *dp)
{
    VAL_4B val;
    int i;
    for(i=0; i<dp->st_refer_table->num; i++)
    {
        if(dp->obj_allst[i].table==255)
        {
        	getInVarVal(dp->obj_allst[i].ptr);
			val.uc[0] = dp->obj_allst[i].ptr->value.c_value;
			if(val.uc[0] != dp->obj_allst[i].val.uc[0])
			{
                dp->obj_allst[i].val.uc[0] = val.uc[0];
                getSysTime(&(dp->obj_allst[i].t));
                dp->obj_soe[dp->pt_obj_soe] = dp->obj_allst[i];
				dp->pt_obj_soe ++;
                if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->pt_obj_soe = 0;
                }
                dp->num_obj_soe ++;
                if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->num_obj_soe = NUM_OBJ_SOE_60870;
                }

			}
        }
    }
}

void refreshSoe_60870(MOD_DATAMANAGE_60870  *dp)
{
    EVENT_CONTENT *content;
    UINT16 idx;
    int i;
    time_t tt;
    struct timeval mstime;

    //判断质量位
    for(i = 0; i < dp->st_refer_table->num; i++)
    {
        dp->obj_allst[i].cause = 0;
        if(dp->obj_allst[i].quality_ptr != NULL)
        {
            getInVarVal(dp->obj_allst[i].quality_ptr);
            //<=1确保质量位是有效的
            // TRACE_DEBUG("%d %d, ", dp->obj_allst[i].quality_ptr->value.c_value, dp->obj_allst[i].save_quality);
            if((dp->obj_allst[i].quality_ptr->value.c_value <= 1)&&
                (dp->obj_allst[i].quality_ptr->value.c_value != dp->obj_allst[i].save_quality))
            {
                dp->obj_allst[i].save_quality = dp->obj_allst[i].quality_ptr->value.c_value; 
                getInVarVal(dp->obj_allst[i].ptr);
                dp->obj_allst[i].val.uc[0] = dp->obj_allst[i].ptr->value.c_value;
                time(&tt);
                gettimeofday(&mstime, NULL);
                getTimeByUTC(&(dp->obj_allst[i].t),tt);
                dp->obj_allst[i].t.ms = mstime.tv_usec / 1000;
                dp->obj_allst[i].cause = 1;
                dp->obj_soe[dp->pt_obj_soe] = dp->obj_allst[i];
                printf("gin=%04x dt=%d gin=%04x dt=%d val=%d\n",dp->obj_allst[i].gin,dp->obj_allst[i].dt,dp->obj_soe[dp->pt_obj_soe].gin,dp->obj_soe[dp->pt_obj_soe].dt,dp->obj_soe[i].val.uc[0]);
                dp->pt_obj_soe ++;
                if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->pt_obj_soe = 0;
                }
                dp->num_obj_soe ++;
                if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->num_obj_soe = NUM_OBJ_SOE_60870;
                }
            }
        }
    }


    while(dp->soe_rpt_addr_gs != dp->soe_file->header.rpt_addr)
    {
        
        content = &(dp->soe_file->content[dp->soe_rpt_addr_gs]);
        idx = content->item_index;
        /*
           printf("soe_rpt_addr_gs =%d rpt_addr=%d item_num=%d rpt_gate=%d  rpt_num=%d  rpt_gate_all=%d rpt_item_no=%d  rpt_nof_no=%d nof=%d \n",
               dp->soe_rpt_addr_gs,
               dp->soe_file->header.rpt_addr,
               dp->soe_file->header.item_num,
               dp->soe_file->header.rpt_gate,
               dp->soe_file->header.rpt_num,
               dp->soe_file->header.rpt_gate_all,
               dp->soe_file->header.rpt_item_no,
               dp->soe_file->header.rpt_nof_no,
               dp->soe_file->header.nof);
        */
        for(i=0; i<dp->st_refer_table->num; i++)
        {
            if((dp->obj_allst[i].table==2) &&(dp->obj_allst[i].item_no==idx))
            {
                if(dp->obj_allst[i].quality_ptr != NULL)
                {
                    getInVarVal(dp->obj_allst[i].quality_ptr);
                    //质量位信号不为1,不判突变
                    if(dp->obj_allst[i].quality_ptr->value.c_value != 1)
                        continue;
                }
                if(dp->obj_allst[i].cause == 1) continue;

                dp->obj_allst[i].val.uc[0] = content->value;
                getTimeByUTC(&(dp->obj_allst[i].t),content->rpt_time_s);
                dp->obj_allst[i].t.ms = content->rpt_time_ms;
                dp->obj_soe[dp->pt_obj_soe] = dp->obj_allst[i];
                //printf("soe gin=%04x dt=%d gin=%04x dt=%d val=%d\n",dp->obj_allst[i].gin, dp->obj_allst[i].dt,  dp->obj_soe[dp->pt_obj_soe].gin,dp->obj_soe[dp->pt_obj_soe].dt,dp->obj_allst[i].val.uc[0]);
                dp->pt_obj_soe ++;
                if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->pt_obj_soe = 0;
                }
                dp->num_obj_soe ++;
                if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->num_obj_soe = NUM_OBJ_SOE_60870;
                }
            }
        }
        dp->soe_rpt_addr_gs = dp->soe_rpt_addr_gs + 1;
        if(dp->soe_rpt_addr_gs >= dp->soe_file->header.rpt_num)
        {
            dp->soe_rpt_addr_gs = 0;
        }
    }

    while(dp->trip_rpt_addr_gs != dp->trip_file->header.rpt_addr)
    {
        //???trip
        content = &(dp->trip_file->content[dp->trip_rpt_addr_gs]);
        idx = content->item_index;

        /*
        printf("trip_rpt_addr_gs =%d rpt_addr=%d item_num=%d rpt_gate=%d  rpt_num=%d  rpt_gate_all=%d rpt_item_no=%d  rpt_nof_no=%d nof=%d \n",
               dp->trip_rpt_addr_gs,
               dp->trip_file->header.rpt_addr,
               dp->trip_file->header.item_num,
               dp->trip_file->header.rpt_gate,
               dp->trip_file->header.rpt_num,
               dp->trip_file->header.rpt_gate_all,
               dp->trip_file->header.rpt_item_no,
               dp->trip_file->header.rpt_nof_no,
               dp->trip_file->header.nof);
        */

        //??????
        for(i=0; i<dp->st_refer_table->num; i++)
        {
            if((dp->obj_allst[i].table==1) &&(dp->obj_allst[i].item_no==idx))
            {
                if(dp->obj_allst[i].quality_ptr != NULL)
                {
                    getInVarVal(dp->obj_allst[i].quality_ptr);
                    //质量位信号不为1,不判突变
                    if(dp->obj_allst[i].quality_ptr->value.c_value != 1)
                        continue;
                }
                if(dp->obj_allst[i].cause == 1) continue;

                dp->obj_allst[i].val.uc[0] = content->value;
                getTimeByUTC(&(dp->obj_allst[i].t),content->rpt_time_s);
                dp->obj_allst[i].t.ms = content->rpt_time_ms;
                dp->obj_soe[dp->pt_obj_soe] = dp->obj_allst[i];
                //printf("trip gin=%04x dt=%d gin=%04x dt=%d val=%d\n",dp->obj_allst[i].gin, dp->obj_allst[i].dt,  dp->obj_soe[dp->pt_obj_soe].gin,dp->obj_soe[dp->pt_obj_soe].dt,dp->obj_allst[i].val.uc[0]);
                dp->pt_obj_soe ++;
                if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->pt_obj_soe = 0;
                }
                dp->num_obj_soe ++;
                if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->num_obj_soe = NUM_OBJ_SOE_60870;
                }


            }


        }

        //??????????
        dp->trip_rpt_addr_gs = dp->trip_rpt_addr_gs + 1;
        if(dp->trip_rpt_addr_gs >= dp->trip_file->header.rpt_num)
        {
            dp->trip_rpt_addr_gs = 0;
        }


    }

    /*?????*/
    while(dp->self_rpt_addr_gs != dp->self_file->header.rpt_addr)
    {
        //???self
        content = &(dp->self_file->content[dp->self_rpt_addr_gs]);
        idx = content->item_index;
        /*
         printf("self_rpt_addr_gs =%d rpt_addr=%d item_num=%d rpt_gate=%d  rpt_num=%d  rpt_gate_all=%d rpt_item_no=%d  rpt_nof_no=%d nof=%d \n",
               dp->self_rpt_addr_gs,
               dp->self_file->header.rpt_addr,
               dp->self_file->header.item_num,
               dp->self_file->header.rpt_gate,
               dp->self_file->header.rpt_num,
               dp->self_file->header.rpt_gate_all,
               dp->self_file->header.rpt_item_no,
               dp->self_file->header.rpt_nof_no,
               dp->self_file->header.nof);
        */

        //??????
        for(i=0; i<dp->st_refer_table->num; i++)
        {
            if((dp->obj_allst[i].table==3) &&(dp->obj_allst[i].item_no==idx))
            {
                if(dp->obj_allst[i].quality_ptr != NULL)
                {
                    getInVarVal(dp->obj_allst[i].quality_ptr);
                    //质量位信号不为1,不判突变
                    if(dp->obj_allst[i].quality_ptr->value.c_value != 1)
                        continue;
                }
                if(dp->obj_allst[i].cause == 1) continue;

                dp->obj_allst[i].val.uc[0] = content->value;
                getTimeByUTC(&(dp->obj_allst[i].t),content->rpt_time_s);
                dp->obj_allst[i].t.ms = content->rpt_time_ms;
                dp->obj_soe[dp->pt_obj_soe] = dp->obj_allst[i];

                //printf("self gin=%04x dt=%d gin=%04x dt=%d val=%d\n",dp->obj_allst[i].gin, dp->obj_allst[i].dt,  dp->obj_soe[dp->pt_obj_soe].gin,dp->obj_soe[dp->pt_obj_soe].dt,dp->obj_allst[i].val.uc[0]);
                dp->pt_obj_soe ++;
                if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->pt_obj_soe = 0;
                }
                dp->num_obj_soe ++;
                if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
                {
                    dp->num_obj_soe = NUM_OBJ_SOE_60870;
                }
            }

        }
        //??????????
        dp->self_rpt_addr_gs = dp->self_rpt_addr_gs + 1;
        if(dp->self_rpt_addr_gs >= dp->self_file->header.rpt_num)
        {
            dp->self_rpt_addr_gs = 0;
        }
    }
}


// void refreshSoe_60870(MOD_DATAMANAGE_60870  *dp)
// {
//     EVENT_CONTENT *content;
//     UINT16 idx;

//     while(dp->soe_rpt_addr_gs != dp->soe_file->header.rpt_addr)
//     {
//         TRACE_DEBUG("soe_rpt_addr_gs = %d rpt_addr = %d",dp->soe_rpt_addr_gs, dp->soe_file->header.rpt_addr);
//         TRACE_DEBUG("have SOE");
//         content = &(dp->soe_file->content[dp->soe_rpt_addr_gs]);
//         idx = content->item_index;
//         TRACE_DEBUG("idx = %d  num_obj_st = %d  rpt_num = %d ", idx, dp->num_obj_st, dp->soe_file->header.rpt_num);
//         if(idx < 0 || idx >= dp->num_obj_st)
//         {
//             dp->soe_rpt_addr_gs = dp->soe_rpt_addr_gs + 1;
//             if(dp->soe_rpt_addr_gs >= dp->soe_file->header.rpt_num)
//             {
//                 dp->soe_rpt_addr_gs = 0;
//             }
//             continue;
//         }

//         int i;
//         TRACE_DEBUG("dp->st_refer_table->num = %d" ,dp->st_refer_table->num);
//         for ( i = 0; i < dp->st_refer_table->num; i++)
//         {
//             if((idx == dp->obj_st[i].item_no) && (dp->obj_st[i].table == 2))
//             {
//                 TRACE_DEBUG("idx = %d  item_no = %d", idx, dp->obj_st[i].item_no);
//                 dp->obj_st[i].val.uc[0] = content->value;
//                 getTimeByUTC(&(dp->obj_st[i].t),content->rpt_time_s);
//                 dp->obj_st[i].t.ms = content->rpt_time_ms;
//                 dp->obj_soe[dp->pt_obj_soe] = dp->obj_st[i];
//                 TRACE_DEBUG("gin=%04x dt=%d gin=%04x dt=%d val=%d\n",dp->obj_st[i].gin, dp->obj_st[i].dt,  dp->obj_soe[dp->pt_obj_soe].gin,dp->obj_soe[dp->pt_obj_soe].dt,dp->obj_st[i].val.uc[0]);
//                 dp->pt_obj_soe ++;
//                 if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
//                 {
//                     dp->pt_obj_soe = 0;
//                 }
//                 dp->num_obj_soe ++;
//                 if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
//                 {
//                     dp->num_obj_soe = NUM_OBJ_SOE_60870;
//                 }
//             }
//         }
//         // dp->obj_cfg_soe[idx].val.uc[0] = content->value;
//         // getTimeByUTC(&(dp->obj_cfg_soe[idx].t),content->rpt_time_s);
//         // dp->obj_cfg_soe[idx].t.ms = content->rpt_time_ms;
//         // dp->obj_soe[dp->pt_obj_soe] = dp->obj_cfg_soe[idx];

//         // dp->pt_obj_soe ++;
//         // if(dp->pt_obj_soe >= NUM_OBJ_SOE_60870)
//         // {
//         //     dp->pt_obj_soe = 0;
//         // }
//         // dp->num_obj_soe ++;
//         // if(dp->num_obj_soe >= NUM_OBJ_SOE_60870)
//         // {
//         //     dp->num_obj_soe = NUM_OBJ_SOE_60870;
//         // }
//         //??????????
//         dp->soe_rpt_addr_gs = dp->soe_rpt_addr_gs + 1;
//         if(dp->soe_rpt_addr_gs >= dp->soe_file->header.rpt_num)
//         {
//             dp->soe_rpt_addr_gs = 0;
//         }
//     }

// }

void getObjTimeFromString(OBJ_TIME *obj,char *str)
{
    //year
    obj->year = (str[0] - 0x30) * 1000 + (str[1] - 0x30) * 100 + (str[2] - 0x30) * 10 + (str[3] - 0x30);
    obj->mon = (str[5] - 0x30) * 10 + (str[6] - 0x30);
    obj->day = (str[8] - 0x30) * 10 + (str[9] - 0x30);
    obj->hour = (str[11] - 0x30) * 10 + (str[12] - 0x30);
    obj->min = (str[14] - 0x30) * 10 + (str[15] - 0x30);
    obj->sec = (str[17] - 0x30) * 10 + (str[18] - 0x30);
    obj->ms = (str[20] - 0x30) * 100 + (str[21] - 0x30) * 10 + (str[22] - 0x30);
}

int getMsFromString(char *str)
{
    int ms;
    ms = (str[0] - 0x30) * 1000 + (str[1] - 0x30) * 100 + (str[2] - 0x30) * 10 + (str[3] - 0x30);
    return ms;
}

//
void refreshEvent_60870(MOD_DATAMANAGE_60870  *dp)
{
    WAVE_CONTENT *p_wave_content;
    ONE_EVENT one_event;
    UINT16 wave_addr;
    int i,idx,ms,sum,utc,ret=0,cnt=0;
    OBJ_TIME tm;
    //faultInfoFromHDR(,,,NULL,NULL,0,DTI_COMMON,FIPF_COMMON);
    while(dp->wave_addr_gs != dp->sram_wave_file->header.wave_addr)
    {
        wave_addr = dp->wave_addr_gs;
        p_wave_content = &(dp->sram_wave_file->content[wave_addr]);

        faultInfoFromHDR(p_wave_content->wave_file_name,dp->hdr_trip_info,dp->hdr_fault_info,NULL,NULL,0,DTI_COMMON,FIPF_COMMON);

        getObjTimeFromString(&tm,dp->hdr_trip_info->fault_start_time);

        if(dp->hdr_trip_info->item_num > MAX_TRIP_ITEM)
        {
            one_event.num_trip = MAX_TRIP_ITEM;
        }
        else
        {
            one_event.num_trip = dp->hdr_trip_info->item_num;
        }
        if(dp->hdr_fault_info->item_num > MAX_FAULT_INFO)
        {
            one_event.num_fault = MAX_FAULT_INFO;
        }
        else
        {
            one_event.num_fault = dp->hdr_fault_info->item_num;
        }
        cnt = 0;
        for(i=0; i<one_event.num_trip; i++)
        {
            idx = dp->hdr_trip_info->items[i].idx;
            if(idx >= dp->num_obj_cfg_trip || idx < 0)
            {
                ret = -1;
                break;
            }
            if(dp->obj_cfg_trip[idx].gin < 0)
            {
                continue;
            }
            one_event.array_trip[cnt] = dp->obj_cfg_trip[idx];
            one_event.array_trip[cnt].val.uc[0] = atoi(dp->hdr_trip_info->items[i].value);
            one_event.array_trip[cnt].q.ui = 0;
            ms = getMsFromString(dp->hdr_trip_info->items[i].time);
            sum = ms + tm.ms;
            if(sum >= 1000)
            {
                utc = getUTCByTime(&tm);
                utc += (sum / 1000);
                getTimeByUTC(&tm,utc);
                tm.ms = sum %1000;
            }
            else
            {
                tm.ms = sum;
            }
            one_event.array_trip[cnt].t = tm;//dp->hdr_trip_info->items[i].time;
            TRACE_DEBUG("event trip addr = %x, val = %d, time = ",one_event.array_trip[cnt].gin,one_event.array_trip[cnt].val.uc[0]);
            showTime(&tm);
            TRACE_DEBUG("\n");
            cnt ++;
        }
        if(cnt == 0)
        {
            continue;
        }
        one_event.num_trip = cnt;
        cnt = 0;
        for(i=0; i<one_event.num_fault; i++)
        {
            idx = dp->hdr_fault_info->items[i].ref_index;
            if(idx >= dp->num_obj_cfg_fault || idx < 0)
            {
                ret = -1;
                break;
            }
            if(dp->obj_cfg_fault[idx].gin < 0)
            {
                continue;
            }
            one_event.array_fault[cnt] = dp->obj_cfg_fault[idx];
            one_event.array_fault[cnt].val.f = atof(dp->hdr_fault_info->items[i].value);
            one_event.array_fault[cnt].q.ui = 0;
            //one_event.array_fault[cnt].t = 0;//dp->hdr_fault_info->items[i].time;
            TRACE_DEBUG("event fault addr = %x, val = %d\n",one_event.array_fault[cnt].gin,one_event.array_fault[cnt].val.f);
            cnt ++;
        }
        if(ret == 0)
        {
            pushEventTo60870(&one_event,1);
        }
        else
        {
            ret = 0;
        }

        dp->wave_addr_gs = (dp->wave_addr_gs + 1) % dp->sram_wave_file->header.wave_num;
    }
}


double formatShowValue(SIGNAL_VALUE *in_ptr, DESCRIPTION *desc_ptr)
{
    int    is_double_value=1,is_unsigned=0;
    double local_double_value=0, ret_val;
    long   local_long_value=0;
    

    if(desc_ptr->is_unsigned) is_unsigned=1;
    else if(strchr(desc_ptr->format,'u') != NULL) is_unsigned=1;

    if(desc_ptr->type == FLOAT_TYPE)
    {
        if(desc_ptr->config.d_float.prm > 1e-3)
            local_double_value = (in_ptr->value.f_value * desc_ptr->config.d_float.norm) / desc_ptr->config.d_float.prm;
        else
            local_double_value = in_ptr->value.f_value;
    }
    else if(desc_ptr->type == INT32_TYPE)
    {
        local_long_value = in_ptr->value.l_value;
        if(desc_ptr->config.d_float.prm > 1e-3)
        {
            if(is_unsigned) local_double_value = ((Uint32)local_long_value * desc_ptr->config.d_float.norm) / desc_ptr->config.d_float.prm;
            else local_double_value = ((int32)local_long_value * desc_ptr->config.d_float.norm) / desc_ptr->config.d_float.prm;
        }
        else
        {
            is_double_value=0;
        }
    }
    else if(desc_ptr->type == INT16_TYPE)
    {
        if(is_unsigned) local_long_value = (Uint16)(in_ptr->value.i_value);
        else local_long_value = (int16)(in_ptr->value.i_value);
        if(desc_ptr->config.d_float.prm > 1e-3)
            local_double_value = (local_long_value * desc_ptr->config.d_float.norm) / desc_ptr->config.d_float.prm;
        else is_double_value=0;
    }
    else if((desc_ptr->type == INT8_TYPE) || (desc_ptr->type == SOE_TYPE))
    {
        if(is_unsigned) local_long_value = (Uint8)(in_ptr->value.c_value);
        else local_long_value = (int8)(in_ptr->value.c_value);
        if(desc_ptr->config.d_float.prm > 1e-3)
            local_double_value = (local_long_value * desc_ptr->config.d_float.norm) / desc_ptr->config.d_float.prm;
        else is_double_value=0;
    }
    else if(desc_ptr->type == BITS_TYPE)
    {
        local_long_value = (in_ptr->value.c_value) & 0x01;
        is_double_value=0;
    }
    else if(desc_ptr->type == NET_ADDR_TYPE)
    {
        local_long_value = in_ptr->value.l_value;
        is_double_value=0;
    }
    else 
    {
        local_double_value =  0;
    }
    if(is_double_value)
    {
        ret_val = local_double_value;
    }
    else
    {
        ret_val = local_long_value;
    }
    return ret_val;
}

void  refreshMx_60870(MOD_DATAMANAGE_60870  *dp)
{
    int ret,i,j=0,cnt=0;
    VAL_4B   val,val_abs;
    float dead_zone=0;

    //float dead_zone=0,val;
    //VAL_8B  mx_tmp[NUM_OBJ_DATA_60870];

    j = dp->pt_obj_mx_chg;
    if(local_sys_sec - dp->cnt_check_MX > dp->period_check_MX)  
    {
        dp->cnt_check_MX = local_sys_sec;  

        ret = dp->num_obj_mx;
        for(i=0; i<ret; i++)
        {   
            dp->obj_mx[i].cause = 0;
            if(dp->obj_mx[i].deadzone == 0)
            {
                //判断质量位是否变化
                if(dp->obj_mx[i].quality_ptr != NULL)
                {
                    getInVarVal(dp->obj_mx[i].quality_ptr);
                    //<=1确保质量位是有效的
                    if((dp->obj_mx[i].quality_ptr->value.c_value <= 1)&&
                        (dp->obj_mx[i].quality_ptr->value.c_value != dp->obj_mx[i].save_quality))
                    {
                        TRACE_DEBUG("MX %d: quality = %d %d\n",i,dp->obj_mx[i].quality_ptr->value.c_value,dp->obj_mx[i].save_quality);
                        dp->obj_mx[i].save_quality = dp->obj_mx[i].quality_ptr->value.c_value;
                        getInVarVal(dp->obj_mx[i].ptr);
			            val.f = formatShowValue(dp->obj_mx[i].ptr, dp->obj_mx[i].desc); 
                        val.f = val.f * dp->obj_mx[i].coef;                
                        dp->obj_mx[i].val.f = val.f;
                        dp->obj_mx[i].cause = 1; //质量位突变
                        dp->obj_mx_chg[j] = dp->obj_mx[i];
                        dp->obj_mx_chg[j].dt_index = i;
                        j = (j + 1) % NUM_OBJ_DATA_60870;
                        cnt ++;
                    }
                }
                continue;
            }
            if(dp->obj_mx[i].quality_ptr != NULL)
            {
                getInVarVal(dp->obj_mx[i].quality_ptr);
                if((dp->obj_mx[i].quality_ptr->value.c_value <= 1)&& 
                    (dp->obj_mx[i].quality_ptr->value.c_value != dp->obj_mx[i].save_quality))
                {
                    TRACE_DEBUG("MX %d: quality = %d %d\n",i,dp->obj_mx[i].quality_ptr->value.c_value,dp->obj_mx[i].save_quality);
                    dp->obj_mx[i].save_quality = dp->obj_mx[i].quality_ptr->value.c_value;
                    getInVarVal(dp->obj_mx[i].ptr);
		            val.f = formatShowValue(dp->obj_mx[i].ptr, dp->obj_mx[i].desc); 
                    val.f = val.f * dp->obj_mx[i].coef;                
                    dp->obj_mx[i].val.f = val.f;
                    dp->obj_mx[i].cause = 1; //质量位突变
                    dp->obj_mx_chg[j] = dp->obj_mx[i];
                    dp->obj_mx_chg[j].dt_index = i;
                    j = (j + 1) % NUM_OBJ_DATA_60870;
                    cnt ++;
                    continue;
                }
                //质量位不正常，不判断死区
                if(dp->obj_mx[i].quality_ptr->value.c_value != 1)
                    continue;
            }
            getInVarVal(dp->obj_mx[i].ptr);
			val.f = formatShowValue(dp->obj_mx[i].ptr, dp->obj_mx[i].desc);
	                    
            val.f = val.f * dp->obj_mx[i].coef;
            val_abs.f = fabs(val.f - dp->obj_mx[i].val.f);

            ///比较死区 修改为额定百分比,额定不配的话，直接取引用表中的配置
			if(fabs(dp->obj_mx[i].desc->config.d_float.norm) < 1e-6)
				dead_zone = dp->obj_mx[i].deadzone;
			else
				dead_zone = dp->obj_mx[i].desc->config.d_float.norm * dp->obj_mx[i].deadzone;
			 
            if(val_abs.f >= dead_zone)
            {
                dp->obj_mx[i].val.f = val.f;
                dp->obj_mx_chg[j] = dp->obj_mx[i];
                j = (j + 1) % NUM_OBJ_DATA_60870;
                cnt ++;
            }

#if 0
            if(dp->obj_mx[i].dt == DT_FLOAT32)
            {
                if(dp->obj_mx[i].desc->config.d_float.prm)
                {
                    // TRACE_DEBUG("real val = %f", dp->obj_mx[i].ptr->value.f_value);
                    val.f = dp->obj_mx[i].ptr->value.f_value * dp->obj_mx[i].desc->config.d_float.norm / dp->obj_mx[i].desc->config.d_float.prm;
                    val_abs.f = fabs((val.f * dp->obj_mx[i].coef) - (dp->obj_mx[i].val.f * dp->obj_mx[i].coef));      //???????

                    // TRACE_DEBUG("MX %d: new = %f, old = %f, norm = %f, prm = %f,\n  ",i,
                    //                                                                 val.f,
                    //                                                                 dp->obj_mx[i].val.f,dp->obj_mx[i].desc->config.d_float.norm,
                    //                                                                 dp->obj_mx[i].desc->config.d_float.prm);
                    dp->obj_mx[i].val.f = val.f;
                }
                else
                {
                    val.f = dp->obj_mx[i].ptr->value.f_value;
                     val_abs.f = fabs((val.f * dp->obj_mx[i].coef) - (dp->obj_mx[i].val.f * dp->obj_mx[i].coef));      //???????

                    // TRACE_DEBUG("MX %d: new = %f, old = %f\n",i,val.f,dp->obj_mx[i].val.f);
                    dp->obj_mx[i].val.f = val.f;
                }
            }
            else
            {
                if(dp->obj_mx[i].desc->config.d_float.prm)
                {
                    val.ui = (UINT32)(dp->obj_mx[i].ptr->value.l_value * dp->obj_mx[i].desc->config.d_float.norm / dp->obj_mx[i].desc->config.d_float.prm);
                     val_abs.f = fabs((val.f * dp->obj_mx[i].coef) - (dp->obj_mx[i].val.f * dp->obj_mx[i].coef));      //???????

                    // TRACE_DEBUG("MX %d: new = %u, old = %u, norm = %f, prm = %f,\n",i,val.ui,dp->obj_mx[i].val.ui,dp->obj_mx[i].desc->config.d_float.norm,dp->obj_mx[i].desc->config.d_float.prm);

                    dp->obj_mx[i].val.ui = val.ui;
                }
                else
                {
                    val.ui = (UINT32)(dp->obj_mx[i].ptr->value.l_value);
                    val_abs.f = fabs((val.ui * dp->obj_mx[i].coef) - (dp->obj_mx[i].val.ui * dp->obj_mx[i].coef));

                    // TRACE_DEBUG("MX %d: new = %u, old = %u\n",i,val.ui,dp->obj_mx[i].val.ui);
                    dp->obj_mx[i].val.ui = val.ui;
                }
            }

            //val_abs.f * dp->obj_mx[i].coef >= dp->obj_mx[i].deadzone
            // TRACE_DEBUG("deadzone = %f", dp->obj_mx[i].deadzone);
            if(val_abs.f >= dp->obj_mx[i].deadzone)    //????????????
            {
                if(dp->obj_mx[i].dt == DT_FLOAT32)
                {
                    dp->obj_mx[i].val.f = val.f;
                    // TRACE_DEBUG("MX %d gin = 0x%04x val = %f, abs_f %f, dz = %f\n",i,dp->obj_mx[i].gin,dp->obj_mx[i].val.f,val_abs.f,dp->obj_mx[i].deadzone);
                }
                else
                {
                    dp->obj_mx[i].val.ui = val.ui;
                    // TRACE_DEBUG("MX %d gin = 0x%04x val = %u, abs_f %f, dz = %f\n",i,dp->obj_mx[i].gin,dp->obj_mx[i].val.ui,val_abs.f,dp->obj_mx[i].deadzone);
                }
                dp->obj_mx_chg[j] = dp->obj_mx[i];      //????????????????????????????
                j = (j + 1) % NUM_OBJ_DATA_60870;
                cnt ++;
            }
#endif

        }

        dp->pt_obj_mx_chg = j;
        dp->num_obj_mx_chg += cnt;
        if(dp->num_obj_mx_chg > NUM_OBJ_DATA_60870)
        {
            dp->num_obj_mx_chg = NUM_OBJ_DATA_60870;
        }
    }
}

//void refreshData_60870()
//{
//    MOD_DATAMANAGE_60870  *dp = &g_MOD_DATAMANAGE_60870;
//    //selectItemsFromRtTblByNum(NAME_TBL_RT_ST,dp->obj_st,dp->num_obj_st);
////    getMultiObjData_hiredis(dp->obj_st,dp->num_obj_st);
//    //usleep(100000);
//    refreshMx_60870(dp);
//    //usleep(100000);
//    //selectItemsFromRtTblByNum(NAME_TBL_RT_CO,dp->obj_co,dp->num_obj_co);
////    getMultiObjData_hiredis(dp->obj_co,dp->num_obj_co);
//    //usleep(100000);
//    //????soe
//    //refreshSoe_60870(dp);
//    //????event
//    //refreshEvent_60870(dp);
//
//    return;
//}

void initMx_60870(MOD_DATAMANAGE_60870 *dp)
{
    int i;
    VAL_4B   val;
    for(i=0; i<dp->num_obj_mx; i++)
    {
        dp->obj_mx[i].cause = 0;
        //判断质量位是否变化
        if(dp->obj_mx[i].quality_ptr != NULL)
        {
            getInVarVal(dp->obj_mx[i].quality_ptr);
            //<=1确保质量位是有效的
            if(dp->obj_mx[i].quality_ptr->value.c_value <= 1)
            {
                dp->obj_mx[i].save_quality = dp->obj_mx[i].quality_ptr->value.c_value;
            }
        }
        getInVarVal(dp->obj_mx[i].ptr);
        val.f = formatShowValue(dp->obj_mx[i].ptr, dp->obj_mx[i].desc); 
        val.f = val.f * dp->obj_mx[i].coef;                
        dp->obj_mx[i].val.f = val.f;
    }
}

void initSoe_60870(MOD_DATAMANAGE_60870 *dp)
{
    int i;

    //判断质量位
    for(i = 0; i < dp->st_refer_table->num; i++)
    {
        dp->obj_allst[i].cause = 0;
        if(dp->obj_allst[i].quality_ptr != NULL)
        {
            getInVarVal(dp->obj_allst[i].quality_ptr);
            //<=1确保质量位是有效的
            if(dp->obj_allst[i].quality_ptr->value.c_value <= 1)
            {
                dp->obj_allst[i].save_quality = dp->obj_allst[i].quality_ptr->value.c_value; 
            }
        }
        getInVarVal(dp->obj_allst[i].ptr);
        dp->obj_allst[i].val.uc[0] = dp->obj_allst[i].ptr->value.c_value;
    } 
}

void * runModDataManage_60870(void *args)
{
    MOD_DATAMANAGE_60870  *dp = &g_MOD_DATAMANAGE_60870;

    sleep(5);
    initMx_60870(dp);
    initSoe_60870(dp);

    // int i;
    // for ( i = 0; i < dp->st_refer_table->num; i++)
    // {
    //     dp->obj_allst[i].cause = 0;
    //     if(dp->obj_allst[i].quality_ptr != NULL)
    //     {
    //         getInVarVal(dp->obj_allst[i].quality_ptr);
    //         dp->obj_allst[i].save_quality = dp->obj_allst[i].quality_ptr->value.c_value;
    //     }
    // }
    // for ( i = 0; i < dp->num_obj_mx; i++)
    // {
    //     dp->obj_mx[i].cause = 0;
    //     if(dp->obj_mx[i].quality_ptr != NULL)
    //     {
    //         getInVarVal(dp->obj_mx[i].quality_ptr);
    //         dp->obj_mx[i].save_quality = dp->obj_mx[i].quality_ptr->value.c_value;
    //     }
    // }

    while(1)
    {
        refreshSoe_60870(dp);
        refreshMx_60870(dp);
        //refreshEvent_60870(dp);
        refreshOtherSoe_60870(dp);
        usleep(100000);
        pthread_testcancel();
    }

    return NULL;
}

void clearLayerAppState(APP_60870 *dp)
{
    dp->flag_reset = 0x55;
    dp->flag_call_all_init = 0x55;
    dp->obj_rw_file.foid = APDU_FOID_NULL;
    dp->obj_rw_file.fd = -1;
    dp->flag_update = UPDATE_60870_NULL;
    dp->cnt_update = local_sys_sec;//(UINT32)time(NULL);
    dp->flag_connect = FLAG_VISITOR_DISCONNECTED;
}

int initLayerApp_60870(APP_60870 *dp,UINT16 addr_device,STR_ASDU_60870 *str,PFUNC_RECV_ASDU_60870 pfunc_recv,PFUNC_SEND_ASDU_60870 pfunc_send,PFUNC_GET_FLAG_LINK pfunc_get_link_sta,int idx)
{
    dp->addr_device = addr_device;
    dp->idx_visitor = idx;
    dp->p_data      = &g_MOD_DATAMANAGE_60870;
    dp->str_asdu = *str;

    
    dp->flag_init = 0x55;
    clearLayerAppState(dp);
    dp->queue_asdu.pt_in = dp->queue_asdu.pt_out = 0;

    dp->func_recvOneAsdu = pfunc_recv;
    dp->func_sendOneAsdu = pfunc_send;
    dp->func_getLinkSta  = pfunc_get_link_sta;

    int i;
    for(i = 0; i < dp->p_data->num_obj_st; i++)
    {
        dp->soe_invalid_d[i].gin = dp->p_data->obj_st[i].gin;
        dp->soe_invalid_d[i].index1 = dp->p_data->obj_st[i].ddt_index[0];
        dp->soe_invalid_d[i].index2 = dp->p_data->obj_st[i].ddt_index[1];
    }

    // /*IEC62351-5安全扩展初始化*/
    // TRACE_EXCEPTION_PRINT("enable_security_ex = %d", dp->p_data->enable_security_ex);
    // if (dp->p_data->enable_security_ex == 1)
    // {
    //     TRACE_EXCEPTION_PRINT("Enable Security Extension");
    //     dp->security_ex = security_new(dp);
    //     if(NULL == dp->security_ex)
    //     {
    //         TRACE_EXCEPTION_PRINT("new security_ex fail");
    //     }
    //     else
    //     {
    //         TRACE_EXCEPTION_PRINT("new security_ex success");
    //     }
    //     // Security_SetUpdataKey(dp->security_ex, dp->p_data->newUpdateKey, dp->p_data->KWA_algo);
    //     // log_trace("KWA_algo = %d", dp->p_data->KWA_algo);
    //     // SecurityEX_readUpdatekey(dp->layer_app.security_ex, "./updatekey", dp->p_data->KWA_algo);
    //     // SecurityEX_set_asdu_header_parameter(dp->layer_app.str_asdu.len_cot, dp->layer_app.str_asdu.len_com_addr);  
    // }

    if(1)    //dp->p_data->enable_security_ex == 1
    {
        security_init(dp);
    }
    return 0;
}

void dealProcess_AppLayer_60870(APP_60870 *dp)
{
    OBJ_ASDU_60870 asdu = dp->asdu_recv;
    int pt,len;
    UINT32 addr;
    UINT8 cot_flg = 0;

    // pt = dp->str_asdu.pt_com_addr;
    // len = dp->str_asdu.len_com_addr;
    // addr = getUINT32FromUINT8Buff(&(asdu.val[pt]),len);

    // if(addr != dp->addr_device)
    // {
    //     TRACE_DEBUG("60870_%c recv asdu addr is not same. %d %d\n",'A'+dp->idx_visitor,addr,dp->addr_device);
    //     if(((addr == 0xffff) || (addr = 0xff) || (addr == 0xff00)) && (asdu.type == ASDU_TYPE_60870_TEST))
    //     {
    //         asdu.val[pt] = dp->addr_device & 0xff;
    //         asdu.val[pt + 1] = (dp->addr_device / 256 )&0xff;
    //         asdu.priority = APDU_PRIORITY_LINK;
    //         responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_TYPE),&asdu,&(dp->queue_asdu));
    //         return;
    //     }
    //     // asdu.priority = APDU_PRIORITY_LINK;
    //     // responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_ADDR),&asdu,&(dp->queue_asdu));
    // }

#if 1
    if(dp->p_data->enable_security_ex == 1) 
    {
        TRACE_EXCEPTION_PRINT("Security extension processing");
        int ret = Security_handle(dp->security_ex, &asdu, &dp->queue_asdu, dp->flag_call_all_init);
        switch (ret)
        {
        case RET_SELF_PROCESS:
        {
            TRACE_EXCEPTION_PRINT("security module process");
            return;
        }
        case RET_NON_CRITICAL_ASDU:
        case RET_BASE_PROTO_PROCESS:
        {
            TRACE_EXCEPTION_PRINT("Process ASDU using base protocols \n");
            OBJ_ASDU_60870 *pNonKeyASDU = Security_GetNonKeyASDU(dp->security_ex);
            if (pNonKeyASDU == NULL)
            {
                TRACE_EXCEPTION_PRINT("NonKey ASDU ERR");
                return;
            }
            asdu = *pNonKeyASDU;
            break;
        }
        case RET_CHALLENGE_AUTU_PASS:
        case RET_AR_AUTH_PASS:
        {
            TRACE_EXCEPTION_PRINT("The challenge message authentication is passed, and the standard protocol responds.");
            
            OBJ_ASDU_60870 *pChallengeASDU = Security_GetChallengeASDU(dp->security_ex);
            if (pChallengeASDU == NULL)
            {
                TRACE_EXCEPTION_PRINT("Challenge ASDU ERR");
                return;
            }
            asdu = *pChallengeASDU;
            break;
        }
        case RET_DO_NOT_PROCESS:
        {
            TRACE_EXCEPTION_PRINT("Discard message \n");
            return;
        }
        case RET_WAIT_SECURITY_REPLY:
        {
            TRACE_EXCEPTION_PRINT("Waiting for a security response.");
            return;
        }
        default:
            break;
        }
    }
#else

#endif

    TRACE_EXCEPTION_PRINT("Basic Protocol Processing [%d]", asdu.type);
    switch(asdu.type)
    {
    case ASDU_TYPE_60870_CALL_ALL:     
        if(asdu.val[6] != 20) //分组不支持
        {
            cot_flg = 2;
            TRACE_DEBUG("60870_%c recv asdu type is not 20, cot_flg: %d\n",'A'+dp->idx_visitor,cot_flg);
            break;
        }
        // if(g_MOD_DATAMANAGE_60870.gi_busy)
        // {
        //     responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),&asdu,&(dp->queue_asdu));
        //     return;
        // }
        procAsdu100_60870(dp, &(asdu),&(dp->queue_asdu),&(dp->flag_call_all_init),dp->addr_device,&(dp->str_asdu));
        dp->flag_call_all_init = 0xaa;
        dp->recv_gi = 1;
        TRACE_DEBUG("60870_%c flag call all init ok\n",'A'+dp->idx_visitor);
        break;
    // case ASDU_TYPE_60870_COUNTER_CALL: 
    //     procAsdu101_60870(&(asdu),&(dp->queue_asdu),dp->addr_device,&(dp->str_asdu));
    //     break;
    case ASDU_TYPE_60870_TIME_SYNC:   
        procAsdu103_60870(dp, &(asdu),&(dp->queue_asdu),&(dp->str_asdu));
        break;
    case ASDU_TYPE_60870_TEST:          
        procAsdu104_60870(dp, &(asdu),&(dp->queue_asdu),&(dp->str_asdu));
        break;
    // case ASDU_TYPE_60870_RESET_PROG:    
    //     procAsdu105_60870(dp, &(asdu),&(dp->queue_asdu),&(dp->str_asdu));
    //     dp->reset_timestamp = local_sys_sec;   
    //     break;
    case ASDU_TYPE_60870_CMD_SP:       
        procAsdu45_60870(dp, &(asdu),&(dp->queue_asdu),&(dp->obj_ctrl),&(dp->str_asdu));
        break;
    // case ASDU_TYPE_60870_CMD_DP:       
    //     procAsdu46_60870(dp, &(asdu),&(dp->queue_asdu),&(dp->obj_ctrl),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_CHG_SET_GRP:   
    //     procAsdu200_60870(&(asdu),&(dp->queue_asdu),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_READ_SET_GRP:  
    //     procAsdu201_60870(&(asdu),&(dp->queue_asdu),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_READ_SET:      
    //     procAsdu202_60870(&(asdu),&(dp->queue_asdu),dp->addr_device,&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_WRITE_SET:     
    //     procAsdu203_60870(&(asdu),&(dp->queue_asdu),&(dp->obj_rw_sg),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_TRANS_FILES:     
    //     procAsdu210_60870(&(asdu),&(dp->queue_asdu),&(dp->obj_rw_file),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_UPDATE_PROG:     
    //     procAsdu211_60870(&(asdu),&(dp->queue_asdu),&(dp->flag_update),&(dp->obj_rw_file),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_CMD_NORM:   
    //     procAsdu48_60870(&(asdu),&(dp->queue_asdu),&(dp->str_asdu));
    //     break;
    // case ASDU_TYPE_60870_CMD_FLOAT:     
    //     procAsdu50_60870(&(asdu),&(dp->queue_asdu),&(dp->str_asdu));
    //     break;
    default:  
        TRACE_DEBUG("UNKNOWN ASDU TYPE [%d]", asdu.type);                            
        asdu.priority = APDU_PRIORITY_LINK;
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_UNKOWN_TYPE),&asdu,&(dp->queue_asdu));
        break;
    }

    if(cot_flg == 2)
    {
        responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),&asdu,&(dp->queue_asdu));
    } 
}


/**
 * @brief   处理应用层发送队列
 */
void sendProcess_AppLayler_60870(APP_60870 *dp)
{
    int ret = 0;
    int pt,len,pt_tmp;
    UINT32 cot,foid,has_trans;
    
    while(dp->queue_asdu.pt_out != dp->queue_asdu.pt_in)
    {
        TRACE_EXCEPTION_PRINT("send on asdu, idx=%d", dp->idx_visitor);
        pt  = dp->queue_asdu.pt_out;
        ret = dp->func_sendOneAsdu(&(dp->queue_asdu.asdu[pt]),dp->idx_visitor);    
        if(ret == 0)
        {
            break;
        }
        else if(ret < 0)
        {
            //dp->queue_asdu.pt_out = dp->queue_asdu.pt_in = 0;
            break;
        }
        if (dp->p_data->enable_security_ex)
        {
            SecurityEX_getLastSndAasu(dp->security_ex, &(dp->queue_asdu.asdu[pt]));        
            SecurityEX_incTotalSendAsdu(dp->security_ex);
        }

        //TRACE_DEBUG("asdu len =%d apdu len = %d\n",dp->queue_asdu.asdu[pt].len,len);
        dp->queue_asdu.pt_out = (dp->queue_asdu.pt_out + 1) % NUM_ASDU_IN_QUEUE_60870; 

        pt_tmp = dp->str_asdu.pt_cot;
        len = dp->str_asdu.len_cot;
        cot = getUINT32FromUINT8Buff(&(dp->queue_asdu.asdu[pt].val[pt_tmp]),len);   
        
        if(dp->queue_asdu.asdu[pt].type == ASDU_TYPE_60870_RESET_PROG && cot == ASDU_COT_60870_M_ACT_CONFIRM)
        {
            dp->flag_reset = 0xaa;
        }
        //TRACE_DEBUG("ASDU: val[4] = %d, val[13] = %d, update sta = %d.\n",dp->queue_asdu.asdu[pt].val[4],dp->queue_asdu.asdu[pt].val[13],dp->flag_update);

        pt_tmp    = dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr + 1;
        foid      = dp->queue_asdu.asdu[pt].val[pt_tmp];
        pt_tmp    = dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr + 10;
        has_trans = dp->queue_asdu.asdu[pt].val[pt_tmp];
        
        if(dp->queue_asdu.asdu[pt].type == ASDU_TYPE_60870_TRANS_FILES && cot == ASDU_COT_60870_M_ACT_CONFIRM && foid == APDU_FOID_FILE_W_TRANS_CONFIRM && has_trans == 0 && dp->flag_update == UPDATE_60870_TRANS)
        {
            dp->flag_update = UPDATE_60870_TRANS_FIN;
            TRACE_DEBUG("UPDATE FILE RECV FINISHED.\n");
        }
        if(dp->queue_asdu.asdu[pt].type == ASDU_TYPE_60870_UPDATE_PROG && cot == ASDU_COT_60870_M_ACT_CONFIRM && dp->flag_update == UPDATE_60870_EXEC)
        {
            dp->flag_update = UPDATE_60870_NULL;
        }
        usleep(10000);
    }
    return;
}

void eventProcess_60870(APP_60870 *dp)
{
    MOD_DATAMANAGE_60870 *lp  = dp->p_data;
    OBJ_ASDU_60870 asdu;
    //EVENT
    while(dp->pt_event != lp->pt_obj_event)
    {
        asdu = makeAsdu42_60870(1,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_EVENT_FAULT,&(lp->obj_event[dp->pt_event]));
        pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
        dp->pt_event = (dp->pt_event + 1) % NUM_OBJ_EVENT_60870;
    }
}

OBJ_DATA soe_s[NUM_OBJ_SOE_60870];
OBJ_DATA soe_d[NUM_OBJ_SOE_60870];
OBJ_DATA mx_chg[NUM_OBJ_DATA_60870];


/**
 * @brief   
 */
void soeProcess_60870(APP_60870 *dp)
{
    MOD_DATAMANAGE_60870 *lp  = dp->p_data;

    OBJ_ASDU_60870 asdu, asdu1, asdu2;
    int cnt_s,cnt_d,i,j, num,frame_num,mod_val,max_num,obj_num;
    
    //SOE
    cnt_s=0;       
    cnt_d=0;        
    while(dp->pt_soe != lp->pt_obj_soe)
    {
        TRACE_DEBUG("[ SOE ] dt: %d gin: %d ", lp->obj_soe[dp->pt_soe].dt, lp->obj_soe[dp->pt_soe].gin);
        if(lp->obj_soe[dp->pt_soe].dt == DT_BOOL)   /*单点遥信*/
        {
            dp->soe_s[cnt_s++] = lp->obj_soe[dp->pt_soe]; 
            printf("soe_s gin = 0x%x val = %d\n",lp->obj_soe[dp->pt_soe].gin,lp->obj_soe[dp->pt_soe].val);//,soe_s[cnt_s-1].val);
        }
        else       /*双点遥信*/                               
        {
            for(i = 0; i < cnt_d; i++)
            {
                if(lp->obj_soe[dp->pt_soe].gin == dp->soe_d[i].gin) 
                    break;
            }
            if(i == cnt_d)
                dp->soe_d[cnt_d++] = lp->obj_soe[dp->pt_soe];   

            printf("soe_d gin = 0x%x val = %d\n",lp->obj_soe[dp->pt_soe].gin,lp->obj_soe[dp->pt_soe].val);//,soe_s[cnt_s-1].val);
        }
        dp->pt_soe = (dp->pt_soe + 1) % NUM_OBJ_SOE_60870;
    }
    
    if(cnt_d > 0)
    {
        TRACE_DEBUG("cnd_d: %d", cnt_d);
        for(i = 0; i < cnt_d; i++)
        {
            for(j = 0; j < dp->p_data->num_obj_allst; j++)      
            {
                getInVarVal(dp->p_data->obj_allst[j].quality_ptr);
                TRACE_DEBUG("cause: %d qualVal: %d", dp->p_data->obj_allst[j].cause, dp->p_data->obj_allst[j].quality_ptr->value.c_value);
                if(dp->soe_d[i].gin == dp->p_data->obj_allst[j].gin)
                {
                    dp->soe_d[i].ddt_index[0] = j;
                    dp->soe_d[i].ddt_index[1] = dp->p_data->obj_allst[j].dt_index;
                    break;
                }
            }
        }
    }

    if(cnt_d>0)
    {
        TRACE_DEBUG("101S read soe gs pt = %d. cnt_d num: %d\n",dp->pt_soe, cnt_d);
        // insertSoeToFile_60870(&dp->soe_d[0],cnt_d);
        dp->num_soe_d = cnt_d;
        num = cnt_d;
        max_num = MAX_NUM_SOE_ASDU30_NO_SQ;
        frame_num = num / max_num;
        mod_val   = num % max_num;
        if(mod_val != 0)
        {
            frame_num ++;     
        }
        for(i=0; i<frame_num; i++)
        {
            if((i == frame_num-1) && (mod_val != 0))
            {
                obj_num = mod_val;
            }
            else
            {
                obj_num = max_num;
            }
            j = max_num * i;

            TRACE_DEBUG("obj_num: %d", obj_num);
            asdu2 = makeAsdu3_60870(dp, obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(dp->soe_d[j]));
            TRACE_DEBUG("asdu2.len = %d dp->str_asdu.pt_msg = %d  dp->str_asdu.len_msg_addr = %d", 
                                                                                            asdu2.len,
                                                                                            dp->str_asdu.pt_msg,
                                                                                            dp->str_asdu.len_msg_addr
            );
            if(asdu2.len >= (dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr + 3))
            {
                TRACE_DEBUG("asdu2.len:%d(%d)\n", asdu2.len, dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr);
                pushAsduToSendQueue_60870(&asdu2,&(dp->queue_asdu));
            }

            asdu1 = makeAsdu31_60870(dp, obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(dp->soe_d[j]));
            TRACE_DEBUG("asdu1.len = %d dp->str_asdu.pt_msg = %d  dp->str_asdu.len_msg_addr = %d", 
                                                                                                  asdu1.len,
                                                                                                  dp->str_asdu.pt_msg,
                                                                                                  dp->str_asdu.len_msg_addr
            );

            if(asdu1.len >= (dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr + 10))
            {
                printf("asdu1.len:%d(%d)\n", asdu1.len, dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr);
                pushAsduToSendQueue_60870(&asdu1,&(dp->queue_asdu));
            }
        }
    }
    if(cnt_s>0)
    {
        //printf("104S read soe gs pt = %d.\n",dp->pt_soe);
        // insertSoeToFile_60870(&dp->soe_s[0],cnt_s);
        dp->num_soe_s = cnt_s;
        num = cnt_s;
        max_num = MAX_NUM_SOE_ASDU30_NO_SQ;
        frame_num = num / max_num;
        mod_val   = num % max_num;
        if(mod_val != 0)
        {
            frame_num ++;
        }
        for(i=0; i<frame_num; i++)
        {
            if((i == frame_num-1) && (mod_val != 0))
            {
                obj_num = mod_val;
            }
            else
            {
                obj_num = max_num;
            }
            j = max_num * i;
            asdu = makeAsdu1_60870(dp, obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(dp->soe_s[j]));
            if(asdu.len >= (dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr + 3))
            {
                TRACE_DEBUG("asdu.len:%d(%d)\n", asdu.len, dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr);
                pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
            }
            // pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));

            asdu = makeAsdu30_60870(obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(dp->soe_s[j]));
            TRACE_DEBUG("asduLen: %d", asdu.len);
            if(asdu.len >= (dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr + 10))
            {
                TRACE_DEBUG("asdu.len:%d(%d)\n", asdu.len, dp->str_asdu.pt_msg + dp->str_asdu.len_msg_addr);
                pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
            }
            // pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
        }
    }
}

//判断之前双位置无效状态的点是否还是无效状态，如果超时时间到，就把之前的时间加上超时时间上送
void soeProcess_jusge_60870(APP_60870 *dp)
{
    int i;
    struct timeval cur_val, t_val;
    OBJ_ASDU_60870 asdu1, asdu2;
    time_t tt;

    for(i = 0; i < NUM_OBJ_SOE_60870; i++)
    {
        if(dp->soe_invalid_d[i].gin != 0 && 
            (dp->soe_invalid_d[i].dt_val == APDU_DCO_ERR_2|| dp->soe_invalid_d[i].dt_val == APDU_DCO_ERR_1) && 
            dp->soe_invalid_d[i].time.year != 0)
        {
            sys_get_tval(&cur_val);
            // TRACE_DEBUG("cur_val.tv_sec: %d, tv_usec: %d\n", cur_val.tv_sec, cur_val.tv_usec);
            t_val = sys_add_tvalnUs(&dp->soe_invalid_d[i].t_val, dp->p_data->soe_invalid_jtime*1000);
            if(sys_bigger_tval(&cur_val, &t_val))
            {
                tt = getUTCByTime(&dp->soe_invalid_d[i].time);
                tt += dp->p_data->soe_invalid_jtime / 1000;
                getTimeByUTC(&dp->soe_invalid_d[i].ddata.t, tt);
                dp->soe_invalid_d[i].ddata.t.ms = dp->soe_invalid_d[i].time.ms;
                asdu2 = makeAsdu3_soe_60870(1,ASDU_COT_60870_M_SPON,dp->soe_invalid_d[i].common_addr,&(dp->soe_invalid_d[i].asdu_str),APDU_PRIORITY_ST_CHG,&(dp->soe_invalid_d[i].ddata));
                TRACE_DEBUG("asdu2.len:%d(%d)\n", asdu2.len, dp->soe_invalid_d[i].asdu_str.pt_msg + dp->soe_invalid_d[i].asdu_str.len_msg_addr);
                if(asdu2.len >= (dp->soe_invalid_d[i].asdu_str.pt_msg + dp->soe_invalid_d[i].asdu_str.len_msg_addr + 3))
                {
                    if((asdu2.vsq & 0x7f) > 0)
                    {
                        update_GI_DP_Data(dp, &(dp->soe_invalid_d[i].ddata));
                        pushAsduToSendQueue_60870(&asdu2,&(dp->queue_asdu));
                    }
                }

                asdu1 = makeAsdu31_soe_60870(dp, 1,ASDU_COT_60870_M_SPON,dp->soe_invalid_d[i].common_addr,&(dp->soe_invalid_d[i].asdu_str),APDU_PRIORITY_ST_CHG,&(dp->soe_invalid_d[i].ddata));
                TRACE_DEBUG("asdu1.len:%d(%d)\n", asdu1.len, dp->soe_invalid_d[i].asdu_str.pt_msg + dp->soe_invalid_d[i].asdu_str.len_msg_addr);
                if(asdu1.len >= (dp->soe_invalid_d[i].asdu_str.pt_msg + dp->soe_invalid_d[i].asdu_str.len_msg_addr + 10))
                {
                    if((asdu1.vsq & 0x7f) > 0)
                        pushAsduToSendQueue_60870(&asdu1,&(dp->queue_asdu));
                }
                dp->soe_invalid_d[i].time.year = 0;
            }
        }
    }
}

// void soeProcess_60870(APP_60870 *dp)
// {
//     MOD_DATAMANAGE_60870 *lp  = dp->p_data;

//     OBJ_ASDU_60870 asdu;
//     int cnt_s,cnt_d,i,j,num,frame_num,mod_val,max_num,obj_num;
//     //SOE
//     cnt_s=0;
//     cnt_d=0;
    

//     while(dp->pt_soe != lp->pt_obj_soe)
//     {
//         TRACE_DEBUG("dp->pt_soe = %d   lp->pt_obj_soe = %d",dp->pt_soe ,lp->pt_obj_soe);

//         if(lp->obj_soe[dp->pt_soe].dt == DT_BOOL) 
//         {
//             soe_s[cnt_s++] = lp->obj_soe[dp->pt_soe];

//             TRACE_DEBUG("soe_s gin = 0x%x val = %d\n",lp->obj_soe[dp->pt_soe].gin,lp->obj_soe[dp->pt_soe].val);//,soe_s[cnt_s-1].val);
//         }
//         else                             
//         {
//             soe_d[cnt_d++] = lp->obj_soe[dp->pt_soe];
//             TRACE_DEBUG("soe_d gin = 0x%x val = %d\n",lp->obj_soe[dp->pt_soe].gin,lp->obj_soe[dp->pt_soe].val);//,soe_s[cnt_s-1].val);
//         }

//         dp->pt_soe = (dp->pt_soe + 1) % NUM_OBJ_SOE_60870;
//     }

//     if(cnt_d>0)
//     {
//         //TRACE_DEBUG("101S read soe gs pt = %d.\n",dp->pt_soe);
//         //insertSoeToFile_60870(&soe_s[0],cnt_d);
//             //???????????
//         // if(cnt_d > 0)
//         // {
//         //     for(i = 0; i < cnt_d; i++)
//         //     {
//         //         for(j = 0; j < dp->p_data->num_obj_allst; j++)      //??????????????
//         //         {
//         //             if(dp->soe_d[i].gin == dp->p_data->obj_allst[j].gin)
//         //             {
//         //                 dp->soe_d[i].ddt_index[0] = j;
//         //                 dp->soe_d[i].ddt_index[1] = dp->p_data->obj_allst[j].dt_index;
//         //                 break;
//         //             }
//         //         }
//         //     }
//         // }



//         num = cnt_d;
//         max_num = MAX_NUM_SOE_ASDU30_NO_SQ;
//         frame_num = num / max_num;
//         mod_val   = num % max_num;
//         if(mod_val != 0)
//         {
//             frame_num ++;
//         }
//         for(i=0; i<frame_num; i++)
//         {
//             if((i == frame_num-1) && (mod_val != 0))
//             {
//                 obj_num = mod_val;
//             }
//             else
//             {
//                 obj_num = max_num;
//             }
//             j = max_num * i;
//             asdu = makeAsdu31_60870(obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(soe_d[j]));
//             pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
//             asdu = makeAsdu3_60870(obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(soe_d[j]));
//             pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
//         }
//     }
//     if(cnt_s>0)
//     {
//         //TRACE_DEBUG("104S read soe gs pt = %d.\n",dp->pt_soe);
//         //insertSoeToFile_60870(&soe_s[0],cnt_s);

//         num = cnt_s;
//         max_num = MAX_NUM_SOE_ASDU30_NO_SQ;
//         frame_num = num / max_num;
//         mod_val   = num % max_num;
//         if(mod_val != 0)
//         {
//             frame_num ++;
//         }
//         for(i=0; i<frame_num; i++)
//         {
//             if((i == frame_num-1) && (mod_val != 0))
//             {
//                 obj_num = mod_val;
//             }
//             else
//             {
//                 obj_num = max_num;
//             }
//             j = max_num * i;
//             asdu = makeAsdu30_60870(obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(soe_s[j]));
//             pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
//             asdu = makeAsdu1_60870(obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_ST_CHG,&(soe_s[j]));
//             pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
//         }
//     }
// }

void mxChgProcess_60870(APP_60870 *dp)
{
    MOD_DATAMANAGE_60870 *lp  = dp->p_data;

    OBJ_ASDU_60870 asdu;
    int i,j,num,frame_num,mod_val,max_num,obj_num;

    i=0;
    // TRACE_DEBUG("pt_mx_chg = %d  pt_obj_mx_chg = %d", dp->pt_mx_chg, lp->pt_obj_mx_chg);
    while(dp->pt_mx_chg != lp->pt_obj_mx_chg)   
    {
        dp->mx_chg[i++] = lp->obj_mx_chg[dp->pt_mx_chg];
        dp->pt_mx_chg = (dp->pt_mx_chg + 1) % NUM_OBJ_DATA_60870;
    }

    if(i>0)
    {
        dp->num_chg_mx = i;
        num = i;
        if(lp->type_mx == 0)
        {
            max_num = MAX_NUM_MX_ASDU9_NO_SQ;
        }
        else
        {
            max_num = MAX_NUM_MX_ASDU13_NO_SQ;
        }

        frame_num = num / max_num;
        mod_val   = num % max_num;

        if(mod_val != 0)
        {
            frame_num ++;
        }
        // TRACE_DEBUG("frame_num = %d", frame_num);
        for(i=0; i<frame_num; i++)
        {
            if((i == frame_num-1) && (mod_val != 0))
            {
                obj_num = mod_val;
            }
            else
            {
                obj_num = max_num;
            }
            j = max_num * i;

            // TRACE_DEBUG("type_mx [%d]", lp->type_mx);
            if(lp->type_mx == 0)
            {
                asdu = makeAsdu9_60870(obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_MX_CHG,&(dp->mx_chg[j]));
            }
            else
            {
                asdu = makeAsdu13_60870(dp, obj_num,ASDU_COT_60870_M_SPON,dp->addr_device,&(dp->str_asdu),APDU_PRIORITY_MX_CHG,&(dp->mx_chg[j]));
            }
            pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
        }
    }
}

void fileTransProcess_60870(APP_60870 *dp)
{
    int ret,i,left_len;
    OBJ_ASDU_60870 asdu;
    int pt,len;
    UINT32 val;
    char mod,file_buff[MAX_FILE_TRANS_LEN];

    switch(dp->obj_rw_file.foid)
    {
    case APDU_FOID_FILE_R_TRANS: 
        asdu.type    = ASDU_TYPE_60870_TRANS_FILES;
        asdu.vsq     = 1;

        pt  = dp->str_asdu.pt_cot;
        len = dp->str_asdu.len_cot;
        val = ASDU_COT_60870_C_REQUEST;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);
        pt  = dp->str_asdu.pt_com_addr;
        len = dp->str_asdu.len_com_addr;
        val = dp->addr_device;
        pushUINT32ToUINT8Buff(val,&(asdu.val[pt]),len);

        pt  = dp->str_asdu.pt_msg;
        len = dp->str_asdu.len_msg_addr;
        for(i=0; i<len; i++)
        {
            asdu.val[pt++] = 0;
        }
        asdu.val[pt++] = 2; // ?????????????
        asdu.val[pt++] = APDU_FOID_FILE_R_TRANS; // ????????
        asdu.val[pt++] = 0; // ???ID
        asdu.val[pt++] = 0; // ???ID
        asdu.val[pt++] = 0; // ???ID
        asdu.val[pt++] = 0; // ???ID
        asdu.val[pt++] = dp->obj_rw_file.pt_trans.uc[0]; // ?????????
        asdu.val[pt++] = dp->obj_rw_file.pt_trans.uc[1]; // ?????????
        asdu.val[pt++] = dp->obj_rw_file.pt_trans.uc[2]; // ?????????
        asdu.val[pt++] = dp->obj_rw_file.pt_trans.uc[3]; // ?????????
        left_len = dp->obj_rw_file.obj_file.size.ui - dp->obj_rw_file.pt_trans.ui;
        if(left_len > MAX_FILE_TRANS_LEN)
        {
            asdu.val[pt++] = 1; // ???????
            left_len = MAX_FILE_TRANS_LEN;
        }
        else
        {
            asdu.val[pt++] = 0; // ???????
            dp->obj_rw_file.foid = APDU_FOID_NULL;//???????????????
        }
        ///?????
        //????????
        ret = read(dp->obj_rw_file.fd,file_buff,left_len);
        if(ret <= 0)
        {
            dp->obj_rw_file.foid = APDU_FOID_NULL;//???????????????
            close(dp->obj_rw_file.fd);
            dp->obj_rw_file.fd = -1;
            break;
        }
        left_len = ret;
        dp->obj_rw_file.pt_trans.ui += left_len;
        //??????
        if(dp->obj_rw_file.foid == APDU_FOID_NULL)
        {
            close(dp->obj_rw_file.fd);
            dp->obj_rw_file.fd = -1;
        }
        memcpy(&(asdu.val[pt]),file_buff,left_len);
        pt += left_len;
        ///??????????
        mod = 0;
        for(i=0; i<left_len; i++)
        {
            mod += file_buff[i];
        }
        asdu.val[pt++] = mod; // ????????
        asdu.priority   = APDU_PRIORITY_TRANS_FILES;
        asdu.len        = pt + 2;
        pushAsduToSendQueue_60870(&asdu,&(dp->queue_asdu));
        break;
    case APDU_FOID_FILE_W_TRANS:
        if(getPassTimebyUTC(dp->obj_rw_file.time_last) >= 30)
        {
            close(dp->obj_rw_file.fd);
            dp->obj_rw_file.fd = -1;
            dp->obj_rw_file.foid = APDU_FOID_NULL;
            TRACE_DEBUG("Recv file time out.\n");
        }
        break;
    }
}

// void update_GI_Data(APP_60870 *dp)
// {
//     int pt,len, pt_tmp, dnum,i, j;
//     UINT32 cot, gin;
//     UINT8 dval;
//     OBJ_ASDU_60870 *asdu;
// 	pt  = dp->queue_asdu.pt_out;
//     while(pt != dp->queue_asdu.pt_in)
//     {
//         asdu = &(dp->queue_asdu.asdu[pt]);
//         pt_tmp = dp->str_asdu.pt_cot;
//         len = dp->str_asdu.len_cot;
//         cot = getUINT32FromUINT8Buff_Cot(&asdu->val[pt_tmp],len);
//         TRACE_DEBUG("cot = %d\n",cot);
//         if(cot == ASDU_COT_60870_M_INTROGEN)
//         {
//             //只考虑sq=0的情况
//             if((asdu->vsq & 0x80) != 0)break;
//             dnum = asdu->vsq & 0x7f;
//             if(dnum > 0)
//             {
//                 TRACE_DEBUG("type: %d", asdu->type);
//                 if(asdu->type == ASDU_TYPE_60870_SIQ_NO_STAMP)
//                 {
//                     len= dp->str_asdu.len_msg_addr;
//                     for( i = 0; i < dnum; i++)
//                     {
//                         pt_tmp = dp->str_asdu.pt_msg + (len+1) * i;//1是值的长度
//                         gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);
//                         for(j = 0; j < dp->num_soe_s; j++)
//                         {
//                             if(gin == dp->soe_s[j].gin)
//                             {
//                                 //update val
//                                 TRACE_DEBUG("gin = %d, gi_soe_quality = %d\n", gin, dp->soe_s[j].gi_soe_quality);
//                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dp->soe_s[j].gi_soe_quality;
//                                 break;
//                             }
//                         }
//                     }
//                 }
//                 else if(asdu->type == ASDU_TYPE_60870_DIQ_NO_STAMP)
//                 {
//                    len= dp->str_asdu.len_msg_addr;
//                    for( i = 0; i < dnum; i++)
//                    {
//                        pt_tmp = dp->str_asdu.pt_msg + (len+1) * i;//1是值的长度
//                        gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);
//                        for(j = 0; j < dp->num_soe_d; j++)
//                        {
//                            if(gin == dp->soe_d[j].gin)
//                            {
//                                //update val
//                                TRACE_DEBUG("gin = %d, gi_soe_quality = %d\n", gin, dp->soe_d[j].gi_soe_quality);
//                                dval = dp->soe_d[j].gi_soe_quality;
//                                if(((dval & 0x7f) == APDU_DCO_OPEN) || ((dval & 0x7f) == APDU_DCO_CLOSE))
//                                  asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dval;
//                                break;
//                            }
//                        }
//                    }
//                 }
//                 else if(asdu->type == ASDU_TYPE_60870_MEASUER_FLOAT_VAL)
//                 {
//                     len= dp->str_asdu.len_msg_addr;
//                     for( i = 0; i < dnum; i++)
//                     {
//                         pt_tmp = dp->str_asdu.pt_msg + (len+5) * i;//1是值的长度
//                         gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);
//                         for(j = 0; j < dp->num_chg_mx; j++)
//                         {
//                             if(gin == dp->mx_chg[j].gin)
//                             {
//                                 //update val
//                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dp->mx_chg[i].gi_mx_val.uc[0];
//                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+1] = dp->mx_chg[i].gi_mx_val.uc[1];
//                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+2] = dp->mx_chg[i].gi_mx_val.uc[2];
//                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+3] = dp->mx_chg[i].gi_mx_val.uc[3];
//                                 asdu->val[pt_tmp+dp->str_asdu.len_msg_addr+4] = dp->mx_chg[i].gi_soe_quality;
//                                 break;
//                             }
//                         }
//                     }
//                 }
//             }
//         }
//          pt = (pt + 1) % NUM_ASDU_IN_QUEUE_60870;
//     }
// }


void update_GI_DP_Data(APP_60870 *dp, OBJ_DATA *dp_data)
{
    int pt,len, pt_tmp, dnum,i;
    UINT32 cot, gin;
    UINT8 dval;
    OBJ_ASDU_60870 *asdu;
	pt  = dp->queue_asdu.pt_out;
    while(pt != dp->queue_asdu.pt_in)
    {
        asdu = &(dp->queue_asdu.asdu[pt]);
        pt_tmp = dp->str_asdu.pt_cot;
        len = dp->str_asdu.len_cot;
        cot = getUINT32FromUINT8Buff_Cot(&asdu->val[pt_tmp],len);

        if(cot == ASDU_COT_60870_M_INTROGEN)
        {
            //只考虑sq=0的情况
            if((asdu->vsq & 0x80) != 0)break;
            dnum = asdu->vsq & 0x7f;
            if(dnum > 0)
            {
                if(asdu->type == ASDU_TYPE_60870_DIQ_NO_STAMP)
                {
                   len= dp->str_asdu.len_msg_addr;
                   for( i = 0; i < dnum; i++)
                   {
                       pt_tmp = dp->str_asdu.pt_msg + (len+1) * i;//1是值的长度
                       gin = getUINT32FromUINT8Buff(&asdu->val[pt_tmp],len);

                       if(gin == dp_data->gin)
                       {
                           //update val
                           dval = dp_data->gi_soe_quality;
                           if(((dval & 0x7f) == APDU_DCO_ERR_1) || ((dval & 0x7f) == APDU_DCO_ERR_2))
                             asdu->val[pt_tmp+dp->str_asdu.len_msg_addr] = dval;
                       }
                   }
                } 
            }
        }
         pt = (pt + 1) % NUM_ASDU_IN_QUEUE_60870;
    }
}

/**
 * @brief   重排序应用层发送队列中的asud，保证传送原因突发(COT=3)的asdu最先发送
 */
void CS101_ASDU_sort(APP_60870 *dp)
{
    UINT16 i,j;
    UINT16 Q_rdPos, Q_wrPos;
    OBJ_ASDU_60870 asdu1,asdu2,tmpasdu;
    UINT8 asdu1_cot, asdu2_cot;

    Q_rdPos = dp->queue_asdu.pt_out;
    Q_wrPos = dp->queue_asdu.pt_in;

    TRACE_DEBUG("Q_rdPos: %d  Q_wrPos: %d", Q_rdPos, Q_wrPos);

    if((Q_wrPos - Q_rdPos) <= 1) return;

    for ( i = Q_rdPos; i < Q_wrPos; i++)
    {
        for ( j = Q_rdPos+1; j < Q_wrPos; j++)
        {
            asdu1 = dp->queue_asdu.asdu[i];
            asdu1_cot = getUINT32FromUINT8Buff(&(asdu1.val[dp->str_asdu.pt_cot]), dp->str_asdu.len_cot);

            asdu2 = dp->queue_asdu.asdu[j];
            asdu2_cot = getUINT32FromUINT8Buff(&(asdu2.val[dp->str_asdu.pt_cot]), dp->str_asdu.len_cot);

            TRACE_DEBUG("asdu1_cot: %d asdu2_cot: %d", asdu1_cot, asdu2_cot);

            if((asdu1_cot != ASDU_COT_60870_M_SPON) && (asdu2_cot == ASDU_COT_60870_M_SPON))
            {
                /*交换相邻的asdu位置*/
                tmpasdu = asdu1;
                asdu1 = asdu2;
                asdu2 = tmpasdu;
                dp->queue_asdu.asdu[i] = asdu1;
                dp->queue_asdu.asdu[j] = asdu2;
            }
        }
    }
}

void runLayerApp_60870(APP_60870 *dp)
{
    MOD_DATAMANAGE_60870 *lp = dp->p_data;
    //char msg_buff[256];
    //OBJ_DATA obj_co_gs;
    //OBJ_TIME time_co;
    OBJ_CTRL_60870 *ctrl = &(dp->obj_ctrl);
    int ret;

    dp->flag_connect = dp->func_getLinkSta(dp->idx_visitor);//g_MOD_PROTOCAL_101S[dp->idx_visitor].layer_link.flag_connect;

    dp->cnt_run ++;
    if(dp->cnt_run >= 100)
    {
        dp->cnt_run = 0;
        // TRACE_DEBUG("runLayerApp_60870 idx = %d, flag_connect = %d, flag_init = %02x\n",dp->idx_visitor,dp->flag_connect,dp->flag_init);
    }
    
    if(dp->flag_connect == FLAG_VISITOR_ACTIVATED)  
    {
        if(dp->flag_init == 0x55)   
        {
            TRACE_DEBUG("60870_%c connect = %d, flag_init = %02x\n",'A'+dp->idx_visitor,dp->flag_connect,dp->flag_init);
            if(lp->set_type_60870 == 1) 
            {
                dp->asdu_recv = makeAsdu70_60870(dp->addr_device,&(dp->str_asdu),getResetCause_60870());
                setResetCause_60870(RESET_CAUSE_POWER_ON);
                dp->func_sendOneAsdu(&(dp->asdu_recv),dp->idx_visitor);
                //sleep(2);
                //dp->flag_wait_ack = 0x55;
                dp->flag_reset = 0x55;
                dp->flag_call_all_init = 0x55;
                dp->flag_init = 0xaa;
            }
            else              
            {
                dp->flag_reset = 0x55;
                dp->flag_call_all_init = 0xaa;
                dp->flag_init = 0xaa;
            }
            //初始化双位置信息
            // int i;
            // for(i = 0; i < NUM_OBJ_SOE_60870; i++)
            // {
            //     if(dp->soe_invalid_d[i].index1 >= 0 && dp->soe_invalid_d[i].index2 >= 0)
            //     {
            //         OBJ_DATA* dd_obj1;
            //         OBJ_DATA* dd_obj2;
            //         UINT32 val1, val2;
            //         dd_obj1 = &lp->obj_allst[dp->soe_invalid_d[i].index1];
            //         dd_obj2 = &lp->obj_allst[dp->soe_invalid_d[i].index2];
            //         getInVarVal(dd_obj1->ptr);
            //         getInVarVal(dd_obj2->ptr);
            //         val1 = dd_obj1->val.uc[0];
            //         val2 = dd_obj2->val.uc[0];
            //         if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_CLOSE)
            //         {
            //             dp->soe_invalid_d[i].dt_val = APDU_DCO_OPEN;
            //         }
            //         if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_OPEN)
            //         {
            //             dp->soe_invalid_d[i].dt_val = APDU_DCO_CLOSE;
            //         }
            //         if(val1 == APDU_SCO_OPEN && val2 == APDU_SCO_OPEN)
            //         {
            //             dp->soe_invalid_d[i].dt_val = APDU_DCO_ERR_1;
            //         }
            //         if(val1 == APDU_SCO_CLOSE && val2 == APDU_SCO_CLOSE)
            //         {
            //             dp->soe_invalid_d[i].dt_val = APDU_DCO_ERR_2;
            //         }
            //     }
            // }

            if(dp->security_ex != NULL)
            {
                SecurityEX_connEvent(dp->security_ex);
            }
            TRACE_DEBUG("60870_%c flag_call_all_init = %02x, flag_init = %02x\n",'A'+dp->idx_visitor,dp->flag_call_all_init,dp->flag_init);
        }   
        else      
        {
            if(dp->obj_rw_sg.flag_modify_sg == APDU_MODIFY_SET_SEL)
            {
                if(getPassTimebyUTC(dp->obj_rw_sg.cnt_modify_sg) >= APDU_MODIFY_SET_TIME_OUT)
                {
                    dp->obj_rw_sg.flag_modify_sg = APDU_MODIFY_SET_NULL;
                }
            }

            /*从链路层读取一个asdu*/
            ret = dp->func_recvOneAsdu(&(dp->asdu_recv),dp->idx_visitor);   
            if(ret >= 0)
            {
                TRACE_DEBUG("60870_%c recv one asdu\n",'A'+dp->idx_visitor);
                dealProcess_AppLayer_60870(dp);     
            }
            //getSysTime(&time_co);
//            obj_co_gs.val = newVar_I(0);
//            obj_co_gs.q.ui = 0;
//            obj_co_gs.t = time_co;
            if(ctrl->flag_remote_ctrl == APDU_REMOTE_CTRL_EXE) 
            {
                if(getPassTimebyUTC(ctrl->cnt_remote_ctrl) >= 3)
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    lp->obj_co[ctrl->idx_obj_co].val.ui = 0;
                    ctrl->cnt_remote_ctrl = local_sys_sec;//time(NULL);
                    lp->obj_co[ctrl->idx_obj_co].q.ui = APDU_REMOTE_CTRL_NULL;
                    lp->obj_co[ctrl->idx_obj_co].t = g_OBJ_TIME;//time_co;

                    lp->out_reset = 0;
                    writeOutVarVal(&(lp->out_reset));

                    TRACE_DEBUG("60870 Remote ctrl exe time out.%d\n",ctrl->cnt_remote_ctrl);
                    if((dp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dp->security_ex) == 1))
                    {
                        //使用安全模式响应
                        Uint8 pt_caa = dp->str_asdu.pt_com_addr;
                        Uint16 len_caa = dp->str_asdu.len_com_addr;
                        Uint16 caa = getUINT32FromUINT8Buff(&(ctrl->asdu_remote_ctrl.val[pt_caa]),len_caa);
                        SecurityEX_increaseSessionKeyChangesCnt(dp->security_ex);   //递增会话密钥变更次数
                        SecurityEx_responseAsduSimple(dp->security_ex, ASDU_COT_60870_M_ACT_END,caa, &ctrl->asdu_remote_ctrl);
                    }
                    else
                    {
                        responseAsduSimple_60870(ASDU_COT_60870_M_ACT_END,&(ctrl->asdu_remote_ctrl),&(dp->queue_asdu)); 
                    }
                }
            }
            else if(ctrl->flag_remote_ctrl == APDU_REMOTE_CTRL_SEL) 
            {
                if(getPassTimebyUTC(ctrl->cnt_remote_ctrl) >= lp->ctrl_timeout)   
                {
                    ctrl->flag_remote_ctrl = APDU_REMOTE_CTRL_NULL;
                    ctrl->cnt_remote_ctrl = local_sys_sec;//time(NULL);
                    lp->obj_co[ctrl->idx_obj_co].val.ui = 0;
                    lp->obj_co[ctrl->idx_obj_co].q.ui = APDU_REMOTE_CTRL_NULL;
                    lp->obj_co[ctrl->idx_obj_co].t = g_OBJ_TIME;//time_co;

                    lp->out_reset = 0;
                    writeOutVarVal(&(lp->out_reset));

                    // if((dp->p_data->enable_security_ex != 0) && (SecurityEx_getARModeStatus(dp->security_ex) == 1))
                    // {
                    //     //使用安全模式主动模式响应
                    //     Uint8 pt_caa = dp->str_asdu.pt_com_addr;
                    //     Uint16 len_caa = dp->str_asdu.len_com_addr;
                    //     Uint16 caa = getUINT32FromUINT8Buff(&(ctrl->asdu_remote_ctrl.val[pt_caa]),len_caa);
                    //     SecurityEx_responseAsduSimple(dp->security_ex, ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),caa, &ctrl->asdu_remote_ctrl);
                    // }
                    // else
                    // {
                    //     responseAsduSimple_60870(ASDU_COT_N(ASDU_COT_60870_M_ACT_CONFIRM),&(ctrl->asdu_remote_ctrl),&(dp->queue_asdu));
                    // }
                    TRACE_DEBUG("60870_%c Remote ctrl sel time out.%d\n",'A'+dp->idx_visitor,ctrl->cnt_remote_ctrl);
                }
            }
        
            if(dp->flag_call_all_init == 0xaa)  
            {
                // if((g_MOD_DATAMANAGE_60870.gi_soe_data_sec > 0) && (dp->recv_gi == 1))
                // {
                //     dp->recv_gi = 0;
                //     sleep(g_MOD_DATAMANAGE_60870.gi_soe_data_sec);
                // }

                if(dp->st_changer == 0)
                {
                    dp->num_soe_d = dp->num_soe_s = dp->num_chg_mx = 0;
                }
                soeProcess_60870(dp);
                mxChgProcess_60870(dp);

                //更新发送缓冲区中的总召回复的遥测遥信
                if(dp->num_soe_d > 0 || dp->num_soe_s > 0 || dp->num_chg_mx > 0)
                {
                    dp->st_changer = 1;
                }
                soeProcess_jusge_60870(dp);
            }

            //fileTransProcess_60870(dp);
            // usleep(100000);
            sendProcess_AppLayler_60870(dp);        //把应用层的asdu队列发送到链路层asdu队列   

            if(dp->flag_update == UPDATE_60870_NULL)
            {
                dp->cnt_update = local_sys_sec;//(UINT32)time(NULL);
            }
            if(getPassTimebyUTC(dp->cnt_update) > 3600)
            {
                dp->cnt_update = local_sys_sec;//(UINT32)time(NULL);
                dp->flag_update = UPDATE_60870_NULL;
                // TRACE_DEBUG("UPDATE OVER TIME.\n");
            }
            
            // TRACE_DEBUG("flag_reset: %d local_sys_sec: %ld  reset_timestamp: %ld", dp->flag_reset,local_sys_sec, dp->reset_timestamp);
            if((dp->flag_reset == 0xaa) && (local_sys_sec - dp->reset_timestamp) >= 3)
            {
                dp->p_data->flag_reset = 0xaa;
                TRACE_DEBUG("60870_%c app layer recv reset cmd, and need to be reset.\n",'A'+dp->idx_visitor);
                //insertOneUlog_60870(ULOG_TYPE_60870_STA_COMM_CONNECT,msg_buff,0);
                system("reboot");
                raise(SIGTERM);
            }
        }
    }
    else
    {
        dp->flag_init = 0x55;
        clearLayerAppState(dp);
    }
}


