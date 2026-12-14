/*
 * main.c: 표준 입력에서 명령을 읽어 pa1.c의 함수를 부른다. 수정하지 않는다.
 *
 *   push 문자열      스택에 넣기          enqueue 문자열   큐에 넣기
 *   pop              스택에서 꺼내기      dequeue          큐에서 꺼내기
 *   stack            스택 전체 출력       queue            큐 전체 출력
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "list_head.h"

/* 스택과 큐의 리스트 머리 */
LIST_HEAD(stack);
LIST_HEAD(queue);

/* pa1.c에서 작성하는 함수 */
void push_stack(const char *string);
int pop_stack(char *buffer);
void dump_stack(void);
void enqueue(const char *string);
int dequeue(char *buffer);
void dump_queue(void);

/* 명령 뒤의 문자열을 읽는다 */
static void read_string(char *string)
{
	if (scanf("%79s", string) != 1) {
		fprintf(stderr, "넣을 문자열이 없습니다\n");
		exit(EXIT_FAILURE);
	}
}

int main(void)
{
	char command[16];
	char string[MAX_BUFFER];
	char buffer[MAX_BUFFER];

	/* 도중에 죽어도 그때까지의 출력이 남도록 한 줄마다 내보낸다 */
	setvbuf(stdout, NULL, _IOLBF, BUFSIZ);

	while (scanf("%15s", command) == 1) {
		buffer[0] = '\0';

		if (!strcmp(command, "push")) {
			read_string(string);
			push_stack(string);
		} else if (!strcmp(command, "enqueue")) {
			read_string(string);
			enqueue(string);
		} else if (!strcmp(command, "pop")) {
			if (pop_stack(buffer) == 0)
				printf("pop: %s\n", buffer);
			else
				printf("pop: empty\n");
		} else if (!strcmp(command, "dequeue")) {
			if (dequeue(buffer) == 0)
				printf("dequeue: %s\n", buffer);
			else
				printf("dequeue: empty\n");
		} else if (!strcmp(command, "stack")) {
			printf("[stack]\n");
			dump_stack();
		} else if (!strcmp(command, "queue")) {
			printf("[queue]\n");
			dump_queue();
		} else {
			fprintf(stderr, "모르는 명령: %s\n", command);
			return EXIT_FAILURE;
		}
	}

	/* 남은 항목을 모두 꺼낸다 */
	while (!list_empty(&stack) && pop_stack(buffer) == 0)
		;
	while (!list_empty(&queue) && dequeue(buffer) == 0)
		;

	return EXIT_SUCCESS;
}
