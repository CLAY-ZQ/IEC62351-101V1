
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include "fd103.h"
#include "HMISub.h"
#include "Iec103.h"

int    max_fd_103;
FD103  fdt_103[MAX_FD103];
fd_set read_set_103,read_set_save_103;

void initFd103Node()
{
    memset(fdt_103,0,MAX_FD103*sizeof(FD103));
}

static void updateFd103Set()
{
    int i;
    
    max_fd_103 = -1;
    FD_ZERO(&read_set_save_103);
    
    for (i=0;i<MAX_FD103;i++)
    {
        if( (fdt_103[i].active == ACTIVE_NOW) && (fdt_103[i].fd > 0) )
        {
            FD_SET(fdt_103[i].fd, &read_set_save_103);
            if (i>max_fd_103) max_fd_103 = i;
        }
        else
        {
            fdt_103[i].active = ACTIVE_LATER;
            fdt_103[i].fd = -1;
        }
    }
}

void clearFd103Node()
{
    int i;
    for (i=0;i<MAX_FD103;i++)
    {
        if ((fdt_103[i].fd == uart[RS485A].com_fd) || (fdt_103[i].fd == uart[RS485B].com_fd) || (fdt_103[i].fd == uart[RSDBG].com_fd))
        {
            //printf("uart fd=%d\n",fdt_103[i].fd);
        }
        else
        {
            fdt_103[i].active = 0;
            fdt_103[i].fd = -1;
            fdt_103[i].rd_cursor = 0;
            fdt_103[i].arg = NULL;
            fdt_103[i].read = NULL;
            memset(&(fdt_103[i].last_active_time),0,sizeof(time_t));
        }
    }
    updateFd103Set();
}

int addFd103Node(int fd,void (*func)(void *),void *arg,int is_active_now)
{
    if (fd >= MAX_FD103)
    {
        PRINT_ERR_IEC103("fd=%d over max",fd);
        return 0;
    }
    
    fdt_103[fd].fd = fd;
    fdt_103[fd].read = func;
    fdt_103[fd].arg = arg;
    fdt_103[fd].last_active_time = time(0);
    fdt_103[fd].rd_cursor = 0;
    fdt_103[fd].active = is_active_now;
    
    updateFd103Set();
    
    return 1;
}

int fd103IsActive(int fd)
{
    return fdt_103[fd].active;
}

int delFd103Node(int fd)
{
    if (fd >= MAX_FD103)
    {
        PRINT_ERR_IEC103("fd=%d over max",fd);
        return 0;
    }

    memset(&fdt_103[fd],0,sizeof(FD103));
    updateFd103Set();
    
    return 1;
}

void enableFd103Node()
{
    int i;
    
    for(i=0;i<MAX_FD103;i++)
    {
        if( (fdt_103[i].fd > 0) && (fdt_103[i].active == ACTIVE_LATER) )
        {
            fdt_103[i].active = ACTIVE_NOW;
        }
    }
    
    updateFd103Set();
}

void disableOneFd103Node(int fd)
{
    fdt_103[fd].active = ACTIVE_LATER;
    
    updateFd103Set();
}

//#ifndef MASTER
//typedef struct
//{
//  unsigned char   active;
//  unsigned short  lapse_time;
//  unsigned short  period;
//  void    (*task_func)(void *);
//  void    *arg;
//      
//}TIMERTASK;
//TIMERTASK timer_task={0};     
////added by zsb at 2007-09-22 09:10
///*******************************************
//period:task period (ms)
//func  :task main function
//arg   :task main function's arg
//********************************************/
//void addTimerTask(unsigned long period,void (*func)(void *),void *arg)
//{
//  timer_task.active    =1;
//  timer_task.period    =period;
//  timer_task.task_func =func;
//  timer_task.arg       =arg;
//  timer_task.lapse_time=0;
//}
//#endif
//#ifndef MASTER
//extern void getHtmFrameIndex();
//extern void sendDbgVarValue();
//extern unsigned char   main_task_slave;
//extern    unsigned char   init_finished;
//#ifndef PPC_TASK_SLAVE
//extern void sendDbgVarValue();
//#endif
//extern void writeOutVarTask();
//#else
//extern char board_check;
//extern unsigned char first_down;
//#endif

void fd103Select()
{
    int i,fd_num;
    struct timeval tv;
//#ifndef MASTER
//  char   sched=0;
//  static char   lapse_cnt=0;
//#endif
//  static int lapse_ms=0;  
    
    pIec103->link_process_cnt++;
    writeOutVarVal(&pIec103->link_process_cnt);

    tv.tv_sec = 0;
    tv.tv_usec = 100000; 
    
    read_set_103 = read_set_save_103;
    fd_num = select(max_fd_103+1, &read_set_103, NULL, NULL, &tv);
    
//    lapse_ms += (100-tv.tv_usec/1000);
//    
//#ifndef MASTER                    
//    if(!main_task_slave && lapse_ms>=500) 
//    {
//      if(fd_num>0) getHtmFrameIndex();
//      lapse_ms=0;
//      if(init_finished==3) sendDbgVarValue();
//      if (lapse_cnt++>=5 )
//      {
//          sched=1;
//          lapse_cnt=0;
//      }
//          
//    }
//    if(!main_task_slave && fd_num>0 && sched==1) {sched=0;writeOutVarTask();}
//    //sched timer task.
//    if(1==timer_task.active)
//    {
//      timer_task.lapse_time+=(100-tv.tv_usec/1000);
//      if(timer_task.lapse_time>timer_task.period && NULL!=timer_task.task_func)
//      {
//          timer_task.task_func(timer_task.arg);
//          timer_task.lapse_time=0;
//      } 
//  }
//#else
//  if(lapse_ms>=100) 
//  {
//      if(!first_down) board_check=1;
//      lapse_ms=0;
//  }
//#endif         
    
    if(fd_num<=0) return;  

    pIec103->link_select_cnt++;
    writeOutVarVal(&pIec103->link_select_cnt);
    
    for(i=0;i<MAX_FD103;i++)
    {
        if( (fdt_103[i].active == ACTIVE_NOW) && (fdt_103[i].fd > 0) )
        {
            if( FD_ISSET(fdt_103[i].fd, &read_set_103) )
            {
                fdt_103[i].read( &fdt_103[i] );
                pIec103->link_read_cnt++;
                writeOutVarVal(&pIec103->link_read_cnt);
                fd_num--;
                if(fd_num==0) break;
            }
        }
    }
    
//#ifndef MASTER    
//    if(!main_task_slave && sched==1) 
//    {
//      sched=0;
//      writeOutVarTask();
//    }
//#endif    
}

//void updateFdActiveTime(int fd)
//{
//    fdt_103[fd].last_active_time = time(NULL);
//}

