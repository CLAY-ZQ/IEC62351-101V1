
 
#ifndef __INC_FD_H
#define __INC_FD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <sys/time.h>
#include <sys/types.h>
#include "enums.h"

#define MAX_FD		 	64
#define	MAX_BUF_LEN		4096
#define DISCNNT_TIME	20*1000

#define ACTIVE_NOW		1
#define ACTIVE_LATER	0

typedef struct
{
   	int		active;
   	int		fd;
   	int     start;
	int		rd_cursor;
	char	buf[MAX_BUF_LEN];
	void	(*read)(void *);
   	void	*arg;
   	time_t	last_active_time;
}FD;

extern FD	fdt[MAX_FD];
extern void fdSelect();
extern void initFdNode();
extern void enableFdNode();
extern void disableOneFdNode(int fd);
extern int  fdIsActive(int fd);
extern int  addFdNode(int fd,void (*func)(void *),void *arg,int is_active_now);
extern void delFdNode(int fd);
extern void updateFdActiveTime(int fd);
extern void addTimerTask(Uint32 period,void (*func)(void *),void *arg);
extern void myWait(int ms_unit);

#ifdef __cplusplus
}
#endif

#endif  /*__INC_FD_H*/
