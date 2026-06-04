
#ifndef _Syntax_H
#define _Syntax_H

//#include "parameter.h"

typedef union
{
	char c;
	long long ll;
	double d;
} UNION_DATA;

typedef struct syntax_node
{
	char  type;     //0==long 1==float 2==char
	UNION_DATA data;
	struct syntax_node *next;
} SYNTAX_NODE;
typedef struct
{
	SYNTAX_NODE *head;
} SYNTAX_STACK;

typedef struct
{
	char type;      //0==long 1==float 2==char
	UNION_DATA data;
} SYNTAX_VALUE;
//
//typedef struct
//{
//	long long index;
//	VALUE value;					
//}MACRO_ITEM;
//typedef struct
//{
//	int max_num;
//	int item_num;
//	int item_size;
//	int key_size;
//	int type;
//	int reserved;	
//	MACRO_ITEM item[1];
//}MACRO;
//
//typedef struct
//{
//	long long index;
//	double (*pfunc)(int , double *);
//	int   argc;
//}FUNCTION_ITEM;	
//
//typedef struct
//{
//	int max_num;
//	int item_num;
//	int item_size;
//	int key_size;
//	int type;
//	int reserved;	
//	FUNCTION_ITEM item[1];	
//}FUNCTION;
//
//extern int compareDouble(double f1,double f2);
//extern int readMacro(struct strstream * strp);
//extern int isMacro(char *expression);
//extern int getExpressionType(char *expression);
//extern int readSettingCallbackFunction();
//extern VALUE * calculateExpression(char* infix_expression);
//extern int calculateReferenceExpression(SETTINGROUP *group,SETTING *setting,struct setting_map_table *map);
//extern VALUE * calculateSettingExpression(SETTINGROUP **group,SETTING *setting,char *setting_value_expression,struct setting_map_table *map);
//extern char *calculateSignalDesc(SETTINGROUP **group,char *desc_expression,struct setting_map_table *map);
//extern void modifyValExpressionAttr(struct LBC *lbcp,ATTRIBUTE *attr,char calculated,struct setting_map_table *map);

extern SYNTAX_VALUE *calculateExpression(char*infix_expression);

#endif /* _Wave_H */
