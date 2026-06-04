/*
 * @Author: clay
 * @Date: 2025-06-20 21:10:09
 * @LastEditors: clay
 * @LastEditTime: 2025-06-20 21:28:21
 * @FilePath: \mpsoc\rtpd_sys_rc\rtpd.sys.src\master2.0\print_hex.c
 * @Description: 
 * 
 * Copyright (c) 2025 by ${git_name_email}, All Rights Reserved. 
 */
#include "print_hex.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>

void printHex(const char *prifex, uint8_t *buffer, int len, uint8_t num)
{
    if((NULL == buffer) || (len == 0)) return;

    int i;
    printf("[%s-%d][%s] ", __FILE__, __LINE__, prifex);
    for ( i = 0; i < len; i++)
    {
        if((i % 4) == 0) printf(" ");
        if((i % 16) == 0) printf("\n");
        printf("%02x ", buffer[i]);
    }
    printf("\t\n");
    return;
}









































