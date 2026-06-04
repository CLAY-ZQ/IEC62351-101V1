/*
 * @Author: clay
 * @Date: 2025-07-01 17:14:56
 * @LastEditors: clay
 * @LastEditTime: 2026-03-16 18:34:54
 * @FilePath: \IEC101_IEC62351-2026��3��11��114227\rtpd.hmi\hmi2.1\com_app\FuncClock.h
 * @Description: 
 * 
 * Copyright (c) 2025 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef _FUNC_CLOCK_H_
#define _FUNC_CLOCK_H_

#define TZ_E8_SEC   28800
#define SEC_ONE_DAY 86400
#define SEC_DIFF_1900_1970 2209017600L//2208988800L//2209017600L 8Сʱ 28800s

extern unsigned int local_sys_sec,local_sys_us;
extern OBJ_TIME g_OBJ_TIME;

extern void getTimeByUTC(OBJ_TIME *sys_time,time_t utc);
extern time_t getUTCByTime(OBJ_TIME *sys_time);
extern void getSysTime(OBJ_TIME *sys_time);//��ȡϵͳʱ��
extern void getSysTimeByTimeVal(OBJ_TIME *sys_time,struct timeval *tv);
extern void setSysTime(OBJ_TIME *sys_time);
extern void getLocalSecAndUs(unsigned int *t_sys_sec,unsigned int *t_sys_us);//��ȡϵͳʱ��
extern void refreshLocalTime();//ˢ��local_sys_sec,local_sys_us
extern unsigned int  getPassTimebyUTC(unsigned int last_utc);
extern UINT32 getMonoSec(void);
extern UINT32 getPassTimebyMono(UINT32 last_mono_sec);//��ȡϵͳ������UTCʱ�䣬��λs
extern unsigned char isLeapYear(int year);
extern int  getDayNumOfMonth(int year,int month);
extern int  checkTimeValid(OBJ_TIME *t_time);
extern unsigned int getPassedMs(unsigned int t_sys_sec,unsigned int t_sys_us);
extern void showTime(OBJ_TIME *time);
extern int updataCurrentTime();
extern UINT32 getRatePtOfDay();

extern 	int sys_get_tval(struct timeval *t_val);
extern 	int sys_bigger_tval(struct timeval *t_val1, struct timeval *t_val2);
extern 	struct timeval sys_add_tvalUs(struct timeval *t_val,int iUs);
extern 	struct timeval sys_add_tvalnUs(struct timeval* t_val, int iUs);
#endif
