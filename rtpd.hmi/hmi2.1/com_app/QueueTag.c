/*
 * Queue.cpp
 *
 *  Created on: 2023��2��24��
 *      Author: Administrator
 */

#include "QueueTag.h"
#include <assert.h>
#include <stdio.h>

static  __attribute__((always_inline)) inline size_t minn(size_t a, size_t b) 
{
	return a<b ? a : b;
}

static void *myQueue_memcpy(void *dst, const void *src, size_t n) 
{
	return memcpy(dst,src,n);
}


queueHandle_t createQueue(size_t queueLen, size_t itemSize)
{
	queueHandle_t handle;

	if((0==queueLen) || (0==itemSize)) 
	{
		debug_i("create queue,len=%d,ItemSize=%d",queue_len,item_size);
		return NULL;
	}
	handle = (queueHandle_t)calloc(1,sizeof(struct QueueTag));
	if(handle != NULL){
		handle->size = itemSize;
		handle->len = queueLen;
		handle->buffer = malloc((handle->size) * (handle->len));
		assert(handle->buffer);
		handle->front = handle->rear = 0;
		MYQUEUE_API_CREATELOCK(handle);
		MYQUEUE_API_UNLOCK(handle);
		printf("queue create success \n");
	}
	return handle;
}

void delQueue(queueHandle_t queue){
	if(NULL == queue) {
		return;
	}
	MYQUEUE_API_LOCK(queue);
	free(queue->buffer);
	MYQUEUE_API_UNLOCK(queue);
	MYQUEUE_API_DELETELOCK(queue);
	free(queue);
}

size_t queueNum(queueHandle_t queue){
	if(NULL == queue) {
		return 0;
	}
	MYQUEUE_API_LOCK(queue);
	size_t num_in_queue = NUM_IN_QUEUE(queue);
	MYQUEUE_API_UNLOCK(queue);
	return num_in_queue;
}

size_t queueRemanentNum(queueHandle_t queue){
	if(NULL == queue) {
		return 0;
	}
	MYQUEUE_API_LOCK(queue);
	size_t left_num_in_queue = LFET_NUM_IN_QUEUE(queue);
	MYQUEUE_API_UNLOCK(queue);
	return left_num_in_queue;
}

size_t queueCapacity(queueHandle_t queue){
	return (NULL==queue)?0:(queue->len - 1);
}

bool queueIsFull(queueHandle_t queue){
	if(NULL == queue) {
		return false;
	}
	return (queueNum(queue)  == ((queue->len)-1));
}

bool queueIsEmpty(queueHandle_t queue){
	return (NULL==queue)?false:(0==queueNum(queue));
}

bool queuePut(queueHandle_t queue, const void *buf, size_t num){

	if((NULL==queue) || (NULL==queue->buffer) || (NULL==buf) || (0==num)) {
		debug_i("put queue=%p,buf=%p,num=%d",queue,buf,num);
		return false;
	}
	bool rt = false;
	MYQUEUE_API_LOCK(queue);
	size_t left_num_in_queue = LFET_NUM_IN_QUEUE(queue);
	if (num <= left_num_in_queue) {
		size_t templen = minn((queue->len) - (queue->rear), num);
		if (templen > 0) {
			myQueue_memcpy((char *)(queue->buffer) + (queue->rear)*(queue->size), buf, templen*(queue->size));
		}
		if (num > templen) {
			myQueue_memcpy((char *)(queue->buffer), (char *)buf + templen*(queue->size), (num - templen)*(queue->size));
		}
		queue->rear = (queue->rear + num) % (queue->len);
		// p->rear += num;
		// if (p->rear >= p->len) {
		// 	p->rear -= p->len;
		// }
		rt = true;
	}else {
		debug_i("put failed, num=%d,left=%d,front=%d,rear=%d,len=%d", num, left_num_in_queue, queue->front, queue->rear, queue->len);
	}
	MYQUEUE_API_UNLOCK(queue);
	return rt;
}


bool queueGet(queueHandle_t queue, const void *buf, size_t num)
{
	if((NULL==queue) || (NULL==queue->buffer) || (NULL==buf) || (0==num)) {
		debug_i("get queue=%p,buf=%p,num=%d",queue,buf,num);
		return false;
	}
	bool rt = false;
	MYQUEUE_API_LOCK(queue);
	size_t num_in_queue = NUM_IN_QUEUE(queue);
	if (num <= num_in_queue) {
		size_t templen = minn((queue->len) - (queue->front), num);
		if (templen > 0) {
			myQueue_memcpy((char *)buf, (char *)(queue->buffer) + (queue->front)*(queue->size), templen*(queue->size));
		}
		if (num > templen) {
			myQueue_memcpy((char *)buf + templen*(queue->size), queue->buffer, (num - templen)*(queue->size));
		}
		queue->front = (queue->front + num) % (queue->len);
		// p->front += num;
		// if (p->front >= p->len) {
		// 	p->front -= p->len;
		// }
		rt = true;
	}else {
		debug_i("get failed, num=%d,inQueue=%d,front=%d,rear=%d,len=%d", num, num_in_queue, queue->front, queue->rear, queue->len);
	}
	MYQUEUE_API_UNLOCK(queue);
	return rt;
}


bool queuePeek(queueHandle_t queue, const void *buf, size_t num, size_t offset){
	if((NULL==queue) || (NULL==queue->buffer) || (NULL==buf) || (0==num)) {
		debug_i("peek queue=%p,buf=%p,num=%d",queue,buf,num);
		return false;
	}
	bool rt = false;
	MYQUEUE_API_LOCK(queue);
	size_t num_in_queue = NUM_IN_QUEUE(queue);
	if ((offset + num) <= num_in_queue) {
		size_t temp_front = (queue->front) + offset;
		size_t templen = minn((queue->len) - temp_front, num);
		if (templen > 0) {
			myQueue_memcpy((char *)buf, (char *)(queue->buffer) + temp_front*(queue->size), templen*(queue->size));
		}
		if (num > templen) {
			myQueue_memcpy((char *)buf + templen*(queue->size), queue->buffer, (num - templen)*(queue->size));
		}
		rt = true;
	}else {
		debug_i("get failed, num=%d,inQueue=%d,front=%d,rear=%d,len=%d", num, num_in_queue, queue->front, queue->rear, queue->len);
	}
	MYQUEUE_API_UNLOCK(queue);
	return rt;
}


bool queuePop(queueHandle_t queue, size_t num){
	if((NULL==queue) || (0==num)) {
		debug_i("pop queue=%p,num=%d",queue,num);
		return false;
	}
	bool rt = true;
	MYQUEUE_API_LOCK(queue);
	size_t num_in_queue = NUM_IN_QUEUE(queue);
	if(num <= num_in_queue) {
		queue->front = (queue->front + num) % (queue->len);
	}else {
		rt = false;
		debug_i("pop failed, num=%d,inQueue=%d,front=%d,rear=%d,len=%d",num,num_in_queue,queue->front,queue->rear,queue->len);
	}
	MYQUEUE_API_UNLOCK(queue);
	return rt;
}

bool queuePopAll(queueHandle_t queue){
	if(NULL == queue) {
		return false;
	}
	MYQUEUE_API_LOCK(queue);
	queue->front = queue->rear;
	MYQUEUE_API_UNLOCK(queue);
	return true;
}



















