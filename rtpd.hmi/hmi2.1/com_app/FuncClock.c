#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include "TypeDefine.h"
#include "FuncClock.h"

unsigned int local_sys_sec,local_sys_us;            //系统实时时间戳(S) 
OBJ_TIME g_OBJ_TIME;

int  checkTimeValid(OBJ_TIME *t_time)
{

    int   timeIsErr=0;
    //  printf("check time=%d-%d-%d:%d:%d:%d\n",t_time->year,t_time->mon,t_time->day,t_time->hour,t_time->min,t_time->sec);
    if (t_time->year > 2050 || t_time->year < 1970)
    {
        timeIsErr = -1;
    }

    if (t_time->mon> 12 || t_time->mon < 1)
    {
        timeIsErr = -1;
    }

    if (t_time->day> 31 || t_time->day < 1)
    {
        timeIsErr = -1;
    }

    if (t_time->hour >= 24)
    {
        timeIsErr = -1;
    }

    if (t_time->min>= 60)
    {
        timeIsErr = -1;
    }

    if (t_time->sec>= 60)
    {
        timeIsErr = -1;
    }

    return timeIsErr;

}

void getSysTime(OBJ_TIME *sys_time)
{
    struct tm *ptm_now;
    struct timeval tv;
    struct tm local_tm;

    gettimeofday(&tv,0);

    ptm_now = localtime_r(&(tv.tv_sec), &local_tm);
    sys_time->year   = ptm_now->tm_year + 1900;
    sys_time->mon    = ptm_now->tm_mon + 1;
    sys_time->day    = ptm_now->tm_mday;
    sys_time->week   = ptm_now->tm_wday;
    sys_time->hour   = ptm_now->tm_hour;
    sys_time->min    = ptm_now->tm_min;
    sys_time->sec    = ptm_now->tm_sec;
    sys_time->ms     = tv.tv_usec / 1000;
    return;
}

void getSysTimeByTimeVal(OBJ_TIME *sys_time,struct timeval *tv)
{
    struct tm *ptm_now;

    ptm_now = localtime(&(tv->tv_sec));
    sys_time->year   = ptm_now->tm_year + 1900;
    sys_time->mon    = ptm_now->tm_mon + 1;
    sys_time->day    = ptm_now->tm_mday;
    sys_time->week   = ptm_now->tm_wday;
    sys_time->hour   = ptm_now->tm_hour;
    sys_time->min    = ptm_now->tm_min;
    sys_time->sec    = ptm_now->tm_sec;
    sys_time->ms     = tv->tv_usec / 1000;
    return;
}

void getTimeByUTC(OBJ_TIME *sys_time,time_t utc)
{
    struct tm *ptm_now;

    ptm_now = localtime(&utc);
    sys_time->year   = ptm_now->tm_year + 1900;
    sys_time->mon    = ptm_now->tm_mon + 1;
    sys_time->day    = ptm_now->tm_mday;
    sys_time->week   = ptm_now->tm_wday;
    sys_time->hour   = ptm_now->tm_hour;
    sys_time->min    = ptm_now->tm_min;
    sys_time->sec    = ptm_now->tm_sec;
    sys_time->ms     = 0;
    return;
}

time_t getUTCByTime(OBJ_TIME *sys_time)
{
    struct tm time;

    time.tm_year  = sys_time->year-1900;
    time.tm_mon   = sys_time->mon-1;
    time.tm_mday  = sys_time->day;
    time.tm_hour  = sys_time->hour;
    time.tm_min   = sys_time->min;
    time.tm_sec   = sys_time->sec;
    time.tm_isdst = 0;

    return mktime(&time);
}

void setSysTime(OBJ_TIME *sys_time)
{
    struct tm local_t;
    time_t tiMktime;
    struct timeval tv;
    //int ret;
    memset(&local_t,0,sizeof(struct tm));
    local_t.tm_year  = sys_time->year-1900;
    local_t.tm_mon   = sys_time->mon-1;
    local_t.tm_mday  = sys_time->day;
    local_t.tm_hour  = sys_time->hour;
    local_t.tm_min   = sys_time->min;
    local_t.tm_sec   = sys_time->sec;
    local_t.tm_isdst = 0;

    tiMktime = mktime(&local_t);

    tv.tv_sec  = tiMktime;//¶«8Çø//8*3600;//+ time_zone * 3600;
    tv.tv_usec = sys_time->ms* 1000;
#if 1
    setSysTimeWithExternTime(&tv);
#endif
#if 0
    if(settimeofday(&tv, 0) < 0)
    {
        perror("settimeofday error\n");
    }
    else
    {
        ret = system("hwclock -w");
        if(ret<0) {}
    }
#endif
}


