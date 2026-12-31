CC = gcc
CFLAGS = -Wall -Wextra -std=gnu99 -O2
TARGET = mini_shell
TESTS = $(basename $(notdir $(wildcard tests/*.in)))

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $@ $<

test: $(TARGET)
	@failed=0; \
	for t in $(TESTS); do \
		if HOME="$$PWD/tests/data" LC_ALL=C ./$(TARGET) < tests/$$t.in 2>&1 | cmp -s - tests/$$t.expected; then \
			echo "PASS $$t"; \
		else \
			echo "FAIL $$t"; failed=1; \
		fi; \
	done; \
	exit $$failed

clean:
	rm -rf $(TARGET) *.dSYM

.PHONY: all test clean
