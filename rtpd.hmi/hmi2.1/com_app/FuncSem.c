#include    <sys/sem.h>
#include "TypeDefine.h"
#include "FuncSem.h"
#include "FuncNorm.h"

int getSem(char *sem_path,char sem_char,int init_val)
{
    int semid;
    key_t semkey;
    semun sem_union;
    sem_union.val = init_val;
    int result;

    semkey = ftok(sem_path,sem_char);
    if((semid = semget(semkey,1,0666|IPC_CREAT)) == -1)
    {
        printf("Failed to create sem!\n");
        //exit(1);
    }

    if((result = semctl(semid,0,SETVAL,sem_union)) == -1)
    {
        printf("Failed to init sem!\n");
        //exit(1);
    }

    return semid;
}
//创建（获得）信号量
int quickSemGet(key_t semkey)
{
    int semid;

    if((semid = semget(semkey,1,0666|IPC_CREAT)) == -1)
    {
        perror("Failed to create sem!\n");
        //exit(1);
    }
    return semid;
}

//初始化信号量
int quickSemInit(int semid,int init_val)
{
    semun sem_union;
    sem_union.val = init_val;
    int result;

    if((result = semctl(semid,0,SETVAL,sem_union)) == -1)
    {
        perror("Failed to init sem!\n");
        //exit(1);
    }
    return result;
}

//删除信号量
int quickSemDel(int semid)
{
    semun sem_union;
    int result;

    if((result = semctl(semid,0,IPC_RMID,sem_union)) == -1)
    {
        perror("Failed to del sem!\n");
        //exit(1);
    }
    return result;
}

//P操作 信号量
int quickSemP(int semid)
{
    struct sembuf sem_b;
    int result;
    sem_b.sem_num = 0;//0表示单个信号量
    sem_b.sem_op = -1;//P操作
    sem_b.sem_flg = SEM_UNDO;//如果进程没有释放信号量而退出，则系统自动释放；

    if((result= semop(semid,&sem_b,1)) == -1)
    {
        printf("Failed to operate P! Thread exit.\n");//,pthread_self());
        //pthread_exit(0);
    }
    return result;
}

//V操作 信号量
int quickSemV(int semid)
{
    struct sembuf sem_b;
    int result;
    sem_b.sem_num = 0;//0表示单个信号量
    sem_b.sem_op = 1;//V操作
    sem_b.sem_flg = SEM_UNDO;//如果进程没有释放信号量而退出，则系统自动释放；

    if((result= semop(semid,&sem_b,1)) == -1)
    {
        printf("Failed to operate V! Thread exit.\n");//,pthread_self());
        //pthread_exit(0);
    }
    return result;
}
