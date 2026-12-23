CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -O2 -I.

build/test_nation_name: nation_name.c test/test_nation_name.c nation_name.h
	mkdir -p build
	$(CC) $(CFLAGS) nation_name.c test/test_nation_name.c -o $@

test: build/test_nation_name
	./build/test_nation_name

clean:
	rm -rf build

.PHONY: test clean
