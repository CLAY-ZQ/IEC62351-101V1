#ifndef _FUNC_SEM_MOUDLE_
#define _FUNC_SEM_MOUDLE_

#ifdef _cplusplus
extern "C" {
#endif

    typedef union
    {
        int val;				//<= value for SETVAL
        struct semid_ds *buf;		//<= buffer for IPC_STAT & IPC_SET
        unsigned short int *array;		//<= array for GETALL & SETALL
        struct seminfo *__buf;		//<= buffer for IPC_INFO
    } semun;

    extern int getSem(char *sem_path,char sem_char,int init_val);
//创建（获得）信号量
    extern int quickSemGet(key_t semkey);
//初始化信号量
    extern int quickSemInit(int semid,int init_val);
//删除信号量
    extern int quickSemDel(int semid);
//P操作 信号量
    extern int quickSemP(int semid);
//V操作 信号量
    extern int quickSemV(int semid);

#ifdef _cplusplus
}
#endif

#endif
