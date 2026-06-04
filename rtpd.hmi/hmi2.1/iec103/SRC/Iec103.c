
/**********************************************************************
* FileName:                    Iec103.c
*
* Hardware:                    NR1101-3
*                              
* Description:                 103通讯元件(包含串口和以太网)
*                              
* Author:                      ZhangHongbo, Nari-Relays
*                              
* History:                     Created at 2006.01.01
*                              
* Version:                     1.0
*
* Rev History:  
*       <Author>        <Data>        <Version>        <Description>
*     ZhangHongbo      2006/01/01       1.00             Created
*     ZhangHongbo      2006/11/01       2.00             Created
*     ZhangHongbo      2007/09/20       2.10             Created
**********************************************************************/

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
#include <stdarg.h>

#include "uapcslave.h"
#include "HMISub.h"
#include "SRAMManager.h"
#include "listbuf.h"
#include "fd103.h"
#include "Iec103.h"
#include "app103.h"
#include "app103GDWK.h"
#include "uart.h"
#include "sock.h"
#include "sockZJ.h"
#include "Ethernet.h"

Uint16 *sram_103_trip_addr;
Uint16 *sram_103_selfsuperv_addr;
Uint16 *sram_103_binchg_addr;
Uint16 *sram_103_ewd_addr;
Uint16 *sram_103_nof_addr;
Uint16 *sram_103_run_addr;

#include "Iec103Const.c"
#include "Iec103Init.c"
#include "Make103Gsdata.c"

//--------------------------------------------------------------------------------
//   Function: newIec103
//      Input: 
//     Output: 
//     Return: void
//Description: Iec103元件构造函数，被其他的控制任务调用
//    <AUTHOR>        <MODIFYTIME>            <REASON>
//   YanDengxue     2010-09-11 13:45     Iec103增加时区定值time_zone_hour及time_zone_minute,默认值为8小时
//--------------------------------------------------------------------------------
IEC103 *newIec103(Component *Parent,const char *Name)
{
    IEC103 *dp;
    char *p_args;
        
    dp=(IEC103 *)calloc(1,sizeof(IEC103));
    if (!dp) 
    {
        PRINT_ERR_IEC103("calloc Iec103 failed!");
        return NULL;
    }

    dp->type_name = "IEC103";
    dp->parent = Parent;
    dp->name = Name;
    dp->InitComponent = initIec103;
    
    //register component self        
    defineComponent((Component*)dp);

    p_args = getConfigArgs();
    if(p_args==NULL)
    {
        PRINT_ERR_IEC103("getConfigArgs failed!");
        return NULL;
    }
    strcpy(dp->component_args,p_args);

    // input
    linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_setting_modified),"B??.master.setting_modified");
    linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_setting_group_changed),"B??.master.setting_group_changed");
    linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_extern_set_time_enable),"B??.SyncTime.extern_set_time_enable");
