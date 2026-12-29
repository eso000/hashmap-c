# hashmap-c

[![CI](https://github.com/eso000/hashmap-c/actions/workflows/ci.yml/badge.svg)](https://github.com/eso000/hashmap-c/actions/workflows/ci.yml)
![C11](https://img.shields.io/badge/language-C11-blue)
![dependencies](https://img.shields.io/badge/dependencies-none-brightgreen)

A small, dependency-free hash map in C11 using separate chaining, plus standalone
FNV-1 and FNV-1a hash functions. Supports binary keys and a caller-supplied hash
function.

## Features

- Separate-chaining hash map (`include/hashmap.h`, `src/hashmap.c`)
- Binary-safe keys: keys are `keylen` bytes, not NUL-terminated strings
- Caller-provided hash function; works out of the box with FNV-1 or FNV-1a
- Standalone FNV-1 and FNV-1a in 32-bit and 64-bit variants
  (`fnv132`, `fnv1a32`, `fnv164`, `fnv1a64` in `include/fnv.h`)

## Requirements

- A C11 compiler (`gcc` or `clang`)
- GNU `make`
- `gcov` for `make cov`
- `clang-format` for `make format` and `make format-check`
- A GNU-compatible linker supporting `-Wl,--wrap=...` for the test targets
  (`test`, `test-oom`, `san`, and `cov` all use it for allocation-failure
  injection). The library sources themselves do not use `--wrap`.

## Usage

The `Makefile` builds and runs tests; it does not produce a separate library
artifact. Compile `src/hashmap.c` and `src/fnv.c` directly into your program:

```c
/* example.c */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fnv.h"
#include "hashmap.h"

int main(void) {
  hashmap_t map = {0};
  const char *key = "answer";
  int value = 42;

  if (hashmap_create(&map, 64, fnv1a64) != 0) {
    fprintf(stderr, "hashmap_create failed\n");
    return 1;
  }

  if (hashmap_set(&map, (const uint8_t *)key, strlen(key), &value) != 0) {
    fprintf(stderr, "hashmap_set failed\n");
    hashmap_free(&map);
    return 1;
  }

  int *got = hashmap_get(&map, (const uint8_t *)key, strlen(key));
  if (got != NULL) {
    printf("%s = %d\n", key, *got);
  }

  hashmap_free(&map); /* frees internal storage, not `value` */
  return 0;
}
```

Build and run from the repository root:

```bash
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude \
  src/hashmap.c src/fnv.c example.c -o example
./example
```

## API

### Hash map (`hashmap.h`)

All `int`-returning operations use the same status codes: `0` on success, `1`
on invalid arguments (or an uninitialized / inert map), and `-1` on allocation
failure.

- `int hashmap_create(hashmap_t *map, size_t size, uint64_t (*hashfunction)(const uint8_t *data, size_t len))`
  Initializes a map with `size` buckets (note: `map->size` is the bucket count,
  not the number of entries) and the given hash function. `size` must be `> 0`
  and `hashfunction` non-NULL. On allocation failure, `map` is left inert
  (`size == 0`, `cache == NULL`, `hashfunction == NULL`) and safe to pass to
  `hashmap_free`. Invalid arguments leave an existing map unchanged. Calling
  `hashmap_create` on an already-populated map frees its previous internal
  storage first; caller-owned `val` pointers are **not** freed, so release them
  beforehand if needed.

- `int hashmap_set(hashmap_t *map, const uint8_t *key, size_t keylen, void *val)`
  Inserts `key` or overwrites `val` if the key already exists. Copies `keylen`
  bytes from `key` on insert; stores the `val` pointer without copying it.
  `map` must be an initialized map, `key` must be non-NULL (even when
  `keylen == 0`, so empty keys are supported), and `val` may be NULL. Returns
  `0` on success, `1` on invalid arguments or an uninitialized / inert map, or
  `-1` on allocation failure. Overwriting an existing key does not allocate.
  On failure, the map and its existing entries are unchanged and remain usable.

- `void *hashmap_get(const hashmap_t *map, const uint8_t *key, size_t keylen)`
  Returns the stored `val`, or NULL if the key is absent or arguments are
  invalid (`map == NULL`, inert map, or `key == NULL`).

- `int hashmap_has(const hashmap_t *map, const uint8_t *key, size_t keylen)`
  Membership check. Returns `1` if `key` is present in the map (even when its
  stored value is NULL), or `0` if the key is absent or arguments are invalid
  (`map == NULL`, inert map, or `key == NULL`). Designed for use directly in
  conditions: `if (hashmap_has(&map, key, keylen))`.

  **Missing keys and NULL values:** `hashmap_set` permits `val == NULL`, so
  `hashmap_get` returns NULL both when a key is absent and when it is present
  with a NULL value. Use `hashmap_has` to tell those cases apart, or avoid
  storing NULL values if you don't need to distinguish them. Neither
  `hashmap_get` nor `hashmap_has` allocates.

- `void hashmap_free(hashmap_t *map)`
  Frees the bucket array, entries, and copied keys, leaving the map inert
  (`size == 0`, `cache == NULL`, `hashfunction == NULL`). Does **not** free
  caller-owned `val` pointers. Safe to call on NULL, on an inert map, or more
  than once. Call `hashmap_create` again before reusing a freed map.

### FNV hashes (`fnv.h`)

```c
uint64_t fnv132(const uint8_t *data, size_t len);  /* 32-bit FNV-1  */
uint64_t fnv1a32(const uint8_t *data, size_t len); /* 32-bit FNV-1a */
uint64_t fnv164(const uint8_t *data, size_t len);  /* 64-bit FNV-1  */
uint64_t fnv1a64(const uint8_t *data, size_t len); /* 64-bit FNV-1a */
```

The 32-bit variants return their 32-bit result zero-extended in a `uint64_t`.
All four match the `hashfunction` signature expected by `hashmap_create`.

## Ownership and lifetime

- Keys are copied into the map, so the caller's key buffer does not need to
  outlive `hashmap_set`.
- Values are opaque pointers owned by the caller. Keep a value alive while the
  map references it, and free it yourself once it is overwritten or no longer
  needed (after `hashmap_free`).
- `hashmap_get` returns a borrowed value pointer (or NULL); the map never frees or
  manages the lifetime of values.

## Build, test, and development targets

Running `make` with no target is equivalent to `make test`.

```bash
make test          # build and run unit tests, then OOM injection tests
make test-oom      # run forced allocation-failure tests (linker --wrap)
make san           # run unit and OOM tests under AddressSanitizer and UBSan
make cov           # run instrumented tests and gcov; writes *.gcov in repo root
make format        # format C sources and headers in place with clang-format
make format-check  # verify formatting without modifying files
make clean         # remove build/, a.out, and *.gcov
```

## Known limitations

- Fixed bucket count chosen at creation; no automatic resizing or rehashing.
- No key removal API; entries can only be overwritten or freed with the map.
- Not thread-safe; external synchronization is required for concurrent access.

## License

MIT — see [LICENSE](LICENSE).
