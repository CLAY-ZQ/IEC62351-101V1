/***************************************************************************
                          LBNODE.c  -  description
                             -------------------
    begin                : Sun Dec 9 2001
    copyright            : (C) 2001 by fengyd
    email                : yadongfeng@263.net
 ***************************************************************************/
#include "listbuf.h"
struct LBC* createListBuf(enum LBTYPE type,int max_buf)
{
    struct LBC* lbcp;
    lbcp = (struct LBC *)calloc(1,sizeof(struct LBC));
    if(lbcp==NULL)
    {
        perror("");
        return lbcp;
    }
    lbcp->head    = NULL;
    lbcp->end     = NULL;
    lbcp->type    = type;
    lbcp->max_buf = max_buf;
    lbcp->buf_num = 0;
    return lbcp;
}

// 从尾部添加
int addListBuf(struct LBC* lbcp,void* bufp,int key,int size)
{
    struct LBNODE  *lbp;
    char           *buf = (char *)bufp;
    int            i;

    if(lbcp->type==REPLACE)
    {
        lbp     = lbcp->head;
        while(lbp!=NULL)
        {
            if(lbp->key!=key)
            {
                lbp = lbp->next;
            }
            else
            {
                for(i=0;i<lbp->size;i++) lbp->data[i] = buf[i];
                return 0;
            }
        }
    }
    if((lbcp->buf_num+1)>=lbcp->max_buf)
        return -1;

    lbp=(struct LBNODE*)malloc(sizeof(struct LBNODE)+size);// 此处相当于将lbp->data[1]扩充为size+1
    if(lbp==NULL)   return -1;
    lbp->prev=lbcp->end;
    lbp->next=NULL;
    lbp->size=size;
    lbp->key=key;
    for(i=0;i<size;i++) lbp->data[i]=buf[i];
    if(lbcp->head==NULL)
    {
        lbcp->head=lbp;
        lbcp->end =lbp;
    }
    else
    {
        lbcp->end->next=lbp;
        lbcp->end=lbp;
    }
    lbcp->buf_num++;
    return 1;
}

// 从头部删除
void delListBuf(struct LBC* lbcp)
{
    struct LBNODE* lbp;
    if(!lbcp->head) return;

    lbp=lbcp->head;
    if(lbcp->head==lbcp->end)  //buf_num==1 or 0
    {
        lbcp->head=NULL;
        lbcp->end =NULL;
    }
    else
    {
        lbcp->head=lbcp->head->next;
        lbcp->head->prev=NULL;
    }
    lbcp->buf_num--;
    free(lbp);
    lbcp=0;
}

void delListBufByPtr(struct LBC* lbcp,struct LBNODE *ptr)
{
    if(!lbcp||!ptr) return;

    if(!ptr->prev)
    {
        delListBuf(lbcp);
        return;
    }
    if(lbcp->end==ptr)lbcp->end=ptr->prev;
    ptr->prev->next=ptr->next;
    lbcp->buf_num--;
    free(ptr);
}

void delListBuflAll(struct LBC* lbcp)
{
//    int cnt=0;
//
//    if(!lbcp->head) return;
//
//    while(lbcp->head && cnt<lbcp->max_buf)
//    {
//        delListBuf(lbcp);
//        cnt++;
//    }
//
//    if(lbcp->head || lbcp->buf_num)
//        printf("ERROR: delListBuflAll\n");

    if(!lbcp->head) return;
    while(lbcp->head)
    {
        delListBuf(lbcp);
    }   

    return;
}


struct LBNODE * searchNode(struct LBC* lbcp,unsigned int key)
{
    struct LBNODE *lbp;
    
    lbp = lbcp->head;
    while(lbp!=NULL)
    {
        if(lbp->key==key)return lbp;
        lbp = lbp->next;
    }
    return NULL;
}
