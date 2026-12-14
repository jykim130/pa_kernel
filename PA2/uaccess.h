/*
 * 리눅스 커널 include/linux/uaccess.h의 copy_to_user, copy_from_user를
 * 사용자 프로그램에서 쓸 수 있게 만든 파일. 수정하지 않는다.
 *
 * 인자와 반환값은 커널과 같다.
 */
#ifndef _LINUX_UACCESS_H
#define _LINUX_UACCESS_H

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

#define __user

/*
 * 사용자 주소는 시스템 콜로 접근한다. 잘못된 주소이면 실제 커널이 거부한다.
 * 커널 쪽 버퍼를 넘어서 접근하면 AddressSanitizer가 찾도록 memcpy를 거친다.
 */
static inline unsigned long copy_to_user(void __user *to, const void *from, unsigned long n)
{
	struct iovec local, remote = { to, n };
	void *bounce;
	ssize_t done;

	if (n == 0)
		return 0;
	bounce = malloc(n);
	if (!bounce)
		return n;
	memcpy(bounce, from, n);
	local.iov_base = bounce;
	local.iov_len = n;
	done = process_vm_writev(getpid(), &local, 1, &remote, 1, 0);
	free(bounce);
	return done < 0 ? n : n - done;
}

static inline unsigned long copy_from_user(void *to, const void __user *from, unsigned long n)
{
	struct iovec local, remote = { (void *)from, n };
	void *bounce;
	ssize_t done;

	if (n == 0)
		return 0;
	bounce = malloc(n);
	if (!bounce)
		return n;
	local.iov_base = bounce;
	local.iov_len = n;
	done = process_vm_readv(getpid(), &local, 1, &remote, 1, 0);
	if (done > 0)
		memcpy(to, bounce, done);
	free(bounce);
	return done < 0 ? n : n - done;
}

#endif
