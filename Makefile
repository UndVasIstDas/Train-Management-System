# variables
CC=gcc # compiler to use
CFLAGS=-Wall -g # compiler flags

# default rule
mst: mst.c
	$(CC) $(CFLAGS) mst.c -o mst -lpthread

clean:
	rm -f *.o
	rm -f mst