#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fnv.h"
#include "hashmap.h"
#include "testutil.h"

static void test_function(size_t size) {
  char label[128];
  hashmap_t map = {0};

  if (create_map(&map, size, fnv1a64) != 0) {
    CHECK(0, label);
    return;
  }

  CHECK(map.cache != NULL, label);

  /* 1. Add first key-value pair */
  const char *key1 = "alpha";
  int val1 = 100;
  CHECK(set(&map, (const uint8_t *)key1, strlen(key1), &val1) == 0, label);

  /* 2. Add second key-value pair */
  const char *key2 = "beta";
  int val2 = 200;
  CHECK(set(&map, (const uint8_t *)key2, strlen(key2), &val2) == 0, label);

  /* 3. Retrieve both existing keys */
  int *got1 = get_key(&map, (const uint8_t *)"alpha", 5);
  CHECK(got1 != NULL && *got1 == 100, label);

  int *got2 = get_key(&map, (const uint8_t *)"beta", 4);
  CHECK(got2 != NULL && *got2 == 200, label);

  /* 4. Retrieve a key that is not there */
  void *missing = get_key(&map, (const uint8_t *)"gamma", 5);
  CHECK(missing == NULL, label);

  /* 5. Overwrite a key */
  val1 = 200;
  CHECK(set(&map, (const uint8_t *)key1, strlen(key1), &val1) == 0, label);

  got1 = get_key(&map, (const uint8_t *)"alpha", 5);
  CHECK(got1 != NULL && *got1 == 200, label);

  hashmap_free(&map);
}

static void test_map_null(void) {
  const char *key0 = "";
  int val0 = 50;
  CHECK(set(NULL, (const uint8_t *)key0, strlen(key0), &val0) == 1,
        "set on NULL map returns 1");

  int *got0 = get_key(NULL, (const uint8_t *)"", 0);
  CHECK(got0 == NULL, "get_key on NULL map returns NULL");
}

static void test_key_null(void) {
  hashmap_t map = {0};
  if (create_map(&map, 4, fnv1a64) != 0) {
    CHECK(0, "create_map succeeded for NULL key test");
    return;
  }
  CHECK(map.cache != NULL, "NULL key test: map.cache is non-NULL");

  int val1 = 50;
  CHECK(set(&map, NULL, 5, &val1) == 1, "set with NULL key returns 1");

  int *got1 = get_key(&map, NULL, 5);
  CHECK(got1 == NULL, "get_key with NULL key returns NULL");

  hashmap_free(&map);
}

static void test_length_zero(void) {
  hashmap_t map = {0};
  if (create_map(&map, 16, fnv1a64) != 0) {
    CHECK(0, "create_map succeeded for zero-length key test");
    return;
  }

  const char *key0 = "";
  int val0 = 50;
  CHECK(set(&map, (const uint8_t *)key0, strlen(key0), &val0) == 0,
        "set with empty key returns 0");

  int *got0 = get_key(&map, (const uint8_t *)"", 0);
  CHECK(got0 != NULL && *got0 == 50, "get_key with empty key returns 50");

  hashmap_free(&map);
}

static void test_create_map_invalid(void) {
  hashmap_t map;
  CHECK(create_map(NULL, 16, fnv1a64) == 1,
        "create_map with NULL map returns 1");
  CHECK(create_map(&map, 0, fnv1a64) == 1, "create_map with size 0 returns 1");
  CHECK(map.size == 0 && map.cache == NULL,
        "failed create_map leaves map inert");
  CHECK(set(&map, (const uint8_t *)"a", 1, NULL) == 1,
        "set on inert map returns 1");
  CHECK(get_key(&map, (const uint8_t *)"a", 1) == NULL,
        "get_key on inert map returns NULL");
  CHECK(set(NULL, (const uint8_t *)"a", 1, NULL) == 1,
        "set on NULL map returns 1");
  CHECK(get_key(NULL, (const uint8_t *)"a", 1) == NULL,
        "get_key on NULL map returns NULL");
  hashmap_free(&map);
  hashmap_free(NULL);
  CHECK(map.size == 0 && map.cache == NULL,
        "hashmap_free on inert map stays safe");
}

int main(void) {
  test_length_zero();
  test_function(16);
  test_function(1);
  test_map_null();
  test_key_null();
  test_create_map_invalid();

  printf("\n%d test(s) failed\n", g_fails);
  return g_fails ? 1 : 0;
}
