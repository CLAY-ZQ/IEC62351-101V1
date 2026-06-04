#ifndef _SlaveExtInit_H
#define _SlaveExtInit_H


#ifdef __cplusplus
extern "C" {
#endif


#define SO_MAX_NUM 6

typedef struct
{
    char so_name[32];
    void *pHandle;
}SO_ITEM;

typedef struct
{
    int num;
    SO_ITEM item[1];    // 最大个数SO_MAX_NUM，实际成员个数根据SLAVE参数决定
}SO_FUNC;

extern int slaveExtSoNewComponent();
extern int slaveExtSoInitComponent();

#ifdef __cplusplus
}
#endif

#endif /* _SlaveExtInit_H */

