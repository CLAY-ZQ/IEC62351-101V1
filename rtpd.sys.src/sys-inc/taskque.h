#ifndef __INCTASKQUEH
#define __INCTASKQUEH

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TASK
{
	void	(*	func)(void *);
	Component	*arg;
	struct TASK *next;
}TASK;

typedef struct	TASKQUE
{
	TASK	*head;
	TASK	*tail;
//	volatile int	exenow;	/*for common task list queue*/
}TASKQUE; 

#if CPU_TYPE == ADSP21469
extern 	unsigned long SP0_task_run_cnt;
extern 	unsigned long SP1_task_run_cnt;
extern 	unsigned long SP2_task_run_cnt;
extern 	unsigned long SP3_task_run_cnt;
extern 	unsigned long SP4_task_run_cnt;
extern 	unsigned long SP5_task_run_cnt;
extern  TASKQUE	*SP0_task,*SP1_task,*SP2_task,*SP3_task,*SP4_task,*SP5_task;
#endif

extern  Uint32  lvl1_task_cycle_time;
extern  Uint32  lvl2_task_cycle_time;
extern  Uint32  lvl3_task_cycle_time;
extern  Uint32  lvl4_task_cycle_time;

extern 	Uint32 task1_run_cnt;
extern 	Uint32 task2_run_cnt;
extern 	Uint32 task3_run_cnt;
extern 	Uint32 task4_run_cnt;
extern  TASKQUE	*lvl1_first_taskque, *lvl2_first_taskque, *level1,*level2,*level3,*level4;	

extern  unsigned char current_task_level;
extern  Uint32 current_task_cycle_time;
extern  Uint32 task_time_base;
extern  Uint32 current_time_hi;
extern  Uint32 current_time_lo;
extern  Uint32 current_time_10us;


#if CPU_TYPE == BLACKFIN || defined(NR1110_LIB) || (CPU_TYPE == CORTEXA9)
extern Uint32 lvl1_locked_real_time;
extern Uint32 lvl2_locked_real_time;
extern Uint32 lvl1_locked_int_time;
extern Uint32 lvl2_locked_int_time;
#endif

extern  Uint32 getTaskCycleTime(int task_lvl);
extern  void initTaskTimeRelation(void);
extern  void reSetTaskCycleTime(int task_lvl, int task_execute_cycle);
extern  int  addTask(int level,void(*)(),void*);
extern  int  addTaskQue(TASKQUE *,void (*)(),void *);
extern  int  addFirstTask(int level, void (*)(), void *);
extern  int  addLastTask(int level, void (*)(), void *);
extern  int  addFirstTaskque(TASKQUE *,void(*)(),void*);
extern	void taskSchedule(void);
extern  void linkLastTaskQue(void);
extern  int  initAllTaskQue(void);
extern  int	 destroyAllTaskQue(void);
extern  void recvTaskCycleTime(unsigned char source, int len,char *data);
#if CPU_TYPE == MPC5200
extern  int  newAppTask();
#endif

#ifdef __cplusplus
}
#endif

#endif
