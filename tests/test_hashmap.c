#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fnv.h"
#include "hashmap.h"
#include "testutil.h"

static void test_function(size_t size) {
    hashmap_t map = {0};

    if (hashmap_create(&map, size, fnv1a64) != 0) {
        CHECK(0, "map creation");
        return;
    }

    CHECK(map.cache != NULL, "map cache created");

    /* 1. Add first key-value pair */
    const char *key1 = "alpha";
    int val1 = 100;
    CHECK(hashmap_set(&map, (const uint8_t *)key1, strlen(key1), &val1) == 0,
          "adding first key-value pair");

    /* 2. Add second key-value pair */
    const char *key2 = "beta";
    int val2 = 200;
    CHECK(hashmap_set(&map, (const uint8_t *)key2, strlen(key2), &val2) == 0,
          "adding second key-value pair");

    /* 3. Retrieve both existing keys */
    int *got1 = hashmap_get(&map, (const uint8_t *)"alpha", 5);
    CHECK(got1 != NULL && *got1 == 100, "retrieving first key");

    int *got2 = hashmap_get(&map, (const uint8_t *)"beta", 4);
    CHECK(got2 != NULL && *got2 == 200, "retrieving second key");

    /* 4. Retrieve a key that is not there */
    void *missing = hashmap_get(&map, (const uint8_t *)"gamma", 5);
    CHECK(missing == NULL, "retrieving non existing key");

    /* 5. Overwrite a key */
    val1 = 200;
    CHECK(hashmap_set(&map, (const uint8_t *)key1, strlen(key1), &val1) == 0,
          "overwrite existing key");

    got1 = hashmap_get(&map, (const uint8_t *)"alpha", 5);
    CHECK(got1 != NULL && *got1 == 200, "checking overwrite was successful");

    hashmap_free(&map);
}

static void test_has_function(void) {
    hashmap_t map = {0};

    if (hashmap_create(&map, 1, fnv1a64) != 0) {
        CHECK(0, "map creation");
        return;
    }

    const char *key1 = "alpha";
    int val1 = 100;

    CHECK(hashmap_has(&map, (const uint8_t *)key1, strlen(key1)) == 0, "has on non existing key");
    CHECK(hashmap_has(NULL, (const uint8_t *)key1, strlen(key1)) == 0, "has on NULL map");

    CHECK(hashmap_set(&map, (const uint8_t *)key1, strlen(key1), &val1) == 0,
          "adding first key-value pair");
    CHECK(hashmap_has(&map, (const uint8_t *)key1, strlen(key1)) == 1, "has on existing key");

    const char *key2 = "beta";
    int val2 = 200;
    CHECK(hashmap_set(&map, (const uint8_t *)key2, strlen(key2), &val2) == 0,
          "adding second key-value pair");
    CHECK(hashmap_has(&map, (const uint8_t *)key1, strlen(key1)) == 1,
          "has on existing and chained key");

    hashmap_free(&map);
}

static void test_map_null(void) {
    const char *key0 = "";
    int val0 = 50;
    CHECK(hashmap_set(NULL, (const uint8_t *)key0, strlen(key0), &val0) == 1,
          "set on NULL map returns 1");

    int *got0 = hashmap_get(NULL, (const uint8_t *)"", 0);
    CHECK(got0 == NULL, "get on NULL map returns NULL");
}

static void test_key_null(void) {
    hashmap_t map = {0};
    if (hashmap_create(&map, 4, fnv1a64) != 0) {
        CHECK(0, "create_map succeeded for NULL key test");
        return;
    }
    CHECK(map.cache != NULL, "NULL key test: map.cache is non-NULL");

    int val1 = 50;
    CHECK(hashmap_set(&map, NULL, 5, &val1) == 1, "set with NULL key returns 1");

    int *got1 = hashmap_get(&map, NULL, 5);
    CHECK(got1 == NULL, "get with NULL key returns NULL");

    hashmap_free(&map);
}

static void test_length_zero(void) {
    hashmap_t map = {0};
    if (hashmap_create(&map, 16, fnv1a64) != 0) {
        CHECK(0, "create_map succeeded for zero-length key test");
        return;
    }

    const char *key0 = "";
    int val0 = 50;
    CHECK(hashmap_set(&map, (const uint8_t *)key0, strlen(key0), &val0) == 0,
          "set with empty key returns 0");

    int *got0 = hashmap_get(&map, (const uint8_t *)"", 0);
    CHECK(got0 != NULL && *got0 == 50, "get with empty key returns 50");

    hashmap_free(&map);
}

static void test_create_map_invalid(void) {
    hashmap_t map = {0};
    CHECK(hashmap_create(NULL, 16, fnv1a64) == 1, "create_map with NULL map returns 1");
    CHECK(hashmap_create(&map, 0, fnv1a64) == 1, "create_map with size 0 returns 1");
    CHECK(map.size == 0 && map.cache == NULL, "failed create_map leaves map inert");
    CHECK(hashmap_set(&map, (const uint8_t *)"a", 1, NULL) == 1, "set on inert map returns 1");
    CHECK(hashmap_get(&map, (const uint8_t *)"a", 1) == NULL, "get on inert map returns NULL");
    CHECK(hashmap_set(NULL, (const uint8_t *)"a", 1, NULL) == 1, "set on NULL map returns 1");
    CHECK(hashmap_get(NULL, (const uint8_t *)"a", 1) == NULL, "get on NULL map returns NULL");
    hashmap_free(&map);
    hashmap_free(NULL);
    CHECK(map.size == 0 && map.cache == NULL && map.hashfunction == NULL,
          "hashmap_free on inert map stays safe");
}

static void test_create_on_populated_map(void) {
    hashmap_t map = {0};
    int val = 42;

    CHECK(hashmap_create(&map, 1, fnv1a64) == 0, "initial create_map succeeds");
    CHECK(hashmap_set(&map, (const uint8_t *)"old", 3, &val) == 0, "old key inserted");

    /* Invalid arguments must not disturb the existing map. */
    CHECK(hashmap_create(&map, 0, fnv1a64) == 1, "create_map with size 0 returns 1");
    CHECK(hashmap_get(&map, (const uint8_t *)"old", 3) == &val,
          "invalid create_map preserves existing entries");

    /* Valid re-creation frees old internal storage and starts empty. */
    CHECK(hashmap_create(&map, 16, fnv1a64) == 0, "create_map on populated map succeeds");
    CHECK(hashmap_get(&map, (const uint8_t *)"old", 3) == NULL,
          "create_map on populated map clears old entries");
    CHECK(hashmap_set(&map, (const uint8_t *)"new", 3, &val) == 0,
          "new key inserted after re-creation");
    CHECK(hashmap_get(&map, (const uint8_t *)"new", 3) == &val,
          "new key retrievable after re-creation");

    hashmap_free(&map);
    CHECK(map.size == 0 && map.cache == NULL && map.hashfunction == NULL,
          "hashmap_free leaves map fully inert");
}

int main(void) {
    test_length_zero();
    test_function(16);
    test_function(1);
    test_map_null();
    test_key_null();
    test_create_map_invalid();
    test_create_on_populated_map();
    test_has_function();

    printf("\n%d test(s) failed\n", g_fails);
    return g_fails ? 1 : 0;
}
