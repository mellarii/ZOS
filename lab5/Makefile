CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDLIBS = -pthread

all: mtx

mtx: mtx.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f mtx

.PHONY: all clean
