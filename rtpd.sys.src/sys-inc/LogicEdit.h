/*
	LogicEdit.H
*/

#ifndef __INC_LOGICEDITH
#define __INC_LOGICEDITH

#include "uapcslave.h"
#include "Component.h"

typedef struct 
{
	#include "BaseComponent.h"  
	
	Uint8   logic_txt_exist;
	Uint32  run_cnt;    
} LogicEdit;

extern LogicEdit *newLogicEdit(Component *Parent,const char *Name);
extern int initLogicEdit(LogicEdit * dp);
extern void runLogicEdit(LogicEdit * dp);
#endif
