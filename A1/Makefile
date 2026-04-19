CC = gcc
CFLAGS = -std=c99 -Wall -pedantic

all: rr

rr: rr.o
	$(CC) $(CFLAGS) rr.o -o rr

rr.o: rr.c
	$(CC) $(CFLAGS) -c rr.c

clean:
	rm -f rr rr.o
