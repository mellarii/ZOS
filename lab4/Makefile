CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDLIBS = -lrt

all: num1 num2

num1: num1.c message.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

num2: num2.c message.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f num1 num2

.PHONY: all clean
