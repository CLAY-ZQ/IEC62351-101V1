/***************************************************************************
                          LBNODE.c  -  description
                             -------------------
    begin                : Sun Dec 9 2001
    copyright            : (C) 2001 by fengyd
    email                : yadongfeng@263.net
 ***************************************************************************/
#include "listbuf.h"
#include "app103.h"
void printListBufInfo(APP103 *dp);


struct LBC* createListBuf(enum LBTYPE type,int max_buf)
{
    struct LBC* lbcp;
    lbcp = (struct LBC *)calloc(1,sizeof(struct LBC));
    if(lbcp==NULL)
    {
        perror("IEC103 SYS: createListBuf");
        return lbcp;
    }
    lbcp->head    = NULL;
    lbcp->end     = NULL;
    lbcp->type    = type;
    lbcp->max_buf = max_buf;
    lbcp->buf_num = 0;
    lbcp->cur_prio = -1;
    return lbcp;
}

// 从尾部添加或者优先级插入
int addListBuf(APP103 *dp, struct LBC* lbcp,void* bufp,int prio,int size)
{
    struct LBNODE  *lbp, *lbp_temp;
    char           *buf = (char *)bufp;
    int            i;

    if(lbcp->type==REPLACE)
    {
        lbp     = lbcp->head;
        while(lbp!=NULL)
        {
            if(lbp->prio!=prio)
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
    
    if (lbcp->type == PRIORITY)       // 优先级插入模式
    {
        if((dp->prio_pos[prio].start==NULL)||(dp->prio_pos[prio].end==NULL))
        {//链表中没有当前优先级的报文
            for(i=(prio+1);i<FUN_MAX;i++)
            {
                if((dp->prio_pos[i].start!=NULL)&&(dp->prio_pos[i].end!=NULL))
                {//找到比当前优先级低的数据，插入到该数据的前面
                    lbp_temp = dp->prio_pos[i].start;
                    if(lbp_temp->prev)
                        lbp_temp->prev->next = lbp;
                    lbp->next = lbp_temp;
                    lbp->prev = lbp_temp->prev;
                    lbp_temp->prev = lbp;    
                    if(lbcp->head==lbp_temp)
                    {
                        lbcp->head = lbp;
                        lbcp->cur_prio = prio;
                    }
                    break;
                }
            }
            if(i==FUN_MAX)
            {//当前优先级为最低优先级,则在整个链表的末尾添加
                lbp_temp = lbcp->end;
                if(lbp_temp)
                {
                    lbp_temp->next = lbp;
                }
                else
                {                
                    dp->prio_pos[prio].start = lbp;
                    lbcp->head=lbp;
                    lbcp->cur_prio = prio;
                    lbcp->end =lbp;
                }
                lbp->next = NULL;
                lbp->prev = lbp_temp;
                lbcp->end = lbp;
            }
            dp->prio_pos[prio].start = lbp;
            dp->prio_pos[prio].end = lbp;
        }
        else
        {//直接插入到该优先级数据的末尾
            lbp_temp = dp->prio_pos[prio].end;
            if(lbp_temp->next)
            {
                lbp_temp->next->prev = lbp;
            }
            lbp->prev = lbp_temp;
            lbp->next = lbp_temp->next;
            lbp_temp->next = lbp;
            dp->prio_pos[prio].end = lbp;
            if(lbcp->end==lbp_temp)
            {
                lbcp->end = lbp;
            }
        }
        dp->prio_pos[prio].num++;
        
        lbp->size=size;
        lbp->prio=prio;
        for(i=0;i<lbp->size;i++) lbp->data[i] = buf[i];
        lbcp->buf_num++;
        //printListBufInfo(dp);
        return 2;
    }
    
    // “替代”、“添加”模式或者“优先级模式下优先级不高”，在末尾添加
    lbp->prev=lbcp->end;
    lbp->next=NULL;
    lbp->size=size;
    lbp->prio=prio;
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
void delListBuf(APP103 *dp, struct LBC* lbcp)
{
    struct LBNODE* lbp;
    int prio;
    
    if(!lbcp->head) return;

    if (lbcp->type == PRIORITY) 
    {
        prio = lbcp->head->prio;    
        if(dp->prio_pos[prio].start==dp->prio_pos[prio].end)
        {
            dp->prio_pos[prio].start = NULL;
            dp->prio_pos[prio].end = NULL;
        }
        else
        {
            dp->prio_pos[prio].start = dp->prio_pos[prio].start->next;
        }
        dp->prio_pos[prio].num--;
    }

    lbp=lbcp->head;
    if(lbcp->head==lbcp->end)  //buf_num==1
    {
        lbcp->head=NULL;
        lbcp->end =NULL;
        lbcp->cur_prio=-1;
    }
    else
    {
        lbcp->head=lbcp->head->next;
        lbcp->head->prev=NULL;
        lbcp->cur_prio=lbcp->head->prio;
    }
    lbcp->buf_num--;
    free(lbp);
    lbcp=0;
    //printListBufInfo(dp);
}

void delListBufByPtr(APP103 *dp, struct LBC* lbcp,struct LBNODE *ptr)
{
    if(!lbcp||!ptr) return;

    if(!ptr->prev)
    {
        delListBuf(dp, lbcp);
        return;
    }
    if(lbcp->end==ptr)lbcp->end=ptr->prev;
    ptr->prev->next=ptr->next;
    lbcp->buf_num--;
    free(ptr);
}

void delListBuflAll(APP103 *dp, struct LBC* lbcp)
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
//        PRINT_ERR_IEC103("delListBuflAll\n");

    if(!lbcp->head) return;
    while(lbcp->head)
    {
        delListBuf(dp, lbcp);
    }   

    return;
}


struct LBNODE * searchNode(struct LBC* lbcp, int prio)
{
    struct LBNODE *lbp;
    
    lbp = lbcp->head;
    while(lbp!=NULL)
    {
        if(lbp->prio==prio)return lbp;
        lbp = lbp->next;
    }
    return NULL;
}

void delNodebyKey(APP103 *dp, struct LBC* lbcp, int prio)
{
    struct LBNODE *lbp;

    if (lbcp->type == PRIORITY)
    {
        lbp = dp->prio_pos[prio].start;
        while(lbp!=NULL)
        {
            delListBuf(dp, lbcp);
            if(lbp==dp->prio_pos[prio].end)
            {
                break;
            }
            lbp = lbp->next;
        }
    }

    return;
}

void printListBufInfo(APP103 *dp)
{
    struct LBC* lbcp = dp->l1_list_buf;
    struct LBNODE *lbp;
    int i;
    
    printf("---listbuf start---\n");
    printf("listbuf num = %d,head=0x%x,end=0x%x\n",lbcp->buf_num,(int)(lbcp->head),(int)(lbcp->end));
    lbp = lbcp->head;
    while(lbp!=NULL)
    {
        printf("prio=%d,",lbp->prio);
        lbp = lbp->next;
    }
    printf("\n");
    printf("---priority start--\n");
    for(i=0;i<FUN_MAX;i++)
    {
        printf("%d: num=%d,start=0x%x,end=0x%x\n",i,dp->prio_pos[i].num,(int)(dp->prio_pos[i].start),(int)(dp->prio_pos[i].end));
    }
    printf("---listbuf end-----\n");
}
