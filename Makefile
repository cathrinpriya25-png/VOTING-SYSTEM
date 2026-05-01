CC = gcc
CFLAGS = -Wall -Wextra -g

all: aggregator voter

aggregator: aggregator.c common.h
	$(CC) $(CFLAGS) -o aggregator aggregator.c

voter: voter.c common.h
	$(CC) $(CFLAGS) -o voter voter.c

clean:
	rm -f aggregator voter /tmp/voting_fifo
