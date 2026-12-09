CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDLIBS = -lrt

all: send read

send: send.c message.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

read: read.c message.h
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f send read

.PHONY: all clean
