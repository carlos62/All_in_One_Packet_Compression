CC      = gcc
CFLAGS  = -Wall -Wextra -Wshadow -O3 -std=c11
TARGET  = test_hex_dump
SRCS    = pihc.c test_hex_dump.c
OBJS    = $(SRCS:.c=.o)
HDRS    = pihc.h

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

