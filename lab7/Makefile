CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDLIBS = -pthread

all: rw cond

rw: rw.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

cond: cond.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f rw cond

.PHONY: all clean
