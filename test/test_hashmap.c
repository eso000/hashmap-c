#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fnv.h"
#include "hashmap.h"

#include <errno.h>
#include <stdlib.h>

/* 1. Real standard library functions provided by the linker */
extern void *__real_malloc(size_t size);
extern void *__real_calloc(size_t nmemb, size_t size);
extern void __real_free(void *ptr);

/* 2. Fault-injection state */
static int should_fail = 0;
static int fails_malloc = 0;
static int malloc_calls = 0;
static int total_allocs = 0;
static int total_freed = 0;

static void reset_mem_count() {
    should_fail = 0;
    fails_malloc = 0;
    malloc_calls = 0;
    total_allocs = 0;
    total_freed = 0;
}

/* 3. Wrapped allocator functions */
void *__wrap_malloc(size_t size) {
    ++malloc_calls;
    if (should_fail) {
        ++fails_malloc;
        errno = ENOMEM;
        return NULL;
    }
    void *ptr = __real_malloc(size);
    if (ptr != NULL) {
        ++total_allocs;
         return ptr;
    }
    return NULL;
}

void *__wrap_calloc(size_t nmemb, size_t size){
    if (should_fail) {
        ++fails_malloc;
        errno = ENOMEM;
        return NULL;
    }
    void *ptr = __real_calloc(nmemb, size);
    if (ptr != NULL) {
        ++total_allocs;
         return ptr;
    }
    return NULL;
}

void __wrap_free(void *ptr){
    if (ptr == NULL)
        return;
    ++total_freed;
    __real_free(ptr);
}
void test_function(int size){
    reset_mem_count();

    hashmap_t map;
    assert(create_map(&map, size, fnv1a64) == 0);
    assert(map.cache != NULL);

    // 1. Add first key-value pair
    const char *key1 = "alpha";
    int val1 = 100;
    assert(set(&map, (const uint8_t *)key1, (int)strlen(key1), &val1) == 0);

    // 2. Add second key-value pair
    const char *key2 = "beta";
    int val2 = 200;
    assert(set(&map, (const uint8_t *)key2, (int)strlen(key2), &val2) == 0);

    // 3. Retrieve both existing keys
    int *got1 = get_key(&map, (const uint8_t *)"alpha", 5);
    assert(got1 != NULL && *got1 == 100);

    int *got2 = get_key(&map, (const uint8_t *)"beta", 4);
    assert(got2 != NULL && *got2 == 200);

    // 4. Retrieve a key that is not there
    void *missing = get_key(&map, (const uint8_t *)"gamma", 5);
    assert(missing == NULL);

    // 5. overrite a key
    val1 = 200;
    assert(set(&map, (const uint8_t *)key1, (int)strlen(key1), &val1) == 0);

    got1 = get_key(&map, (const uint8_t *)"alpha", 5);
    assert(got1 != NULL && *got1 == 200);

    hashmap_free(&map);
    assert(total_allocs == total_freed);
}
void test_map_null(){
    const char *key0 = "";
    int val0 = 50;
    assert(set(NULL, (const uint8_t *)key0, (int)strlen(key0), &val0) == 1);

    int *got0 = get_key(NULL, (const uint8_t *)"", 0);
    assert(got0 == NULL);
}

void test_key_null(){
    reset_mem_count();

    hashmap_t map;
    assert(create_map(&map, 4, fnv1a64) == 0);
    assert(map.cache != NULL);

    // 1. Add null key
    int val1 = 50;
    assert(set(&map, NULL, 5, &val1) == 1);
    //
    // 3. Retrieve null  key
    int *got1 = get_key(&map, NULL, 5);
    assert(got1 == NULL);

    hashmap_free(&map);
    assert(total_allocs == total_freed);
}

void test_length_zero(){
    reset_mem_count();
    hashmap_t map;
    assert(create_map(&map, 16, fnv1a64) == 0);
    const char *key0 = "";
    int val0 = 50;
    assert(set(&map, (const uint8_t *)key0, (int)strlen(key0), &val0) == 0);

    int *got0 = get_key(&map, (const uint8_t *)"", 0);
    assert(got0 != NULL && *got0 == 50);

    hashmap_free(&map);
    assert(total_allocs == total_freed);
}

void test_create_map_invalid(){
    reset_mem_count();
    hashmap_t map;
    assert(create_map(NULL, 16, fnv1a64) == 1);
    assert(create_map(&map, 0, fnv1a64) == 1);
    assert(map.size == 0 && map.cache == NULL);
    assert(set(&map, (const uint8_t *)"a", 1, NULL) == 1);
    assert(get_key(&map, (const uint8_t *)"a", 1) == NULL);
    assert(set(NULL, (const uint8_t *)"a", 1, NULL) == 1);
    assert(get_key(NULL, (const uint8_t *)"a", 1) == NULL);
    hashmap_free(&map);
    hashmap_free(NULL);
    assert(total_allocs == total_freed);
}

void test_malloc_fails(){
    reset_mem_count();
    hashmap_t map;
    assert(create_map(&map, 16, fnv1a64) == 0);
    should_fail = 1;
    const char *key0 = "";
    int val0 = 50;
    assert(set(&map, (const uint8_t *)key0, (int)strlen(key0), &val0) == -1);
    assert(fails_malloc == 1);
    should_fail = 0;
    hashmap_free(&map);
    assert(total_allocs == total_freed);
}

int main(void) {
    test_length_zero();
    test_function(16);
    test_function(1);
    test_map_null();
    test_key_null();
    test_create_map_invalid();

    test_malloc_fails();

    printf("All hashmap tests passed!\n");
    return 0;
}

