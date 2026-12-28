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
	$(CC) $(COVFLAGS) src/fnv.c test/test_fnv.c -o build/cov/test_fnv
	$(CC) $(COVFLAGS) src/fnv.c src/hashmap.c test/test_hashmap.c -o build/cov/test_hashmap
	$(CC) $(COVFLAGS) src/fnv.c src/hashmap.c test/test_hashmap_oom.c test/fail_alloc.c $(WRAP_ALLOC) -o build/cov/test_hashmap_oom
	./build/cov/test_fnv
	./build/cov/test_hashmap
	./build/cov/test_hashmap_oom
	gcov -o build/cov/test_fnv-fnv src/fnv.c
	gcov -o build/cov/test_hashmap-hashmap src/hashmap.c

clean:
	rm -rf build a.out *.gcov
