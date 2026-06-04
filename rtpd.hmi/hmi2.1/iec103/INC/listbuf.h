/***************************************************************************
                          listbuf.h  -  description
                             -------------------
    begin                : Sun Dec 9 2001
    copyright            : (C) 2001 by leehappy
    email                : leehappy00@mails.tsinghua.edu.cn
 ***************************************************************************/
#ifndef _listbuf_h
#define _listbuf_h

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

struct LBNODE
{
    struct LBNODE* prev;
    struct LBNODE* next;
    int   prio;
    int    size;
    unsigned char   data[1];
};

enum LBTYPE {REPLACE,APPEND,PRIORITY};
enum FUNTYPE {FUNSOE,FUNINIT,FUNGI,FUNCMD,FUNGS,FUNRCD,FUN_MAX};


//#define FUNSOE      0                                   // 突发报文
//#define FUNINIT     1                                   // 初始化\时间同步
//#define FUNGI       2                                   // 总查询
//#define FUNCMD      3                                   // 一般命令\监视方向闭锁
//#define FUNGS       4                                   // 通用分类服务
//#define FUNRCD      5                                   // 扰动数据
//#define FUN_MAX     (FUNRCD+1)

struct LBC
{
    struct LBNODE *head;
    struct LBNODE *end;
    int           buf_num;
    int           cur_prio;
    int           max_buf;
    enum   LBTYPE type;
};

extern struct LBC *createListBuf(enum LBTYPE type,int max_buf);
extern struct LBNODE * searchNode(struct LBC* lbcp,int key);

#ifdef __cplusplus
}
#endif

#endif
