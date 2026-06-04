
#ifndef __INC_HASHTABLE_H
#define __INC_HASHTABLE_H

#ifdef __cplusplus
extern "C" {
#endif

enum HashTableType{
    ENABLE_DUPLICATE,
    DISABLE_DUPLICATE
};

/*hash node*/
#ifdef MASTER
typedef long long KEY;
#elif defined OMAP_DSP
typedef unsigned int KEY;
#else
typedef unsigned long KEY;
#endif

typedef struct 
{
   KEY key;
}HASH_ITEM;

typedef struct 
{
    int max_num;
    int item_num;
    int item_size;
    int key_size;
    int type;
    int reserved;
    HASH_ITEM items[1];
}HASH_TABLE;

#ifdef MASTER
extern void checkHashIndexSame();
extern long long hashName(char *varName);
extern int delHashItem(HASH_TABLE *hash, int no);
extern int getHashItemNo(HASH_TABLE* hash,HASH_ITEM *item);
extern HASH_ITEM *searchHashItemWithName(HASH_TABLE *hash,char *name);
extern HASH_ITEM *insertDataHashItem(HASH_TABLE **hash_ptr,void *item,int *ret_insert_no);
#endif

extern HASH_TABLE *hashTableCreate(enum HashTableType type,int item_num,int key_size,int item_size);
extern HASH_ITEM  *searchHashItemWithIndex(HASH_TABLE *hash,KEY key);
extern HASH_ITEM  *insertHashItem(HASH_TABLE **hash_ptr,void *item,int *ret_insert_no);

#ifdef __cplusplus
}
#endif
#endif  //__INC_HASHTABLE_H