//  linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_trip_rpt_update),"B??.Event.trip_rpt_update");
//  linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_selfsuperv_rpt_update),"B??.Event.selfsuperv_rpt_update");
//  linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_binchg_rpt_update),"B??.Event.binchg_rpt_update");
//  linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_wave_nof_update),"B??.Wave.wave_nof_update");
    linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_event_rpt_cleared),"B??.Event.event_rpt_cleared");
    linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_event_wave_syn),"B??.sram_file_clear");

    defineSignalIn((Component*)dp,(void**)&(dp->p_comm_test_enable),"lcd_comm_test_enter type=b level=2");
    defineSignalIn((Component*)dp,(void**)&(dp->p_lcd_telemeter_index),"lcd_telemeter_index type=i level=2");
    defineSignalIn((Component*)dp,(void**)&(dp->p_lcd_telemeter_value),"lcd_telemeter_value type=f level=2");
    defineSignalIn((Component*)dp,(void**)&(dp->p_opt_moniblk_input),"opt_moniblk_input type=b level=2"); // CAN变量不支持回调函数
    defineSignalIn((Component*)dp,(void**)&(dp->p_remote_control_input),"remote_control_input type=b level=2");

    // 简化PPC进程间连线,如果信号不存在或重复连接不影响初始化
    linkSignalInWithPtr((Component*)dp,(void**)&(dp->p_comm_test_enable),"B??.Lcd.comm_test_enter");

    // output
    linkSignalOutWithPtr((Component*)dp,(void*)&(dp->clear_rpt_cmd),"B??.iec103_clear_rpt_cmd");
    linkSignalOutWithPtr((Component*)dp,(void*)&(dp->signal_reset_out),"B??.iec103_signal_rst");
    
    defineSignalOut((Component*)dp,(void*)&(dp->telectrl_wave_trigger),"telectrl_wave_trigger type=b level=3");
    defineSignalOut((Component*)dp,(void*)&(dp->export_to_dsp_value),"export_to_dsp_value type=i level=3");
    defineSignalOut((Component*)dp,(void*)&(dp->history_wave_report),"history_wave_report type=b level=3");
    defineSignalOut((Component*)dp,(void*)&(dp->set_time_count),"set_time_count type=i level=4"); // 拉给对时程序，使“对时异常”恢复
    
    defineSignalOut((Component*)dp,(void*)&(dp->remote_modify_set),"remote_modify_set type=b level=2");
    defineSignalOut((Component*)dp,(void*)&(dp->remote_control_vlink),"remote_control_goose type=b level=2");
    defineSignalOut((Component*)dp,(void*)&(dp->remote_control_setno),"remote_control_setno type=b level=2");
    defineSignalOut((Component*)dp,(void*)&(dp->alm_cfgfile_iec103),  "alm_cfgfile_iec103 type=b level=2");

    defineSignalOut((Component*)dp,(void*)&(dp->print_tcp_info_cnt),  "print_tcp_info_cnt type=iu level=3");

    defineSignalOut((Component*)dp,(void*)&(dp->link_process_cnt), "link_process_cnt type=lu level=3");
    defineSignalOut((Component*)dp,(void*)&(dp->link_select_cnt), "link_select_cnt type=lu level=3");
    defineSignalOut((Component*)dp,(void*)&(dp->link_read_cnt), "link_read_cnt type=lu level=3");
    defineSignalOut((Component*)dp,(void*)&(dp->app_process_cnt), "app_process_cnt type=lu level=3");
    
    defineSignalOut((Component*)dp,(void*)&(dp->timer_beat), "timer_beat type=lu level=3");
    
    // 进程监视
    linkSignalOutWithPtr((Component *)dp,(void *)&(dp->timer_beat),"B??.master.iec103_run_cnt");
    
    // 定义10个输出，允许调试工具以写定值方式输出200ms脉冲，2015-11-25 从8个改为10个
    if(defineExtendedSignalOut(dp)<0)
    {
        PRINT_ERR_IEC103("defineExtendedSignalOut error!");
        return NULL;
    }
    
    // parameter
    defineParameterWithCallback((Component*)dp, (void*)&(dp->remote_modify_set),"remote_modify_set type=b min=0 max=1 default=1", (void*)(writeOutVarVal), &(dp->remote_modify_set));// 远方修改定值
    defineParameterWithCallback((Component*)dp, (void*)&(dp->remote_control_vlink),"remote_control_goose type=b min=0 max=1 option=1 default=1", (void*)(writeOutVarVal), &(dp->remote_control_vlink));// 远方控制压板
    defineParameterWithCallback((Component*)dp, (void*)&(dp->remote_control_setno),"remote_control_setno type=b min=0 max=1 option=1 default=1", (void*)(writeOutVarVal), &(dp->remote_control_setno)); // 远方定值区切换

    defineParameter((Component*)dp,&(dp->comm_moniblk),"comm_moniblk type=b min=0 max=1 default=0"); // 和外部开入统一处理
    defineParameter((Component*)dp,&(dp->main_function_type),"main_function_typ type=cu min=0 max=255 default=0");
    defineParameter((Component*)dp,&(dp->mon_block_inf),"mon_block_inf type=cu min=0 max=255 default=1");
    defineParameter((Component*)dp,&(dp->acc_start),"acc_start type=cu min=0 max=255 default=1");
    defineParameter((Component*)dp,&(dp->wave_nof_dot_max_num),"nof_dot_max_num type=lu min=0 max=4294967295 option=1 default=10000");
    defineParameter((Component*)dp,&(dp->language_type),"language_select type=cu min=0 max=255 default=0");
    defineParameter((Component*)dp,&(dp->device_type_id),"device_type_id type=cu min=0 max=255 option=1 default=0");
    defineParameter((Component*)dp,&(dp->rpt_form_in_item),"rpt_form_in_item type=b min=0 max=1 option=1 default=0");

    defineParameter((Component*)dp,&(dp->telemeter_threshold),"telemeter_threshold type=f min=0 max=100.00 default=1.00 unit=%");
    defineParameter((Component*)dp,&(dp->telemeter_period),"telemeter_period type=iu min=0 max=65535 default=30 unit=s");
    defineParameter((Component*)dp,&(dp->telemeter_format),"telemeter_format type=b min=0 max=1 default=1");
    
    defineParameter((Component*)dp,&(dp->is_hongkong_recorder),"is_hongkong_recorder type=b min=0 max=1 option=1 default=0");
    defineParameter((Component*)dp,&(dp->is_985_recorder),"is_985_recorder type=b min=0 max=1 option=1 default=0");
    defineParameter((Component*)dp,&(dp->group_header_fix_chinese),"group_header_fix_chinese type=sl option=1 default=0 list=当前语言 固定中文 固定英文");
    defineParameter((Component*)dp,&(dp->en_uart_telemeter),"en_uart_telemeter type=cu min=0 max=2 option=1 default=0");
    defineParameter((Component*)dp,&(dp->is_thailand_103),"is_thailand_103 type=b min=0 max=1 option=1 default=0");   //泰国103版本
    defineParameter((Component*)dp,&(dp->reserved_guangzhou_protocol),"guangzhou_protocol type=b min=0 max=1 option=1 default=0");
    defineParameterWithCallback((Component*)dp, (void*)&(dp->time_zone_hour), "time_zone_hour type=c min=-24 max=24 option=1 default=8", (void*)(newTimeZoneCal), dp);
    defineParameterWithCallback((Component*)dp, (void*)&(dp->time_zone_minute), "time_zone_minute type=c min=-60 max=60 option=1 default=0", (void*)(newTimeZoneCal), dp);
    
    defineParameter((Component*)dp,&(dp->station_name),"station_name type=s option=1 default=厂站名称");// 厂站名称
    defineParameter((Component*)dp,&(dp->pri_device_name),"pri_device_name type=s option=1 default=保护设备");// 一次设备名称
    defineParameter((Component*)dp,&(dp->pri_device_no),"pri_device_no type=s option=1 default=设备编号");// 一次设备编号
    
    // 引用表参数
    defineParameterWithCallback((Component*)dp,&(dp->trip_refer_table),"trip_refer_table type=s",(void*)(newLinkInPtrTripVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->selfsuperv_refer_table),"selfsuperv_refer_table type=s",(void*)(newLinkInPtrSelfsupervVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->binchg_refer_table),"binchg_refer_table type=s",(void*)(newLinkInPtrBinchgVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->run_refer_table),"run_refer_table type=s",(void*)(newLinkInPtrRunVar),dp);

    defineParameterWithCallback((Component*)dp,&(dp->ewd_refer_table),"ewd_event_refer_table type=s option=1",(void*)(newLinkInPtrEwdVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->ewd_data_refer_table),"ewd_data_refer_table type=s option=1",(void*)(newLinkInPtrEwdDataVar),dp);

    defineParameterWithCallback((Component*)dp,&(dp->wave_inst_user_refer_table),"wave_inst_user_refer_table type=s",(void*)(newWaveAnalogRefer),dp);
    defineParameterWithCallback((Component*)dp,&(dp->wave_inst_debug_refer_table),"wave_inst_debug_refer_table type=s",(void*)(newWaveAnalogRefer),dp);
    defineParameterWithCallback((Component*)dp,&(dp->wave_bin_user_refer_table),"wave_bin_user_refer_table type=s",(void*)(newWaveBinRefer),dp);
    defineParameterWithCallback((Component*)dp,&(dp->wave_bin_debug_refer_table),"wave_bin_debug_refer_table type=s",(void*)(newWaveBinRefer),dp);
    defineParameterWithCallback((Component*)dp,&(dp->fault_info_refer_table),"fault_info_refer_table type=s",NULL,NULL);

    defineParameterWithCallback((Component*)dp,&(dp->wave_title_refer_table),"wave_title_refer_table type=s option=1",NULL,NULL);
    defineParameterWithCallback((Component*)dp,&(dp->wave_pulse_refer_table),"wave_pulse_refer_table type=s option=1",(void*)(newPulseRefer),dp);

    defineParameterWithCallback((Component*)dp,&(dp->telemeter_refer_table),"telemeter_refer_table type=s",(void*)(newLinkInPtrTelemeterVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->telectrl_refer_table),"telectrl_refer_table type=s",(void*)(newLinkPtrTelectrlVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->teleregulate_refer_table),"teleregulate_refer_table type=s",(void*)(newLinkInPtrTeleregulateVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->telestep_refer_table),"telestep_refer_table type=s option=1",(void*)(newLinkInPtrTelestepVar),dp);

    defineParameterWithCallback((Component*)dp,&(dp->analog_title_refer_table),"analog_title_refer_table type=s",(void*)(newAnalogTitleRefer),dp);
    defineParameterWithCallback((Component*)dp,&(dp->analog_refer_table),"analog_refer_table type=s",(void*)(newLinkInPtrAnalogVar),dp);

    defineParameterWithCallback((Component*)dp,&(dp->export_title_refer_table),"export_title_refer_table type=s option=1",(void*)(newExportTitleRefer),dp);
    defineParameterWithCallback((Component*)dp,&(dp->export_refer_table),"export_refer_table type=s option=1",(void*)(newLinkInPtrExportVar),dp);

    defineParameterWithCallback((Component*)dp,&(dp->telepulse_refer_table),"telepulse_refer_table type=s  option=1",(void*)(newLinkPtrTeleplusVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->telectrl_virtual_link_refer_table),"telectrl_virtual_link_refer_table type=s  option=1",(void*)(newLinkPtrTeleVEBIVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->test_op_zpg_refer_table),"test_op_zpg_refer_table type=s  option=1",(void*)(newLinkPtrTestOpZpgVar),dp);
    defineParameterWithCallback((Component*)dp,&(dp->test_zpg_refer_table),"test_zpg_refer_table type=s  option=1",(void*)(newLinkPtrTestZpgVar),dp);
    
    defineParameterWithCallback((Component*)dp,&(dp->matrix_name_refer_table),"matrix_name_refer_table type=s option=1",NULL,NULL);

    defineParameterWithCallback((Component*)dp,&(dp->section_mode_refer_table),"section_mode_refer_table type=s option=1",(void*)(newLinkInPtrSectModeVar),dp);       // 稳控装置断面运行方式
    defineParameterWithCallback((Component*)dp,&(dp->section_desc_refer_table),"section_desc_refer_table type=s option=1",NULL,NULL);       // 稳控装置断面方式描述

    defineParameterWithCallback((Component*)dp,&(dp->common_title_refer_table),"common_title_refer_table type=s option=1",(void*)(newCommonTitleRefer),dp);   //通用引用表
    defineParameterWithCallback((Component*)dp,&(dp->common_refer_table),"common_refer_table type=s option=1",(void*)(newLinkInPtrCommonVar),dp);    //通用引用表

    newUart((Component*)dp);
    newEthernet((Component*)dp);
    if(newApp103((Component*)dp)<0)
    {
        PRINT_ERR_IEC103("newApp103 error!");
        return NULL;
    }
        
    if(newSramFileCreate(dp)<0)
    {
        PRINT_ERR_IEC103("newSramFileCreate error!");
        return NULL;
    }

    dp->sys_to_app.p_devicedesc = (DEVICEDESC*)dp->sys_to_app.devicedesc_buf;

    return (IEC103 *)dp;
}

