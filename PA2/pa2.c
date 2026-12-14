/*
 * pa2.c: 문자 장치 드라이버 만들기
 *
 * 이 파일만 수정한다.
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "types.h"
#include "fs.h"
#include "uaccess.h"

/* main.c에 있는 장치 */
extern struct mem_device mem;


/**
 * mem_read()
 *
 * 설명
 *   @mem의 *@ppos 위치부터 최대 @count 바이트를 @buf로 복사하고 *@ppos를 옮긴다.
 *
 * 반환값
 *   복사한 바이트 수. 더 읽을 내용이 없으면 0
 *   @buf가 잘못된 주소이면 -EFAULT
 */
static ssize_t mem_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	/* TODO */
	return 0;
}


/**
 * mem_write()
 *
 * 설명
 *   @buf에서 최대 @count 바이트를 @mem의 *@ppos 위치에 복사하고 *@ppos를 옮긴다.
 *   @mem에 들어가는 만큼만 쓴다.
 *
 * 반환값
 *   복사한 바이트 수. 쓸 자리가 하나도 없으면 -ENOSPC
 *   @buf가 잘못된 주소이면 -EFAULT
 */
static ssize_t mem_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	/* TODO */
	return -ENOSPC;
}


/**
 * mem_ioctl()
 *
 * 설명
 *   MEM_CLEAR     @mem의 내용을 모두 0으로 지우고 크기를 0으로 만든다.
 *   MEM_GET_SIZE  @mem의 크기를 @arg가 가리키는 int에 쓴다.
 *
 * 반환값
 *   성공하면 0, 모르는 @cmd이면 -ENOTTY
 *   @arg가 잘못된 주소이면 -EFAULT
 */
static long mem_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	/* TODO */
	return -ENOTTY;
}


const struct file_operations mem_fops = {
	/* TODO */
};
