CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -g -Iinclude -Isrc
SRC = src/allocator.c
BUILD = build

.PHONY: all demo test clean

all: demo test

$(BUILD):
	mkdir -p $(BUILD)

demo: $(BUILD)
	$(CC) $(CFLAGS) $(SRC) examples/demo.c -o $(BUILD)/demo

test: $(BUILD)
	$(CC) $(CFLAGS) $(SRC) tests/test_allocator.c -o $(BUILD)/test_allocator
	./$(BUILD)/test_allocator

clean:
	rm -rf $(BUILD)
