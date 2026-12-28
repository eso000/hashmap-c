CC ?= gcc

CFLAGS = -std=c11 -O2 -Iinclude -Wall -Wextra -Wpedantic -Werror
WRAPFLAGS = -Wl,--wrap=malloc,--wrap=free,--wrap=calloc
TESTFLAGS = -std=c11 -O2 -Iinclude -Wall -Wextra -Wpedantic -Werror $(WRAPFLAGS)
SANFLAGS = -std=c11 -O1 -g -Iinclude -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined
COVFLAGS = -std=c11 -O0 -g -Iinclude -Wall -Wextra -Wpedantic -Werror --coverage


.PHONY: test san cov clean

test:
	mkdir -p build
	$(CC) $(CFLAGS) src/fnv.c test/test_fnv.c -o build/test_fnv
	$(CC) $(TESTFLAGS) src/fnv.c src/hashmap.c test/test_hashmap.c -o build/test_hashmap
	./build/test_fnv
	./build/test_hashmap

san:
	mkdir -p build
	$(CC) $(SANFLAGS) src/fnv.c test/test_fnv.c -o build/test_fnv
	$(CC) $(SANFLAGS) $(WRAPFLAGS) src/fnv.c src/hashmap.c test/test_hashmap.c -o build/test_hashmap
	./build/test_fnv
	./build/test_hashmap

cov:
	rm -rf build/cov *.gcov
	mkdir -p build/cov
	$(CC) $(COVFLAGS) src/fnv.c test/test_fnv.c -o build/cov/test_fnv
	$(CC) $(COVFLAGS) $(WRAPFLAGS) src/fnv.c src/hashmap.c test/test_hashmap.c -o build/cov/test_hashmap
	./build/cov/test_fnv
	./build/cov/test_hashmap
	gcov -o build/cov/test_fnv-fnv src/fnv.c
	gcov -o build/cov/test_hashmap-hashmap src/hashmap.c

clean:
	rm -rf build a.out *.gcov

