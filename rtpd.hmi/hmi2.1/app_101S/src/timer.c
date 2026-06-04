/**
 * @Title: Timer.cpp
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "stdlib.h"

#include "timer.h"


struct _timer_info TMR_info_t[ TMR_CFG_MAX_TIMER_CNT ];
static int bModuleTmrStarted;
static struct itimerval value; //the current and old least time of timer
static struct itimerval ovalue;
static old_sigfunc	oldSigfunc;
static new_sigfunc newSigfunc;


void tmr_SignalFun(int arg)
{
    uint16_t i;
    for( i = 0; i < TMR_CFG_MAX_TIMER_CNT; i++ )
    {
        if (TMR_info_t[i].eState == TMR_eStateActivated)
        {
            TMR_info_t[i].elapsedMsec += TMR_CFG_MUL_TIMER_LEAST_PRECISE_MS;
            if(TMR_info_t[i].elapsedMsec >= TMR_info_t[i].intervalMsec)
            {
                #ifdef TMR_CFG_DEBUG_TIMER
                 //printf("%d elapsedMsec: %d    intervalMsec: %d\n", i, tmr_zStatus.TMR_info_t[i].elapsedMsec, tmr_zStatus.TMR_info_t[i].intervalMsec);
                //just for testing
                gettimeofday(&tmr_zStatus.TMR_info_t[i].endTime, NULL);

                //printf("msec: %ld\n", ( tmr_zStatus.TMR_info_t[i].endTime.tv_usec - tmr_zStatus.TMR_info_t[i].beginTime.tv_usec + ( tmr_zStatus.TMR_info_t[i].endTime.tv_sec - tmr_zStatus.TMR_info_t[i].beginTime.tv_sec ) * 100000 ) / 1000 );

                if ( abs(100 - ( ( tmr_zStatus.TMR_info_t[i].endTime.tv_usec - tmr_zStatus.TMR_info_t[i].beginTime.tv_usec +
                            ( tmr_zStatus.TMR_info_t[i].endTime.tv_sec - tmr_zStatus.TMR_info_t[i].beginTime.tv_sec ) * 100000 ) / 1000) ) >=2)
                   if (( tmr_zStatus.TMR_info_t[i].endTime.tv_usec - tmr_zStatus.TMR_info_t[i].beginTime.tv_usec +
                                ( tmr_zStatus.TMR_info_t[i].endTime.tv_sec - tmr_zStatus.TMR_info_t[i].beginTime.tv_sec ) * 100000 ) / 1000 > 0)
                    errorNum++;
                gettimeofday(&tmr_zStatus.TMR_info_t[i].beginTime, NULL);
                #endif

                if (TMR_info_t[i].ePerodicity == TMR_eProdicitySingleShot )
                {
                    TMR_info_t[i].eState = TMR_eStateExpired;
                }

                if( TMR_info_t[i].pfnCallback )
                {
                    TMR_info_t[i].pfnCallback( i, TMR_info_t[i].contxt);
                }

                TMR_info_t[i].elapsedMsec = 0uL;
            }
        }
    }
}

int TMR_Init()
{
    uint16_t ret;

    if ((oldSigfunc = signal(SIGALRM, tmr_SignalFun)) != SIG_ERR)
    {
        newSigfunc = tmr_SignalFun;

        value.it_value.tv_sec = TMR_CFG_MUL_TIMER_FIRST_SEC;
        value.it_value.tv_usec = TMR_CFG_MUL_TIMER_FIRST_USEC;
        value.it_interval.tv_sec = TMR_CFG_MUL_TIMER_RESET_SEC;
        value.it_interval.tv_usec = TMR_CFG_MUL_TIMER_RESET_USEC;
        if ( !(ret = setitimer(ITIMER_REAL, &value, &ovalue)) )
        {
            bModuleTmrStarted = 1;
        }
    }

    return bModuleTmrStarted;
}

int TMR_Shutdown()
{
    int   bRet = 0;

    if( bModuleTmrStarted )
    {
        if( ( signal( SIGALRM, oldSigfunc )) != SIG_ERR)
        {
            if ( !( setitimer(ITIMER_REAL, &ovalue, &value)) )
            {
//                memset(&tmr_zStatus, 0, sizeof(struct tmr_zStatus_t ));
                bRet = 1;
            }
        }
    }

    return bRet;
}


uint32_t TMR_CancleTimer(TMR_handle_t handle)
{
    uint32_t remainingtime = 0uL;

    if( bModuleTmrStarted )
    {
        if(handle >= 0 && handle <= TMR_CFG_MAX_TIMER_CNT)
        {
            remainingtime = TMR_info_t[handle].elapsedMsec;
            memset(&TMR_info_t[handle], 0, sizeof(TMR_info_t[handle]));
        }
    }

    return remainingtime;
}

TMR_handle_t TMR_SetTimer(uint32_t uIntervalMsec, int bIsPeriodic, TMR_pfnNotifier_t pfnCallback, void *contxt)
{
	TMR_handle_t    handle = TMR_CFG_INVALID_HANDLE;
	uint16_t        i;

	if( bModuleTmrStarted )
	{

		if(( pfnCallback != NULL ) && ( uIntervalMsec > 0))
		{
			for(i = 0; i < TMR_CFG_MAX_TIMER_CNT; i++)
			{
				if(TMR_info_t[i].eState != TMR_eStateInvalid)
				{
					continue;
				}

				memset(&TMR_info_t[i], 0, sizeof(TMR_info_t[i]));
				TMR_info_t[i].pfnCallback = pfnCallback;
				TMR_info_t[i].contxt = contxt;
				if (uIntervalMsec % TMR_CFG_MUL_TIMER_LEAST_PRECISE_MS > 0)
				{
					TMR_info_t[i].intervalMsec = ( uIntervalMsec / TMR_CFG_MUL_TIMER_LEAST_PRECISE_MS + 1 ) * TMR_CFG_MUL_TIMER_LEAST_PRECISE_MS;
				}
				else
				{
					TMR_info_t[i].intervalMsec = uIntervalMsec;
				}
				TMR_info_t[i].elapsedMsec = 0uL;
				TMR_info_t[i].eState = TMR_eStateActivated;
				if (bIsPeriodic)
				{
					TMR_info_t[i].ePerodicity = TMR_eProdicityMultiple;
				}
				else
				{
					TMR_info_t[i].ePerodicity = TMR_eProdicitySingleShot;
				}

				#ifdef TMR_CFG_DEBUG_TIMER
				//just for testing
				gettimeofday(&tmr_zStatus.TMR_info_t[i].beginTime, NULL);
				#endif

				handle = (TMR_handle_t)i;
				break;
			}
		}
	}

	return handle;
}

void TMR_SetupTimer(TMR_handle_t handle)
{
    if ((handle > TMR_CFG_MAX_TIMER_CNT)) return;
    TMR_info_t[handle].eState = TMR_eStateActivated;
}


int TMR_PauseTimer( TMR_handle_t handle)
{
    int  bRet = 0;

    if( ( bModuleTmrStarted ) &&
        ( handle >= 0u ) && ( handle < TMR_CFG_MAX_TIMER_CNT ))
    {

        if (( TMR_info_t[handle].eState == TMR_eStateInvalid ) ||
            ( TMR_info_t[handle].eState == TMR_eStateExpired ))
        {
            bRet = 0;
        }
        else if (TMR_info_t[handle].eState != TMR_eStatePaused)
        {
            TMR_info_t[handle].eState = TMR_eStatePaused;
            bRet = 1;
        }
        else
        {
            bRet = 1;
        }
    }

    return bRet;
}


int TMR_ResumeTimer( TMR_handle_t handle)
{
    int  bRet = 0;

    if( ( bModuleTmrStarted ) &&
        ( handle >= 0u ) && ( handle < TMR_CFG_MAX_TIMER_CNT ))
    {
        if (TMR_info_t[handle].eState == TMR_eStateInvalid || TMR_info_t[handle].eState == TMR_eStateExpired)
        {
            bRet = 0;
        }
        else if (TMR_info_t[handle].eState == TMR_eStatePaused)
        {
            TMR_info_t[handle].eState = TMR_eStateActivated;
            bRet = 1;
        }
        else
        {
            bRet = 1;
        }
    }

    return bRet;
}







