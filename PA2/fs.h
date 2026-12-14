/*
 * 리눅스 커널 include/linux/fs.h에서 PA2에 필요한 부분만 옮긴 파일.
 * 이름과 함수의 모양은 커널과 같다. 수정하지 않는다.
 */
#ifndef _LINUX_FS_H
#define _LINUX_FS_H

#include <sys/types.h>

#include "uaccess.h"

struct file;

struct file_operations {
	ssize_t (*read)(struct file *file, char __user *buf, size_t count, loff_t *ppos);
	ssize_t (*write)(struct file *file, const char __user *buf, size_t count, loff_t *ppos);
	long (*unlocked_ioctl)(struct file *file, unsigned int cmd, unsigned long arg);
};

struct file {
	const struct file_operations *f_op;
	loff_t f_pos;
};

#endif
