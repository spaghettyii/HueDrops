CC = gcc
CFLAGS = -Wall -Wextra -g

all: huedrops

huedrops: huedrops.o
	$(CC) $(CFLAGS) -o huedrops huedrops.o

huedrops.o: board.h huedrops.h stack.h huedrops.c
	$(CC) $(CFLAGS) -c huedrops.c

board.o: utils.o board.h huedrops.h
	$(CC) $(CFLAGS) -c board.h

utils.o: utils.h
	$(CC) $(CFLAGS) -c utils.h

stack.o: huedrops.h stack.h utils.o huedrops.o
	$(CC) $(CFLAGS) -c stack.h

.PHONY: clean
clean:
	rm -f *.o huedrops
