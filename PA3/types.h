/*
 * types.h: PA3에서 쓰는 자료구조. 수정하지 않는다.
 */
#ifndef __TYPES_H__
#define __TYPES_H__

#include "list_head.h"
#include "spinlock.h"

struct entry {
	int value;
	struct list_head list;
};

struct shared_queue {
	spinlock_t lock;	/* entries와 count를 보호한다 */
	struct list_head entries;
	int count;
};

#endif
