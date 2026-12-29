CC ?= gcc

CFLAGS = -std=c11 -O2 -Iinclude -Wall -Wextra -Wpedantic -Werror
SANFLAGS = -std=c11 -O1 -g -Iinclude -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined
COVFLAGS = -std=c11 -O0 -g -Iinclude -Wall -Wextra -Wpedantic -Werror --coverage
WRAP_ALLOC = -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free

.PHONY: test test-oom san cov clean

test:
	mkdir -p build
	$(CC) $(CFLAGS) src/fnv.c test/test_fnv.c -o build/test_fnv
	$(CC) $(CFLAGS) src/fnv.c src/hashmap.c test/test_hashmap.c -o build/test_hashmap
	./build/test_fnv
	./build/test_hashmap
	$(MAKE) test-oom

test-oom:
	mkdir -p build
	$(CC) $(CFLAGS) src/fnv.c src/hashmap.c test/test_hashmap_oom.c test/fail_alloc.c $(WRAP_ALLOC) -o build/test_hashmap_oom
	./build/test_hashmap_oom

san:
	mkdir -p build
	$(CC) $(SANFLAGS) src/fnv.c test/test_fnv.c -o build/test_fnv
	$(CC) $(SANFLAGS) src/fnv.c src/hashmap.c test/test_hashmap.c -o build/test_hashmap
	./build/test_fnv
	./build/test_hashmap
	$(CC) $(SANFLAGS) src/fnv.c src/hashmap.c test/test_hashmap_oom.c test/fail_alloc.c $(WRAP_ALLOC) -o build/test_hashmap_oom
	./build/test_hashmap_oom

cov:
	rm -rf build/cov *.gcov
	mkdir -p build/cov
	$(CC) $(COVFLAGS) -c src/fnv.c -o build/cov/fnv.o
	$(CC) $(COVFLAGS) -c src/hashmap.c -o build/cov/hashmap.o
	$(CC) $(COVFLAGS) -c test/fail_alloc.c -o build/cov/fail_alloc.o
	$(CC) $(COVFLAGS) build/cov/fnv.o test/test_fnv.c -o build/cov/test_fnv
	$(CC) $(COVFLAGS) build/cov/fnv.o build/cov/hashmap.o test/test_hashmap.c -o build/cov/test_hashmap
	$(CC) $(COVFLAGS) build/cov/fnv.o build/cov/hashmap.o build/cov/fail_alloc.o test/test_hashmap_oom.c $(WRAP_ALLOC) -o build/cov/test_hashmap_oom
	./build/cov/test_fnv
	./build/cov/test_hashmap
	./build/cov/test_hashmap_oom
	gcov -o build/cov src/fnv.c
	gcov -o build/cov src/hashmap.c

clean:
	rm -rf build a.out *.gcov

FORMAT_DIRS := src include test
FORMAT_FILES := $(shell find $(FORMAT_DIRS) -type f \( -name '*.c' -o -name '*.h' \) 2>/dev/null)


format:
	clang-format -i $(FORMAT_FILES)

format-check:
	clang-format --dry-run --Werror $(FORMAT_FILES)
