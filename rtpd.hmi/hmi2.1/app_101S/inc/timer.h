/**
 * @Title: Timer.h
 */

#ifndef TIMER_H_
#define TIMER_H_


#include <stdint.h>
#include <sys/time.h>
#include <signal.h>


#define TMR_CFG_MAX_TIMER_CNT           (32u)
#define TMR_CFG_INVALID_HANDLE          (TMR_CFG_MAX_TIMER_CNT)

typedef uint16_t TMR_handle_t;

typedef uint16_t (* TMR_pfnNotifier_t) ( TMR_handle_t handle, void* pvCtx );
typedef void (* old_sigfunc)(int);
typedef void (* new_sigfunc)(int);


#define TMR_CFG_MUL_TIMER_RESET_SEC     (0u)
#define TMR_CFG_MUL_TIMER_RESET_USEC    (10000u)
#define TMR_CFG_MUL_TIMER_FIRST_SEC     (TMR_CFG_MUL_TIMER_RESET_SEC)
#define TMR_CFG_MUL_TIMER_FIRST_USEC    (TMR_CFG_MUL_TIMER_RESET_USEC)
#define TMR_CFG_MUL_TIMER_LEAST_PRECISE_MS  (TMR_CFG_MUL_TIMER_FIRST_SEC * 1000 + TMR_CFG_MUL_TIMER_RESET_USEC / 1000)

/**
 * 定义定时器的一些状态
*/
typedef enum TMR_eState_t
{
    TMR_eStateInvalid = 0u,     //无效状态
    TMR_eStateActivated,        //激活状态
    TMR_eStatePaused,           //暂停状态
    TMR_eStateExpired           //过期的

}TMR_eState_t;
/**
 * 定时器类型
 */
typedef enum TMR_ePerodicity_t
{
    TMR_eProdicitySingleShot = 0u,		//单次定时器
    TMR_eProdicityMultiple,				//周期定时器
}TMR_ePerodicity_t;


struct _timer_info
{
    TMR_eState_t        eState; //   the current and old state of timer 【定时器状态】
    TMR_ePerodicity_t   ePerodicity; // the ePerodicity of timer, throwaway or periodic   【定时器类型：单次或者周期性】
    uint32_t            intervalMsec;//  the times of least timer   【定时器中断时间，单位毫秒】
    uint32_t            elapsedMsec; //    0 ~ interval, auto incremented with every least time gone 【定时递增】

    TMR_pfnNotifier_t   pfnCallback; // timer callback function;    【定时器超时处理函数】
    void *              contxt; // callback function's param    【回调函数上下文参数】

    #ifdef TMR_CFG_DEBUG_TIMER
    //Test timer accuracy, just for testing
    struct timeval      beginTime;
    struct timeval      endTime;
    #endif
};


int TMR_Init(void);
int TMR_Shutdown ( void );
uint32_t TMR_CancleTimer( TMR_handle_t handle);
TMR_handle_t TMR_SetTimer(uint32_t uIntervalMsec, int bIsPeriodic, TMR_pfnNotifier_t pfnCallback, void *contxt);
/**
 * @brief   启动定时器
 * @param   定时器句柄
*/
void TMR_SetupTimer(TMR_handle_t handle);
int TMR_PauseTimer( TMR_handle_t handle);
int TMR_ResumeTimer( TMR_handle_t handle);
static void tmr_SignalFun(int arg);























#endif /* TIMER_H_ */
