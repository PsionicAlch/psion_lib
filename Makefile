CC = gcc
CFLAGS = -std=c99 -g -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror -fsanitize=address,undefined
LIB_SOURCES = $(wildcard psion_*.h)
TEST_SOURCES = $(wildcard tests/test_*.c)
TEST_BINARIES = $(patsubst tests/test_%.c,bin/test_%,$(TEST_SOURCES))

.PHONY: test clean

bin/test_%: tests/test_%.c $(LIB_SOURCES) tests/test_harness.h | bin
	$(CC) $(CFLAGS) $< -o $@

bin:
	mkdir -p bin

test: $(TEST_BINARIES)
	@for test_bin in $^; do \
		echo "Running $$test_bin"; \
		./$$test_bin || exit 1; \
	done

clean:
	rm -rf bin/
