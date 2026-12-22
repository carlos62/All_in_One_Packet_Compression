CC      ?= gcc
CFLAGS   = -std=c11 -Wall -Wextra -Wpedantic -fno-strict-aliasing
OPTFLAGS = -O3 -march=native -DNDEBUG
DBGFLAGS = -O0 -g3 -fsanitize=address,undefined

SRCS     = LIC.c LIC_test.c
OBJS     = $(SRCS:.c=.o)
HDRS     = LIC.h prng.h Transfer_Rapit_MIA.h
TARGET   = LIC_test

.PHONY: all obj debug release check clean

all: release

# Erzeugt explizit LIC.o und LIC_test.o
obj: LIC.o

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) $(OPTFLAGS) -c $< -o $@

release: $(OBJS)
	$(CC) $(CFLAGS) $(OPTFLAGS) $(OBJS) -o $(TARGET)

debug: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(DBGFLAGS) $(SRCS) -o $(TARGET)_dbg

check: LIC.c $(HDRS)
	$(CC) $(CFLAGS) -O2 -fsyntax-only LIC.c

clean:
	rm -f $(TARGET) $(TARGET)_dbg $(OBJS)
