CC = gcc
CFLAGS = -Wall -O2
OBJS = simulator.o log.o
POLICIES = RR LRU
INPUTS = $(basename $(notdir $(wildcard tests/*.txt)))

all: simulator

simulator: $(OBJS)
	$(CC) $(CFLAGS) -o simulator $(OBJS)

simulator.o: simulator.c log.h
log.o: log.c log.h

test: simulator
	@failed=0; \
	for t in $(INPUTS); do \
		for p in $(POLICIES); do \
			if ./simulator -p $$p -f tests/$$t.txt -l stdout 2>&1 | cmp -s - tests/$$t.$$p.expected; then \
				echo "PASS $$t $$p"; \
			else \
				echo "FAIL $$t $$p"; failed=1; \
			fi; \
		done; \
	done; \
	exit $$failed

clean:
	rm -f *.o simulator

.PHONY: all test clean
