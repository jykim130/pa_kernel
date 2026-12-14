/*
 * 리눅스 커널 include/linux/spinlock.h에서 PA3에 필요한 부분만
 * 사용자 프로그램에서 쓸 수 있게 만든 파일. 수정하지 않는다.
 *
 * spin_lock()과 spin_unlock()의 사용법은 커널과 같다. 커널의 디버그 옵션을 켰을 때처럼
 * 락을 잘못 쓰면 BUG 메시지와 호출 위치를 출력하고 멈춘다.
 */
#ifndef _LINUX_SPINLOCK_H
#define _LINUX_SPINLOCK_H

#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <sanitizer/common_interface_defs.h>

typedef struct {
	int locked;
	void *owner;	/* 락을 잡은 스레드 */
} spinlock_t;

#define __SPIN_LOCK_UNLOCKED(name) { 0, NULL }
#define DEFINE_SPINLOCK(name) spinlock_t name = __SPIN_LOCK_UNLOCKED(name)

/* 이 스레드가 잡고 있는 스핀락의 수. main.c에 있다 */
extern __thread int preempt_count;

/* 락이 보호하는 데이터를 검사하는 함수. main.c에 있다 */
void check_after_lock(spinlock_t *lock);
void save_before_unlock(spinlock_t *lock);

static inline void __bug(const char *message)
{
	fprintf(stderr, "BUG: %s\n", message);
	__sanitizer_print_stack_trace();
	abort();
}

static inline void spin_lock_init(spinlock_t *lock)
{
	lock->locked = 0;
	lock->owner = NULL;
}

static inline void spin_lock(spinlock_t *lock)
{
	int spins = 0;

	if (__atomic_load_n(&lock->owner, __ATOMIC_RELAXED) == &preempt_count)
		__bug("이미 잡은 스핀락을 다시 잡으려고 했습니다");

	/* 락을 잡기 직전에 다른 스레드가 먼저 실행되는 경우를 자주 만든다 */
	sched_yield();

	/* 락이 풀릴 때까지 CPU를 쓰면서 계속 확인한다 */
	while (__atomic_exchange_n(&lock->locked, 1, __ATOMIC_ACQUIRE)) {
		/*
		 * 커널에서는 락을 잡은 동안 다른 작업으로 바뀌지 않는다.
		 * 일반 프로그램은 바뀔 수 있어서, 오래 기다리면 CPU를 양보한다.
		 */
		if (++spins % 1000 == 0)
			sched_yield();
	}
	__atomic_store_n(&lock->owner, &preempt_count, __ATOMIC_RELAXED);
	preempt_count++;
	check_after_lock(lock);
}

static inline void spin_unlock(spinlock_t *lock)
{
	if (__atomic_load_n(&lock->owner, __ATOMIC_RELAXED) != &preempt_count)
		__bug("잡지 않은 스핀락을 풀려고 했습니다");

	save_before_unlock(lock);
	preempt_count--;
	__atomic_store_n(&lock->owner, NULL, __ATOMIC_RELAXED);
	__atomic_store_n(&lock->locked, 0, __ATOMIC_RELEASE);
}

/* 잠들 수 있는 함수의 맨 앞에서 부른다 */
static inline void might_sleep(void)
{
	if (preempt_count)
		__bug("스핀락을 잡은 채 잠들 수 있는 함수를 불렀습니다");
}

#endif
