TARGET	= pa1
OBJS	= main.o pa1.o

CC	= gcc
CFLAGS	= -g -O0 -std=gnu99 -Wall
# 잘못된 메모리 접근과 free 누락을 실행 중에 찾아 준다
CFLAGS	+= -fsanitize=address -fno-omit-frame-pointer
LDFLAGS	= -fsanitize=address

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

%.o: %.c types.h list_head.h
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: all test clean
test: $(TARGET)
	bash test.sh

clean:
	rm -f $(TARGET) *.o
