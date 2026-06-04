#ifndef _asdu_h
#define _asdu_h

typedef unsigned char  addr_t;
struct  ASDU
{
    unsigned char   type;
    unsigned char   vsq;
    unsigned char   cot;
    addr_t  addr;
    unsigned char   data[250];
};

#endif
