/*
 * types.h: PA2에서 쓰는 자료구조와 ioctl 명령. 수정하지 않는다.
 */
#ifndef __TYPES_H__
#define __TYPES_H__

#include <sys/ioctl.h>
#include <sys/types.h>

#define MEM_SIZE 32	/* 장치가 저장할 수 있는 바이트 수 */

struct mem_device {
	size_t size;
	char data[MEM_SIZE];
};

#define MEM_CLEAR	_IO('m', 0)
#define MEM_GET_SIZE	_IOR('m', 1, int)

#endif
