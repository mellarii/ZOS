CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDLIBS = -lrt -pthread

all: send read sem

send: send.c message.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

read: read.c message.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

sem: sem.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f send read sem

.PHONY: all clean
