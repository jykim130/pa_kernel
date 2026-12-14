/*
 * main.c: 표준 입력에서 명령을 읽어 pa3.c의 함수를 부른다. 수정하지 않는다.
 *
 *   enqueue 값        값 하나 넣기
 *   dequeue           값 하나 꺼내기
 *   flush             모두 꺼내 처리하기
 *   count             queue.count와 실제 항목의 수 출력
 *
 * 여러 스레드로 실행하는 명령. 스레드는 1~8개, 개수는 1~100000
 *   produce 스레드 개수             스레드마다 개수만큼 enqueue()
 *   consume 스레드                  큐가 빌 때까지 dequeue()
 *   run 스레드1 스레드2 개수        produce와 consume을 동시에 실행
 *   runflush 스레드1 스레드2 개수   run에서 dequeue() 대신 flush_queue()를 사용
 * consume, run, runflush는 꺼낸 값의 개수와 합을 출력한다.
 */
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "list_head.h"
#include "spinlock.h"

/* 큐 */
struct shared_queue queue = {
	.lock = __SPIN_LOCK_UNLOCKED(queue.lock),
	.entries = LIST_HEAD_INIT(queue.entries),
	.count = 0,
};

__thread int preempt_count;

/* pa3.c에서 작성하는 함수 */
int enqueue(int value);
int dequeue(int *value);
void flush_queue(void);

#define MAX_THREADS	8
#define MAX_NUMBER	100000

/* 스레드마다 처리한 값의 개수와 합 */
static __thread long handled_count;
static __thread long handled_sum;
static int print_values;

/* 꺼낸 값 하나를 처리한다. 커널에서 파일을 쓰는 일처럼 잠들 수 있다 */
void handle_value(int value)
{
	might_sleep();
	if (print_values)
		printf(" %d", value);
	handled_count++;
	handled_sum += value;
}


/*
 * 락 검사: queue.lock을 풀 때 queue의 상태를 저장해 두고, 다음에 락을 잡았을 때
 * 상태가 달라져 있으면 누군가 락을 잡지 않고 queue를 바꾼 것이다.
 */
static struct shared_queue saved = {
	.entries = LIST_HEAD_INIT(queue.entries),
	.count = 0,
};

static void check_queue(void)
{
	if (queue.entries.next != saved.entries.next ||
	    queue.entries.prev != saved.entries.prev || queue.count != saved.count)
		__bug("queue.lock을 잡지 않고 queue를 바꾼 곳이 있습니다");
}

void check_after_lock(spinlock_t *lock)
{
	if (lock == &queue.lock)
		check_queue();
}

void save_before_unlock(spinlock_t *lock)
{
	if (lock == &queue.lock)
		saved = queue;
}

static void check_unlocked(void)
{
	if (preempt_count)
		__bug("스핀락을 풀지 않고 함수에서 돌아왔습니다");
}

static int call_enqueue(int value)
{
	int ret = enqueue(value);

	check_unlocked();
	return ret;
}

static int call_dequeue(int *value)
{
	int ret = dequeue(value);

	check_unlocked();
	return ret;
}

static void call_flush_queue(void)
{
	flush_queue();
	check_unlocked();
}


/*
 * 여러 스레드로 실행하는 부분
 */
struct worker {
	pthread_t thread;
	int first;	/* produce: 넣을 첫 값 */
	int number;	/* produce: 넣을 개수 */
	long count;	/* consume: 꺼낸 개수 */
	long sum;	/* consume: 꺼낸 값의 합 */
};

static pthread_barrier_t start;
static int producing;	/* 아직 끝나지 않은 produce 스레드의 수 */

static void *produce_thread(void *arg)
{
	struct worker *w = arg;
	int i;

	pthread_barrier_wait(&start);
	for (i = 0; i < w->number; i++) {
		if (call_enqueue(w->first + i) != 0)
			break;
	}
	__atomic_sub_fetch(&producing, 1, __ATOMIC_SEQ_CST);
	return NULL;
}

