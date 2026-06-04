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
    unsigned int   key;
    int    size;
    unsigned char   data[1];
};

enum LBTYPE {REPLACE,APPEND};

struct LBC
{
    struct LBNODE *head;
    struct LBNODE *end;
    int           buf_num;
    int           max_buf;
    enum   LBTYPE type;
};

extern struct LBC *createListBuf(enum LBTYPE type,int max_buf);
extern int    addListBuf(struct LBC* lbcp,void* bufp,int key,int size);
extern void   delListBuf(struct LBC* lbcp);
extern void   delListBufByPtr(struct LBC* lbcp,struct LBNODE *ptr);
extern void   delListBuflAll(struct LBC* lbcp);
extern struct LBNODE * searchNode(struct LBC* lbcp,unsigned int key);

#ifdef __cplusplus
}
#endif

#endif
