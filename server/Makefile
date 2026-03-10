# Makefile for server directory
# Builds the Nuggets server binary.
#
# Team 2, CS50, Winter 2026

CC     = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -ggdb
LIBS   = -lm

# paths to support and grid
SUPPORT = ../support
GRID    = ../grid

# include paths
INCLUDES = -I$(SUPPORT) -I$(GRID)

.PHONY: all clean

all: server

# link server binary from object file + grid + support libraries
server: server.o $(GRID)/grid.a $(SUPPORT)/support.a
	$(CC) $(CFLAGS) $^ $(LIBS) -o $@

# compile server.c
server.o: server.c $(GRID)/grid.h $(SUPPORT)/message.h $(SUPPORT)/log.h
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# build grid library if not already built
$(GRID)/grid.a:
	$(MAKE) -C $(GRID)

# build support library if not already built
$(SUPPORT)/support.a:
	$(MAKE) -C $(SUPPORT)

clean:
	rm -f server server.o