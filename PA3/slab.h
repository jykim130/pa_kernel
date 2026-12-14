/*
 * 리눅스 커널 include/linux/slab.h에서 PA3에 필요한 부분만
 * 사용자 프로그램에서 쓸 수 있게 만든 파일. 수정하지 않는다.
 */
#ifndef _LINUX_SLAB_H
#define _LINUX_SLAB_H

#include <stdlib.h>

#include "spinlock.h"

typedef enum {
	GFP_KERNEL,	/* 메모리가 부족하면 잠들어 기다릴 수 있다 */
	GFP_ATOMIC,	/* 잠들지 않는다 */
} gfp_t;

static inline void *kmalloc(size_t size, gfp_t flags)
{
	if (flags == GFP_KERNEL)
		might_sleep();
	return malloc(size);
}

static inline void kfree(const void *ptr)
{
	free((void *)ptr);
}

#endif
