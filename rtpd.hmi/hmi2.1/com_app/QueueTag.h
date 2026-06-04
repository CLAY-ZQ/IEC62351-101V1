/*
 * @Author: clay
 * @Date: 2023-09-28 19:55:19
 * @LastEditors: clay
 * @LastEditTime: 2026-03-11 16:38:33
 * @FilePath: \IEC101_IEC62351-2026年3月11日114227\rtpd.hmi\hmi2.1\com_app\queue.h
 * @Description: 
 * 
 * Copyright (c) 2023 by ${git_name_email}, All Rights Reserved. 
 */

#ifndef QUEUE_H_
#define QUEUE_H_

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#ifdef MYQUEUE_USE_LOCK

#define	MYQUEUE_API_CREATELOCK(v)		do{(v)->lock = xSemaphoreCreateMutex();assert((v)->lock);}while(0);
#define MYQUEUE_API_DELETELOCK(v)		do{vSemaphoreDelete((v)->lock);}while(0);
#define	MYQUEUE_API_LOCK(v)				do{xSemaphoreTake((v)->lock, portMAX_DELAY);}while(0);
#define MYQUEUE_API_UNLOCK(v)			do{xSemaphoreGive((v)->lock);}while(0);
#else
#define	MYQUEUE_API_CREATELOCK(v)
#define MYQUEUE_API_DELETELOCK(v)
#define	MYQUEUE_API_LOCK(v)
#define MYQUEUE_API_UNLOCK(v)
#endif

#define debug_i(format,...)				/*printf(format"\n",##__VA_ARGS__)*/
#define NUM_IN_QUEUE(v)					((((v)->front) <= ((v)->rear))?(((v)->rear)-((v)->front)):(((v)->len)-((v)->front)+((v)->rear)))
#define LFET_NUM_IN_QUEUE(v)			((((v)->front) <= ((v)->rear))?((((v)->len)-1)-(((v)->rear)-((v)->front))):(((v)->front)-((v)->rear)-1))

struct QueueTag{
	void                *buffer;        /** 缓冲区	*/
	size_t              len;            /**	队列长度	*/
	size_t              size;          	/**	队列中单个项大小	*/
	size_t              front;          /**	头指针位置	*/
	size_t              rear;           /**	尾指针位置	*/
#ifdef MYQUEUE_USE_LOCK
	void   				*lock;         	/**	锁	*/
#endif
};

typedef struct QueueTag *queueHandle_t;

/**
 * @brief	创建队列
 * @param	队列长度
 * @param	队列节点大小
*/
queueHandle_t createQueue(size_t queueLen, size_t itemSize);
/**
 * @brief	删除对垒
 * @param	队列句柄
*/
void delQueue(queueHandle_t queue);
/**
 * @brief	查询队列中使用的节点个数
 * @param	队列句柄
*/
size_t queueNum(queueHandle_t queue);
size_t queueRemanentNum(queueHandle_t queue);
size_t queueCapacity(queueHandle_t queue);
bool queueIsFull(queueHandle_t queue);
bool queueIsEmpty(queueHandle_t queue);
bool queuePut(queueHandle_t queue, const void *buf, size_t num);
bool queueGet(queueHandle_t queue, const void *buf, size_t num);
bool queuePeek(queueHandle_t queue, const void *buf, size_t num, size_t offset);
bool queuePop(queueHandle_t queue, size_t num);
bool queuePopAll(queueHandle_t queue);
	



























#endif /* QUEUE_H_ */