// Iec103元件的初始化函数，被其他的初始化控制任务调用
int initIec103(IEC103 *dp)
{   
    struct stat file_stat;
    
    dp->init_start = 1;
    
   // 出口传动赋初值
    dp->export_to_dsp_value = 0xFFFF;
    writeOutVarVal(&dp->export_to_dsp_value);
//    
//    // 打印FIFO (打印元件在New阶段mkfifo,其他元件在Init阶段open该fifo)
//    dp->print_fifo_fd = open("/dev/print_fifo",O_WRONLY|O_NONBLOCK);
//    if(dp->print_fifo_fd<0) 
//    {
//        perror("IEC103 SYS: open print_fifo error!\n");
////        return -1;                               // 若打印元件不存在,103元件应正常运行,但此后Debug103.c中不再下发打印命令
//    }

    if(my_address==mcpu_address)
    {
        // 描述本地化
        if(initIec103Desc(dp)<0)
        {
            PRINT_ERR_IEC103("initIec103Desc failed");
            return -1;
        }
        
        if(initIec103Ctrl(dp)<0) 
        {
            PRINT_ERR_IEC103("initIec103Ctrl failed");
            return -1;
        }
        
//        // 分配波形上送时使用的内存（必须在initIec103Desc后调用，因使用了其计算的定值总个数）
//        if(init103WaveData(dp)<0)
//        {
//            PRINT_ERR_IEC103("init103WaveData failed");
//            return -1;
//        }
        
        if(initLanguageNode(dp)<0)
        {
            PRINT_ERR_IEC103("initLanguageNode() failed!");
            return -1;
        }
        
        // 判断是否存在COMM_INFO_CFG.XML点表文件
        if (stat(fp_cfg_name, &file_stat) < 0)
        {
            dp->gin_from_file = 0;
            // PRINT_TIP_IEC103("cann't find file %s, form GIN in a sequence!",fp_cfg_name);
        }
        else
        {
            PRINT_TIP_IEC103("init GIN info from file %s",fp_cfg_name);
            
            if(initCommXmlStr(dp)<0)
            {
                PRINT_ERR_IEC103("initCommXmlStr failed");
                dp->gin_from_file = -1;
            }
            else // 解析COMM_INFO_CFG.XML文件
            {
                dp->gin_from_file = parseCommInfoFile(dp);
                if (dp->gin_from_file<0)
                {
                    PRINT_ERR_IEC103("parseCommInfoFile failed");
                }
            }
        }
        
        if (dp->gin_from_file < 0)
        {
            dp->alm_cfgfile_iec103 = 1; // 输出告警
        }
        else
        {
            dp->alm_cfgfile_iec103 = 0; // 输出告警复归
        }
        writeOutVarVal(&(dp->alm_cfgfile_iec103));
        
        // 形成103规约gsdata数据库
        if(makeGsData(dp)<0)
        {
            PRINT_ERR_IEC103("makeGsData init failed");
            return -1;
        }
        
        if(telemeterThresholdInit(dp)<0)
        {
            PRINT_ERR_IEC103("telemeterThresholdInit init failed");
            return -1;
        }
            
        if(initSramFileGetContent(dp)<0)
        {
            PRINT_ERR_IEC103("initSramFileGetContent failed");
            return -1;
        }
    }
    else
    {
        PRINT_TIP_IEC103("include dynarec");
        
        dp->sram_dynarec_file = (DYNAREC_FILE *)sramFileGetContent("dynaRec.dat");
        if(dp->sram_dynarec_file==NULL)
        {
            PRINT_ERR_IEC103("dp->sram_dynarec_file is NULL!");
            return -1;
        }
        if(ethernet_protocol!=ETHERNET_PROTOCOL_NARI_103)
        {
            PRINT_ERR_IEC103("103 protocol is not nari 103");
            return -1;
        }
    }
            
    if(my_address==mcpu_address)
    {
        initUart((Component*)dp);
    }
    initEthernet((Component*)dp);
    initApp103((Component*)dp);
    
    if(newThread(0,30,linkProcess,dp))
    {
        PRINT_ERR_IEC103("linkProcess newThread failed");
        return -1;
    }
    
    // 由于浙江103规约104规约链路层需求，应用层必须与链路层分开
    // 在增加浙江103规约前，网络的发送 应用层与链路层是分开的，但对于接收 应用层和链路层没有分开
    // 应用层分开后，若加入到addFdNode，则在长时间文件传输时会有系统程序长时间得不到执行，
    // 从而判 send sync time msg to board ，并重启
    // 故：增加第3个任务链（应用层独立于链路层任务、系统定时循环任务）
    if(newThread(0,30,appProcess,dp))
    {
        PRINT_ERR_IEC103("appProcess newThread failed\n");
        return -1;
    }
    
    addTimerTask(500,(void*)timerTask,dp);        

    return 1;
}

