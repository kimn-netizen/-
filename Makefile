# Windows에서 gcc는 실행 파일에 .exe를 붙이므로 이름에 .exe까지 적어야 make가 파일을 인식함
TARGET = marble.exe
SRCS = main.c smm_object.c smm_database.c
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -g -Wall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)