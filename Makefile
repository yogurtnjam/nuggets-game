# Top-level Makefile for Nuggets
# Team 2, CS50, Winter 2026

MAKE = make

.PHONY: all clean

all:
	$(MAKE) -C support support.a 
	$(MAKE) -C grid grid.a
	$(MAKE) -C server
	$(MAKE) -C client

clean:
	$(MAKE) -C support clean
	$(MAKE) -C grid clean
	$(MAKE) -C server clean
	$(MAKE) -C client clean