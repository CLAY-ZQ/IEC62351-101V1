
#ifndef _LOGICFUNCS_H
#define _LOGICFUNCS_H

#define LOGICFUN_TASK_LEVEL   2
typedef struct
{
    Component *parent;
    STRING_ONE_STR *var_table;
    SIGNAL_VALUE **signal_in;
    IN_VALUE *old_value;
    int row_num;
    int *p_column_num;
    Uint8 *p_output;
    char keystr[16];
    char keystr_2_language[2][16];
}LOGICUNIT;

typedef struct
{
    #include "BaseComponent.h"
    
    LOGICUNIT and;
    LOGICUNIT or;
    LOGICUNIT xor;
    
}LOGICFUNCS;

LOGICFUNCS *newLogicFuncs(Component *Parent,const char *Name);
int initLogicFuncs(LOGICFUNCS* dp);
void runLogicAND(LOGICFUNCS* dp);
void runLogicOR(LOGICFUNCS* dp);
void runLogicXOR(LOGICFUNCS* dp);

#endif

