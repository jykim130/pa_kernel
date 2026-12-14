/*
 * pa3.c: 여러 스레드가 함께 쓰는 큐 만들기
 *
 * 이 파일만 수정한다.
 */
#include <errno.h>
#include <stdio.h>

#include "types.h"
#include "list_head.h"
#include "slab.h"
#include "spinlock.h"

/* main.c에 있는 큐. 여러 스레드가 동시에 아래 함수들을 부른다 */
extern struct shared_queue queue;

/* main.c에 있는 함수. 꺼낸 값 하나를 처리한다 */
void handle_value(int value);


/**
 * enqueue()
 *
 * 설명
 *   @value를 @queue의 맨 뒤에 넣고 count를 1 늘린다.
 *
 * 반환값
 *   넣었으면 0, 메모리를 할당하지 못했으면 -ENOMEM
 */
int enqueue(int value)
{
	/* TODO */
	return -ENOMEM;
}


/**
 * dequeue()
 *
 * 설명
 *   @queue의 맨 앞 항목을 꺼내 값을 @value로 돌려주고 count를 1 줄인다.
 *
 * 반환값
 *   꺼냈으면 0, 큐가 비어 있으면 -1
 */
int dequeue(int *value)
{
	/* TODO */
	return -1;
}


/**
 * flush_queue()
 *
 * 설명
 *   @queue에 들어 있는 항목을 모두 꺼내, 넣은 순서대로 handle_value()에 값을 넘긴다.
 */
void flush_queue(void)
{
	/* TODO */
}
