TARGET	= pa2
OBJS	= main.o pa2.o

CC	= gcc
CFLAGS	= -g -O0 -std=gnu99 -Wall -Wno-unused-function -D_GNU_SOURCE
# 잘못된 메모리 접근을 실행 중에 찾아 준다
CFLAGS	+= -fsanitize=address -fno-omit-frame-pointer
LDFLAGS	= -fsanitize=address

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

%.o: %.c types.h fs.h uaccess.h
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: all test clean
test: $(TARGET)
	bash test.sh

clean:
	rm -f $(TARGET) *.o
