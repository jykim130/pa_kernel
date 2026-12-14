/*
 * types.h: PA1에서 쓰는 자료구조. 수정하지 않는다.
 */
#ifndef __TYPES_H__
#define __TYPES_H__

#include "list_head.h"

#define MAX_BUFFER 80	/* 문자열 최대 길이. 끝의 '\0' 포함 */

struct entry {
	char *string;
	struct list_head list;
};

#endif