int setRtcTime(char * timeBuf)
{
    /*
    sprintf(setTime, "%02d%02d%02d%02d%4d.%02d",
    	mon, day, hour, min, year, sec);
     */
    char set_time_buf[128];
    set_time_buf[0]=0;
    int ret=0;

    strcpy(set_time_buf,"date ");
    strcat(set_time_buf,timeBuf);
    ret = system(set_time_buf);
    ret = system("hwclock -w");

    return ret;
}

int updataCurrentTime()
{
    struct tm *ptm_now;
    struct timeval tv;
    gettimeofday(&tv,0);

    local_sys_sec=tv.tv_sec;
    local_sys_us=tv.tv_usec;

    ptm_now = localtime(&(tv.tv_sec));
    g_OBJ_TIME.year   = ptm_now->tm_year + 1900;
    g_OBJ_TIME.mon    = ptm_now->tm_mon + 1;
    g_OBJ_TIME.day    = ptm_now->tm_mday;
    g_OBJ_TIME.week   = ptm_now->tm_wday;
    g_OBJ_TIME.hour   = ptm_now->tm_hour;
    g_OBJ_TIME.min    = ptm_now->tm_min;
    g_OBJ_TIME.sec    = ptm_now->tm_sec;
    g_OBJ_TIME.ms     = tv.tv_usec / 1000;

    return 0;
}

void  getLocalSecAndUs(unsigned int *t_sys_sec,unsigned int *t_sys_us)
{
    struct timeval tv;
    gettimeofday(&tv,0);
    *t_sys_sec=tv.tv_sec;
    *t_sys_us=tv.tv_usec;
    return ;
}

unsigned int getPassedMs(unsigned int t_sys_sec,unsigned int t_sys_us)
{
    struct timeval tv;
    unsigned int ms=0;
    gettimeofday(&tv,0);
    ms = (tv.tv_sec - t_sys_sec)*1000 + ((int)tv.tv_usec - (int)t_sys_us)/1000;
    return ms;
}


void refreshLocalTime()
{
    getLocalSecAndUs(&local_sys_sec,&local_sys_us);
}

unsigned int  getPassTimebyUTC(unsigned int last_utc)
{
    return (time(NULL) - last_utc);
}

UINT32 getMonoSec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (UINT32)ts.tv_sec;
}

UINT32 getPassTimebyMono(UINT32 last_mono_sec)
{
    return getMonoSec() - last_mono_sec;
}

unsigned char isLeapYear(int year)
{
    if(year % 4 != 0)
    {
        return 0;
    }
    else if(year % 100 != 0)
    {
        return 1;
    }
    else if(year % 400 == 0)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int  getDayNumOfMonth(int year,int month)
{
    int ret = 0;
    switch(month)
    {
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        ret = 31;
        break;
    case 4:
    case 6:
    case 9:
    case 11:
        ret = 30;
        break;
    case 2:
        if(isLeapYear(year))
        {
            ret = 29;
        }
        else
        {
            ret = 28;
        }
        break;
    }
    return ret;
}

void showTime(OBJ_TIME *time)
{
    printf("%04d-%02d-%02d %d %02d:%02d:%02d.%03d ",time->year,time->mon,time->day,time->week,time->hour,time->min,time->sec,time->ms);
}

UINT32 getRatePtOfDay()
{
    UINT32 sec;

    sec = time(NULL) + TZ_E8_SEC; //东8区
    sec = sec % SEC_ONE_DAY;

    return (sec / 1800);
}

extern 	int sys_get_tval(struct timeval *t_val)
{
#ifndef _WIN32
	gettimeofday(t_val, NULL);
#else
	SYSTEMTIME st;
	GetLocalTime(&st);
	t_val->tv_sec = (long)time(NULL);
	t_val->tv_usec = st.wMilliseconds * 1000;
#endif
	return 0;
}

extern 	int sys_bigger_tval(struct timeval *t_val1, struct timeval *t_val2)
{
	if (t_val1->tv_sec > t_val2->tv_sec)
		return 1;
	else if (t_val1->tv_sec == t_val2->tv_sec)
	{
		if (t_val1->tv_usec > t_val2->tv_usec)
			return 1;
	}
	return 0;
}
extern 	struct timeval sys_add_tvalUs(struct timeval *t_val,int iUs)
{
	struct timeval nval;
	nval.tv_usec=t_val->tv_usec + iUs;
	nval.tv_sec = t_val->tv_sec;
	if (nval.tv_usec >= 1000000)
	{
		nval.tv_usec -= 1000000;
		nval.tv_sec++;
	}
	return nval;
}

extern 	struct timeval sys_add_tvalnUs(struct timeval* t_val, int iUs)
{
	struct timeval nval;
	int t_sec, t_lsec;
	t_sec = iUs / 1000000;
	t_lsec = iUs % 1000000;
	nval.tv_usec = t_val->tv_usec + t_lsec;
	nval.tv_sec = t_val->tv_sec + t_sec;
	if (nval.tv_usec >= 1000000)
	{
		nval.tv_usec -= 1000000;
		nval.tv_sec++;
	}
	return nval;
}
