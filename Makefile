CC = gcc
CFLAGS = -Wall -Wextra -g

all: huedrops

huedrops: huedrops.o
	$(CC) $(CFLAGS) -o huedrops huedrops.o

huedrops.o: huedrops.h huedrops.c
	$(CC) $(CFLAGS) -c huedrops.c

.PHONY: clean
clean:
	rm -f *.o huedrops
