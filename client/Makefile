#
# Makefile for 'client'
# CS50 project 'Nuggets'
#

PROG = client
OBJS = client.o
LIBS = ../support/support.a -lncurses

CFLAGS = -Wall -pedantic -std=c11 -ggdb -I../support
CC = gcc
MAKE = make

.PHONY: all clean test

############## default rule ##############
all: $(PROG)

############## client ##############
$(PROG): $(OBJS) ../support/support.a
	$(CC) $(CFLAGS) $^ $(LIBS) -o $@

client.o: client.c ../support/message.h ../support/log.h
	$(CC) $(CFLAGS) -c client.c

############## support library ##############
../support/support.a:
	$(MAKE) -C ../support

############## test ##########
test: all
	chmod +x testing.sh && bash -v testing.sh &> testing.out

############## clean ##############
clean:
	rm -f core
	rm -rf *~ *.o *.gch *.dSYM
	rm -f $(PROG)
	rm -f testing.out