static void *consume_thread(void *arg)
{
	struct worker *w = arg;
	int value, done;

	pthread_barrier_wait(&start);
	for (;;) {
		done = !__atomic_load_n(&producing, __ATOMIC_SEQ_CST);
		if (call_dequeue(&value) == 0) {
			w->count++;
			w->sum += value;
		} else if (done) {
			break;
		} else {
			sched_yield();
		}
	}
	return NULL;
}

static void *flush_thread(void *arg)
{
	struct worker *w = arg;
	int done;

	pthread_barrier_wait(&start);
	do {
		done = !__atomic_load_n(&producing, __ATOMIC_SEQ_CST);
		call_flush_queue();
		sched_yield();
	} while (!done);
	w->count = handled_count;
	w->sum = handled_sum;
	return NULL;
}

static void start_thread(struct worker *w, void *(*function)(void *))
{
	if (pthread_create(&w->thread, NULL, function, w) != 0) {
		perror("pthread_create");
		exit(EXIT_FAILURE);
	}
}

static void run_threads(const char *name, int producers, int number, int consumers,
			void *(*consume)(void *))
{
	struct worker p[MAX_THREADS] = { 0 }, c[MAX_THREADS] = { 0 };
	long count = 0, sum = 0;
	int i;

	producing = producers;
	pthread_barrier_init(&start, NULL, producers + consumers);

	for (i = 0; i < producers; i++) {
		p[i].first = i * number + 1;
		p[i].number = number;
		start_thread(&p[i], produce_thread);
	}
	for (i = 0; i < consumers; i++)
		start_thread(&c[i], consume);

	for (i = 0; i < producers; i++)
		pthread_join(p[i].thread, NULL);
	for (i = 0; i < consumers; i++) {
		pthread_join(c[i].thread, NULL);
		count += c[i].count;
		sum += c[i].sum;
	}
	pthread_barrier_destroy(&start);

	if (consumers)
		printf("%s: %ld %ld\n", name, count, sum);
}


static int read_number(int min, int max)
{
	int number;

	if (scanf("%d", &number) != 1 || number < min || number > max) {
		fprintf(stderr, "%d부터 %d까지의 숫자가 필요합니다\n", min, max);
		exit(EXIT_FAILURE);
	}
	return number;
}

static int list_length(void)
{
	struct entry *e;
	int length = 0;

	list_for_each_entry(e, &queue.entries, list)
		length++;
	return length;
}

int main(void)
{
	char command[16];
	int value, producers, consumers;

	/* 도중에 죽어도 그때까지의 출력이 남도록 한 줄마다 내보낸다 */
	setvbuf(stdout, NULL, _IOLBF, BUFSIZ);

	while (scanf("%15s", command) == 1) {
		if (!strcmp(command, "enqueue")) {
			if (call_enqueue(read_number(-1000000, 1000000)) != 0)
				printf("enqueue: error\n");
		} else if (!strcmp(command, "dequeue")) {
			if (call_dequeue(&value) == 0)
				printf("dequeue: %d\n", value);
			else
				printf("dequeue: empty\n");
		} else if (!strcmp(command, "flush")) {
			printf("flush:");
			print_values = 1;
			call_flush_queue();
			print_values = 0;
			printf("\n");
		} else if (!strcmp(command, "count")) {
			printf("count: %d %d\n", queue.count, list_length());
		} else if (!strcmp(command, "produce")) {
			producers = read_number(1, MAX_THREADS);
			run_threads("produce", producers, read_number(1, MAX_NUMBER), 0, NULL);
		} else if (!strcmp(command, "consume")) {
			consumers = read_number(1, MAX_THREADS);
			run_threads("consume", 0, 0, consumers, consume_thread);
		} else if (!strcmp(command, "run") || !strcmp(command, "runflush")) {
			producers = read_number(1, MAX_THREADS);
			consumers = read_number(1, MAX_THREADS);
			run_threads(command, producers, read_number(1, MAX_NUMBER), consumers,
				    !strcmp(command, "run") ? consume_thread : flush_thread);
		} else {
			fprintf(stderr, "모르는 명령: %s\n", command);
			return EXIT_FAILURE;
		}
		check_queue();
	}

	/* 남은 항목을 모두 꺼낸다 */
	while (!list_empty(&queue.entries) && call_dequeue(&value) == 0)
		;

	return EXIT_SUCCESS;
}
