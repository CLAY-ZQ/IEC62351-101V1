#ifndef _GET_PUT_MARCO_H
#define _GET_PUT_MARCO_H


static inline unsigned char getCharM(char *data, int *offset)
{
    unsigned char value;    
    
    value=*(unsigned char *)(data+*offset);
    (*offset)++;
    
    return value;
}

static inline void putCharM(char *data,int *offset,unsigned char value)
{
    *(unsigned char*)(data+*offset)=value;
    (*offset)++;    
}

static inline unsigned short getInt16M(char *data, int *offset)
{
    unsigned short value;   
    
    value=*(unsigned short *)(data+*offset);
    (*offset)+=sizeof(short);
    
    return value;
}

static inline void putInt16M(char *data,int *offset,unsigned short value)
{
    *(unsigned short*)(data+*offset)=value;
    (*offset)+=sizeof(short);   
}

static inline unsigned long getInt32M(char *data, int *offset)
{
    unsigned long value;    
    
    value=*(unsigned long *)(data+*offset);
    (*offset)+=sizeof(long);
    
    return value;
}

static inline void putInt32M(char *data,int *offset,unsigned long value)
{
    *(unsigned long*)(data+*offset)=value;
    (*offset)+=sizeof(long);   
}

static inline void  putValueM(char *data,int *offset,char *value,int size)
{
	if (size==1)
		putCharM(data,offset,*(unsigned char*)value);
	else if (size==2)
		putInt16M(data,offset,*(unsigned short*)value);
	else if (size==4)
		putInt32M(data,offset,*(unsigned long*)value);
}


#endif
