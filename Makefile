# variables
CC=gcc # compiler to use
CFLAGS=-Wall -g # compiler flags

# default rule
mst: mts.c
	$(CC) $(CFLAGS) mts.c -o mts -lpthread

clean:
	rm -f *.o
	rm -f mts
