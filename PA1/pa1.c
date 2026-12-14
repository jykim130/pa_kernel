/*
 * pa1.c: list_head로 스택과 큐 만들기
 *
 * 이 파일만 수정한다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "list_head.h"

/* main.c에 있는 스택과 큐 */
extern struct list_head stack;
extern struct list_head queue;


/**
 * push_stack()
 *
 * 설명
 *   @string을 @stack의 맨 위에 넣는다.
 *   리스트의 앞과 뒤 중 어느 쪽을 맨 위로 할지는 직접 정한다.
 */
void push_stack(const char *string)
{
	/* TODO */
}


/**
 * pop_stack()
 *
 * 설명
 *   @stack의 맨 위 항목을 꺼내 문자열을 @buffer로 돌려준다.
 *   꺼낸 항목은 @stack에서 없앤다.
 *
 * 반환값
 *   꺼냈으면 0, 스택이 비어 있으면 -1
 */
int pop_stack(char *buffer)
{
	/* TODO */
	return -1;
}


/**
 * dump_stack()
 *
 * 설명
 *   @stack의 문자열을 맨 아래부터 맨 위까지 한 줄에 하나씩 출력한다.
 */
void dump_stack(void)
{
	/* TODO */
}


/**
 * enqueue()
 *
 * 설명
 *   @string을 @queue의 맨 뒤에 넣는다.
 */
void enqueue(const char *string)
{
	/* TODO */
}


/**
 * dequeue()
 *
 * 설명
 *   @queue의 맨 앞 항목을 꺼내 문자열을 @buffer로 돌려준다.
 *   꺼낸 항목은 @queue에서 없앤다.
 *
 * 반환값
 *   꺼냈으면 0, 큐가 비어 있으면 -1
 */
int dequeue(char *buffer)
{
	/* TODO */
	return -1;
}


/**
 * dump_queue()
 *
 * 설명
 *   @queue의 문자열을 맨 앞부터 맨 뒤까지 한 줄에 하나씩 출력한다.
 */
void dump_queue(void)
{
	/* TODO */
}
