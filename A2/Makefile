# DO NOT MODIFY MAKEFILE

CC = gcc
CFLAGS = -Wall -Wextra
DEBUG_FLAGS = -g -DDEBUG

SRC = src

all: bump freelist

bump: $(SRC)/bump.c $(SRC)/bump.h
	$(CC) $(CFLAGS) $(SRC)/bump.c -o bump

freelist: $(SRC)/freelist.c $(SRC)/freelist.h
	$(CC) $(CFLAGS) $(SRC)/freelist.c -o freelist

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(CFLAGS) $(DEBUG_FLAGS)" all

clean:
	rm -f bump freelist

.PHONY: all clean debug