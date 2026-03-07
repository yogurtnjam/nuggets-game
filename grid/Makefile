# Make File for grid.c


CC = gcc
CFLAGS = -Wall -pedantic -std=c11 -ggdb

LIBS = -lm
OBJS = grid.o testing.o

testing: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o testing $(LIBS)

grid.o: grid.c grid.h
testing.o: testing.c grid.h

.PHONY: test

test: 
	./testing > testing.out 2>&1

valgrind: testing
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./testing 2>&1 >/dev/null

clean:
	rm -f testing testing.out *.o