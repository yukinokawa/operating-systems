CC = gcc
CFLAGS = -Wall -g -Ilib $(shell pkg-config --cflags json-c)
LDLIBS = $(shell pkg-config --libs json-c)
TARGET = simulator
SRCS = $(wildcard src/*.c)
POLICIES = FIFO SJF STCF AGING
INPUTS = $(basename $(notdir $(wildcard tests/*.json)))

all: $(TARGET)

$(TARGET): $(SRCS) $(wildcard lib/*.h)
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

test: $(TARGET)
	@failed=0; \
	for t in $(INPUTS); do \
		for p in $(POLICIES); do \
			if ./$(TARGET) -p $$p -f tests/$$t.json 2>&1 | cmp -s - tests/$$t.$$p.expected; then \
				echo "PASS $$t $$p"; \
			else \
				echo "FAIL $$t $$p"; failed=1; \
			fi; \
		done; \
	done; \
	exit $$failed

clean:
	rm -rf $(TARGET) *.dSYM

.PHONY: all test clean
