/*
 * main.c: 표준 입력에서 명령을 읽어 장치를 사용한다. 수정하지 않는다.
 *
 *   open                  장치 열기. fd는 3부터 붙는다
 *   close fd
 *   read fd 크기          크기는 1~100
 *   write fd 문자열
 *   lseek fd 위치
 *   ioctl fd size|clear|unknown
 *   badread fd 크기       잘못된 주소로 read
 *   badwrite fd 크기      잘못된 주소로 write
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"
#include "fs.h"

/* 장치 */
struct mem_device mem;

/* pa2.c에서 작성하는 함수 포인터 묶음 */
extern const struct file_operations mem_fops;


/*
 * 커널 쪽: 시스템 콜을 드라이버의 함수로 넘긴다
 */
#define FIRST_FD	3
#define MAX_FILES	8

static struct file *files[MAX_FILES];

static struct file *get_file(int fd)
{
	if (fd < FIRST_FD || fd >= FIRST_FD + MAX_FILES)
		return NULL;
	return files[fd - FIRST_FD];
}

static int sys_open(void)
{
	struct file *file;
	int i;

	for (i = 0; i < MAX_FILES; i++)
		if (!files[i])
			break;
	if (i == MAX_FILES)
		return -EMFILE;

	file = malloc(sizeof(*file));
	if (!file)
		return -ENOMEM;
	file->f_op = &mem_fops;
	file->f_pos = 0;
	files[i] = file;
	return FIRST_FD + i;
}

static int sys_close(int fd)
{
	struct file *file = get_file(fd);

	if (!file)
		return -EBADF;
	files[fd - FIRST_FD] = NULL;
	free(file);
	return 0;
}

static ssize_t sys_read(int fd, char __user *buf, size_t count)
{
	struct file *file = get_file(fd);
	loff_t pos;
	ssize_t ret;

	if (!file)
		return -EBADF;
	if (!file->f_op->read)
		return -EINVAL;
	pos = file->f_pos;
	ret = file->f_op->read(file, buf, count, &pos);
	if (ret >= 0)
		file->f_pos = pos;
	return ret;
}

static ssize_t sys_write(int fd, const char __user *buf, size_t count)
{
	struct file *file = get_file(fd);
	loff_t pos;
	ssize_t ret;

	if (!file)
		return -EBADF;
	if (!file->f_op->write)
		return -EINVAL;
	pos = file->f_pos;
	ret = file->f_op->write(file, buf, count, &pos);
	if (ret >= 0)
		file->f_pos = pos;
	return ret;
}

static loff_t sys_lseek(int fd, loff_t pos)
{
	struct file *file = get_file(fd);

	if (!file)
		return -EBADF;
	if (pos < 0 || pos > MEM_SIZE)
		return -EINVAL;
	file->f_pos = pos;
	return pos;
}

static long sys_ioctl(int fd, unsigned int cmd, unsigned long arg)
{
	struct file *file = get_file(fd);

	if (!file)
		return -EBADF;
	if (!file->f_op->unlocked_ioctl)
		return -ENOTTY;
	return file->f_op->unlocked_ioctl(file, cmd, arg);
}


/*
 * 앱 쪽: 명령을 읽어 시스템 콜을 부르고 결과를 출력한다
 */
#define BUFFER_SIZE	256
#define MAX_COUNT	100
#define BAD_ADDRESS	((char *)8)

static void print_result(const char *name, long ret)
{
	const char *error = "";

	switch (-ret) {
	case EBADF:	error = " EBADF"; break;
	case ENOMEM:	error = " ENOMEM"; break;
	case EFAULT:	error = " EFAULT"; break;
	case EINVAL:	error = " EINVAL"; break;
	case EMFILE:	error = " EMFILE"; break;
	case ENOTTY:	error = " ENOTTY"; break;
	case ENOSPC:	error = " ENOSPC"; break;
	}
	printf("%s: %ld%s", name, ret, error);
}

static void do_read(int fd, int count)
{
	char buffer[BUFFER_SIZE] = { 0 };
	ssize_t ret;
	int i;

	ret = sys_read(fd, buffer, count);
	print_result("read", ret);
	if (ret > 0)
		putchar(' ');
	for (i = 0; i < ret && i < count; i++) {
		if (buffer[i])
			putchar(buffer[i]);
		else
			printf("\\0");
	}
	for (i = count; i < BUFFER_SIZE; i++) {
		if (buffer[i]) {
			printf(" (요청한 크기를 넘어 복사함)");
			break;
		}
	}
	putchar('\n');
}

static void do_ioctl(int fd, const char *request)
{
	int size = -1;
	long ret;

	if (!strcmp(request, "size"))
		ret = sys_ioctl(fd, MEM_GET_SIZE, (unsigned long)&size);
	else if (!strcmp(request, "clear"))
		ret = sys_ioctl(fd, MEM_CLEAR, 0);
	else
		ret = sys_ioctl(fd, _IO('m', 99), 0);

	print_result("ioctl", ret);
	if (ret == 0 && !strcmp(request, "size"))
		printf(" %d", size);
	putchar('\n');
}

static int read_number(void)
{
	int number;

	if (scanf("%d", &number) != 1) {
		fprintf(stderr, "숫자가 필요합니다\n");
		exit(EXIT_FAILURE);
	}
	return number;
}

static int read_count(void)
{
	int count = read_number();

	if (count < 1 || count > MAX_COUNT) {
		fprintf(stderr, "크기는 1부터 %d까지입니다\n", MAX_COUNT);
		exit(EXIT_FAILURE);
	}
	return count;
}

int main(void)
{
	char command[16];
	char string[80];
	int fd;

	/* 도중에 죽어도 그때까지의 출력이 남도록 한 줄마다 내보낸다 */
	setvbuf(stdout, NULL, _IOLBF, BUFSIZ);

	while (scanf("%15s", command) == 1) {
		if (!strcmp(command, "open")) {
			print_result("open", sys_open());
			putchar('\n');
			continue;
		}

		fd = read_number();
		if (!strcmp(command, "close")) {
			print_result("close", sys_close(fd));
			putchar('\n');
		} else if (!strcmp(command, "read")) {
			do_read(fd, read_count());
		} else if (!strcmp(command, "write") && scanf("%79s", string) == 1) {
			print_result("write", sys_write(fd, string, strlen(string)));
			putchar('\n');
		} else if (!strcmp(command, "lseek")) {
			print_result("lseek", sys_lseek(fd, read_number()));
			putchar('\n');
		} else if (!strcmp(command, "ioctl") && scanf("%79s", string) == 1) {
			do_ioctl(fd, string);
		} else if (!strcmp(command, "badread")) {
			print_result("badread", sys_read(fd, BAD_ADDRESS, read_count()));
			putchar('\n');
		} else if (!strcmp(command, "badwrite")) {
			print_result("badwrite", sys_write(fd, BAD_ADDRESS, read_count()));
			putchar('\n');
		} else {
			fprintf(stderr, "잘못된 명령: %s\n", command);
			return EXIT_FAILURE;
		}
	}

	for (fd = FIRST_FD; fd < FIRST_FD + MAX_FILES; fd++)
		sys_close(fd);

	return EXIT_SUCCESS;
}
