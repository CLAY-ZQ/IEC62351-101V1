/*
 * @Author: clay
 * @Date: 2026-02-02 14:50:29
 * @LastEditors: clay
 * @LastEditTime: 2026-05-14 13:12:44
 * @FilePath: \IEC101_IEC62351-2026年5月12日134024\rtpd.hmi\hmi2.1\app_101S\inc\print_hex.h
 * @Description: 
 * 
 * Copyright (c) 2026 by ${git_name_email}, All Rights Reserved. 
 */
#ifndef _DEBUG_H
#define _DEBUG_H

#include <stdint.h>
#include <stdio.h>

#define ENABLE_DEBUG            1
#define TRACE_DEBUG(fmt, ...) do  { \
    if (ENABLE_DEBUG) printf("%s Line%d,%s "fmt"\r\n", __FILE__, __LINE__, __FUNCTION__, ##__VA_ARGS__); \
} while (0)

void printHex(const char *prifex, uint8_t *buffer, int len, uint8_t num);
































#endif