void linkProcess(IEC103 *dp)
{
    while(1)
    {
        fd103Select();
    }
    
}

void appProcess(IEC103 *dp)
{
    fd_set read_set;
    int local_fd_num,local_fd[64],select_width,select_ready_num;
    struct timeval time_out;

    
    while (1)
    {
        pIec103->app_process_cnt++;
        writeOutVarVal(&pIec103->app_process_cnt);

        time_out.tv_sec = 0;
        time_out.tv_usec = 500000;

        FD_ZERO(&read_set);
        local_fd_num = 0;
        
        FD_SET(dp->app103_fifo_fd,&read_set);
        local_fd[local_fd_num++] = dp->app103_fifo_fd;
        
        select_width = selectMax(local_fd,local_fd_num);
        
        // select操作在没有数据情况下会阻塞本线程,而使CPU去执行其他线程
        select_ready_num = select(select_width,&read_set,NULL,NULL,&time_out);

        // 没有接收到任何数据,则继续循环select等待
        if(select_ready_num <= 0) continue;
        
        // --------------处理TCP数据监听端口是否有收到新的连接--------------------------
        if(FD_ISSET(dp->app103_fifo_fd,&read_set))
            app103Process(&fdt_app);
    }
}

void timerTask(IEC103 *dp)
{
    int i;
    static int mon_block_timer=0;
    
    dp->timer_beat++;				// 进程监视,心跳计数器
	writeOutVarVal(&dp->timer_beat);

    if ((dp->init_event_wave_syn == 0) && ((*dp->p_event_wave_syn) == 1))
    {
        for(i=0;i<COMM_CONNECT_MAX;i++)
        {
            *app103[i].p_sram_103_trip_addr = dp->sram_trip_file->header.rpt_addr;
            *app103[i].p_sram_103_selfsuperv_addr = dp->sram_selfsuperv_file->header.rpt_addr;
            *app103[i].p_sram_103_binchg_addr = dp->sram_binchg_file->header.rpt_addr;
            *app103[i].p_sram_103_nof_addr = dp->sram_wave_file->header.wave_addr;
            *app103[i].p_sram_103_run_addr = dp->sram_run_file->header.rpt_addr;
        }
        //printf("sram trp=%d,sel=%d,bin=%d,nof=%d,run=%d\n",
        //    dp->sram_trip_file->header.rpt_addr,
        //    dp->sram_selfsuperv_file->header.rpt_addr,
        //    dp->sram_binchg_file->header.rpt_addr,
        //    dp->sram_wave_file->header.wave_addr,
        //    dp->sram_run_file->header.rpt_addr);
        //for(i=0;i<COMM_CONNECT_MAX;i++)
        //{
        //    printf("con[%d]: trp=%d,sel=%d,bin=%d,nof=%d,run=%d\n",i,
        //        *app103[i].p_sram_103_trip_addr,
        //        *app103[i].p_sram_103_selfsuperv_addr,
        //        *app103[i].p_sram_103_binchg_addr,
        //        *app103[i].p_sram_103_nof_addr,
        //        *app103[i].p_sram_103_run_addr);
        //}
        PRINT_TIP_IEC103("sram_file clear, the point will syn");
        dp->init_event_wave_syn = 1;
    }

    if (((dp->timer_beat & 0x3) == 0) && (nc_mode_id == ID_BOND_MODE))
    {
        getNetBondMode();
    }

    checkSockActivity();            // 判断网口连接超时 及 定时发送心跳报文
    if(my_address!=mcpu_address)
        return;

    if( (ethernet_protocol==ETHERNET_PROTOCOL_ZJ_103)
     || (ethernet_protocol==ETHERNET_PROTOCOL_HD_103)
     || (ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103))
        zjCheckSockActivity();
    uartTimeoutCheck();             // 判断串口连接超时
    uartSetTimeTask();              // 防止修改串口规约时，一个进程没有关掉串口，另外一个进程打开串口失败，造成无法通讯
    
    dp->ftp_file_send_timeout++;
    if(dp->ftp_file_send_timeout>=600) // 500ms*600=300000ms = 300s =5min
        dp->ftp_file_send_timeout = 0;

    for(i=0;i<COMM_CONNECT_MAX;i++)
    {
        if(app103[i].active==0) continue;
        
        if(app103[i].telectrl_check.overtime_cnt)
            app103[i].telectrl_check.overtime_cnt--;   // 遥控超时计数
        if(app103[i].telectrl_check.overtime_cnt==1)   // 倒数到1s时认为超时,(实际超时时间为TELE_OVERTIME-1)
        {
            app103[i].telectrl_check.write_num[0] = 0;
            app103[i].telectrl_check.write_num[1] = 0;
            app103[i].telectrl_check.in_progress = 0;
        }

        if(app103[i].teleregulate_check.overtime_cnt)
            app103[i].teleregulate_check.overtime_cnt--;   // 遥控超时计数
        if(app103[i].teleregulate_check.overtime_cnt==1)   // 倒数到1s时认为超时,(实际超时时间为TELE_OVERTIME-1)
        {
            app103[i].teleregulate_check.write_num[0] = 0;
            app103[i].teleregulate_check.write_num[1] = 0;
            app103[i].teleregulate_check.in_progress = 0;
        }

        if(app103[i].telectrl_zpg_check.overtime_cnt)
            app103[i].telectrl_zpg_check.overtime_cnt--;   // 遥控开关超时计数
        if(app103[i].telectrl_zpg_check.overtime_cnt==1)   // 倒数到1s时认为超时,(实际超时时间为TELE_OVERTIME-1)
        {
            app103[i].telectrl_zpg_check.write_num[0] = 0;
            app103[i].telectrl_zpg_check.write_num[1] = 0;
            app103[i].telectrl_zpg_check.in_progress = 0;
        }

        if(app103[i].asdu64_check.overtime_cnt)
            app103[i].asdu64_check.overtime_cnt--;   // 遥控开关超时计数
        if(app103[i].asdu64_check.overtime_cnt==1)   // 倒数到1s时认为超时,(实际超时时间为TELE_OVERTIME-1)
        {
            app103[i].asdu64_check.write_num[0] = 0;
            app103[i].asdu64_check.write_num[1] = 0;
            app103[i].asdu64_check.in_progress = 0;
        }

        if(app103[i].asdu67_check.overtime_cnt)
            app103[i].asdu67_check.overtime_cnt--;   // 遥控接地试跳超时计数
        if(app103[i].asdu67_check.overtime_cnt==1)   // 倒数到1s时认为超时,(实际超时时间为TELE_OVERTIME-1)
        {
            app103[i].asdu67_check.write_num[0] = 0;
            app103[i].asdu67_check.write_num[1] = 0;
            app103[i].asdu67_check.in_progress = 0;
        }
        
        if(   (app103[i].is_recorder_console)
           && (dp->is_hongkong_recorder==0)
           && (dp->is_985_recorder==0)
           && (dp->ftp_file_send_timeout==0))
        {
            nofFanFileNameFrameFormed(&app103[i]);
        }
    }

    if(dp->export_overtime_cnt)
    {
        dp->export_overtime_cnt--;
        if(dp->export_overtime_cnt==1)
        {
            pIec103->export_to_dsp_value = 0xFFFF;
            writeOutVarVal(&pIec103->export_to_dsp_value);
            pIec103->export_flag = 0;
        }
    }
    
    // 扫描清除报告，同步报文指针，防止因为清除报告时没有清除报文指针导致上送以前报文信息
    if (dp->event_rpt_cleared_old != *(dp->p_event_rpt_cleared))
    {
        for (i = 0; i < COMM_CONNECT_MAX; i++)  
        {
            *(app103[i].p_sram_103_trip_addr) = dp->sram_trip_file->header.rpt_addr;
            *(app103[i].p_sram_103_selfsuperv_addr) = dp->sram_selfsuperv_file->header.rpt_addr;
            *(app103[i].p_sram_103_binchg_addr) = dp->sram_binchg_file->header.rpt_addr;
            *(app103[i].p_sram_103_nof_addr) = dp->sram_wave_file->header.wave_addr;
            if ((dp->ewd_refer_table!=NULL) && (dp->ewd_refer_table->num!=0) && (dp->sram_ewd_file!=NULL))
            {
                *(app103[i].p_sram_103_ewd_addr) = dp->sram_ewd_file->header.rpt_addr;
            }
        }
        dp->event_rpt_cleared_old = *(dp->p_event_rpt_cleared);
    }
    
    // 扫描监视方向闭锁开入(由于CAN报文不支持回调函数) 同时处理监视方向闭锁参数
    getInVarVal((void *)dp->p_opt_moniblk_input);
    dp->mon_block_state_new = *(dp->p_opt_moniblk_input)|dp->comm_moniblk;
    if(dp->mon_block_state_new != dp->mon_block_state)
    {
        // 0->1
        if(dp->mon_block_state_new)
        {
            mon_block_timer++;
            if (mon_block_timer > 3)        // 延迟进入监视方向闭锁状态以确保“投检修态”合位报文可以通讯上送
            {
                mon_block_timer = 0;
        
                commMoniblkProcess0to1(dp);
                
                dp->mon_block_state = dp->mon_block_state_new;
            }
        }
        // 1->0
        else        // 退出监视方向状态时无延迟
        {
            commMoniblkProcess1to0(dp);
        
            dp->mon_block_state = dp->mon_block_state_new;
        }
    }

    tripRptUpdateProcess(dp);
    selfsupervRptUpdateProcess(dp);
    ewdRptUpdateProcess(dp);
    binchgRptUpdateProcess(dp);
    waveNofUpdateProcess(dp);

    if (dp->telestep_valid_num)
    {
        if (dp->mon_block_state || (dp->init_step==0))
        {
            teleStepUpdateOldValue(dp);
            dp->init_step = 1;
        } 
        else
        {
            teleStepUpdateProcess(dp);
        }
    }

    // 遥测数据的发送
    // 超过阈值上送
    if ((dp->telemeter_threshold<=0.001) && (dp->telemeter_threshold>=(-0.001))) // 如果遥测阈值设为0，则不再突发上送
    {
        ;
    }
    else
    {
        for(i=COMM_PORT_NUM-1;i<COMM_CONNECT_MAX;i++)
        {
            if(app103[i].active)
            {
                sendTelmeter(1); // 如果检测到有效客户端连接，则仅调用一次本函数（sendTelmeter里每个有效客户端发送一次）
                break;
            }
        }
    }
    // 定时周期上送
    dp->telmeter_timeout++;
    if (dp->telemeter_period == 0) // 如果遥测周期设为0，则不再周期上送
    {
        dp->telmeter_timeout = 0;
    }
    else if( dp->telmeter_timeout*TIMER_MS >= dp->telemeter_period*1000 )
    {
        for(i=COMM_PORT_NUM-1;i<COMM_CONNECT_MAX;i++)
        {
            if(app103[i].active)
            {
                sendTelmeter(0); // 如果检测到有效客户端连接，则仅调用一次本函数（sendTelmeter里每个有效客户端发送一次）
                break;
            }
        }
        dp->telmeter_timeout = 0;
    }

    if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)
    {
        for(i=0;i<COMM_CONNECT_MAX;i++) 
        {
            if( (app103[i].active) && (app103[i].gdwk_asdu70_trigger) )
            {
                gdwkGenrtAsdu70(&app103[i], MSW(sram_ctrl->sram_file_time_sum) + LSW(sram_ctrl->sram_file_time_sum), 0x05);
                app103[i].gdwk_asdu70_trigger = 0;
            }
        }
    }
    
    // 扫描定值修改
    if(dp->setting_modified_old != *dp->p_setting_modified)
    {
        dp->setting_modified_old = *dp->p_setting_modified;
        if(makeGsData(dp)<0)
        {
            PRINT_ERR_IEC103("setting modified, but makeGsData failed");
        }
        
        *dp->p_setting_version += 1;
        if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)
        {
            for(i=0;i<COMM_CONNECT_MAX;i++) 
            {
                if(app103[i].active)
                {
                    gdwkGenrtAsdu71(&app103[i], *dp->p_setting_version);
                }
            }
        }        
    }
    
    // 扫描定值区号修改
    if(dp->setting_group_changed_old != *dp->p_setting_group_changed)
    {
        dp->setting_group_changed_old = *dp->p_setting_group_changed;
        
        getEditedSettingGroup(dp);
        // 广州103规约 运行定值区号 变化 主动上送; 遥测引用表配置定值区号，周期和突发上送之后，此处不再上送定值区号
        if(ethernet_protocol==ETHERNET_PROTOCOL_GD_103)
        {
            for(i=0;i<COMM_CONNECT_MAX;i++) 
            {
                if(app103[i].active && ((pIec103->mon_block_state==0) || (app103[i].is_uapc_debug==1)))
                    sponSettingGroupSend(&app103[i]);
            }
        }

        *dp->p_setting_version += 1;
        if(ethernet_protocol==ETHERNET_PROTOCOL_GDWK_103)
        {
            for(i=0;i<COMM_CONNECT_MAX;i++) 
            {
                if(app103[i].active)
                {
                    gdwkGenrtAsdu71(&app103[i], *dp->p_setting_version);
                }
            }
        }
        if ((dp->is_thailand_103)&&(dp->set_grp_old!=dp->sys_to_app.p_settinggrps->current_section))  //泰国串口103,并且不是通过一般命令修改
        {
            for(i=0;i<COMM_CONNECT_MAX;i++) 
            {
                if(app103[i].active && ((pIec103->mon_block_state==0) || (app103[i].is_uapc_debug==1)))
                    sponSettingGroupThailand(&app103[i],dp->set_grp_old);
            }
        }
        dp->set_grp_old = dp->sys_to_app.p_settinggrps->current_section;
    }
    
    // 扫描语言修改
    if(dp->language_type_old != dp->language_type)
    {
        if(makeGsData(dp)<0)
            PRINT_ERR_IEC103("language changed, but makeGsData failed");
        dp->language_type_old = dp->language_type;
    }

    // 扫描遥测格式修改
    if(dp->telemeter_format_old != dp->telemeter_format)
    {
        if(telemeterThresholdInit(dp)<0)
            PRINT_ERR_IEC103("telemeter_format changed, but telemeterThresholdInit failed\n");
        
        dp->telemeter_format_old = dp->telemeter_format;
    }
    
    // 判断是否需要输出TCP链接信息
    if(dp->print_tcp_info_cnt != dp->print_tcp_info_cnt_old)
    {
        dp->print_tcp_info_cnt_old = dp->print_tcp_info_cnt;
        printConsoleCommInfo();
    }

    return;
}

//
//int languageTypeChangedProcess(IEC103 *dp)
//{
//    if(makeGsData(dp)<0)
//    {
//        PRINT_ERR_IEC103("IEC103 Component makeGsData run failed");
//        return -1;
//    }
//    
//    return 0;
//}
//
