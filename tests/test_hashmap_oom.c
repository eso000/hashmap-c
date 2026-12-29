#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fail_alloc.h"
#include "fnv.h"
#include "hashmap.h"
#include "testutil.h"

/*
 * Each operation performs a small, fixed number of allocations. Fail each one
 * in turn and require the operation to report failure without crashing or
 * leaking, and to leave the map in a safe state.
 */

static void check_create_map_failures(void) {
    long live_before = fail_alloc_live();

    for (long index = 0;; ++index) {
        hashmap_t map = {0};

        fail_alloc_arm(index);
        int rc = hashmap_create(&map, 16, fnv1a64);
        int triggered = fail_alloc_triggered();
        fail_alloc_disarm();

        if (!triggered) {
            CHECK(rc == 0, "create_map disarmed: returns 0");
            CHECK(map.cache != NULL && map.size == 16, "create_map disarmed: map initialized");
            hashmap_free(&map);
            CHECK(fail_alloc_live() == live_before, "create_map disarmed: no leak");
            return;
        }

        CHECK(rc == -1, "create_map reports allocation failure");

        CHECK(map.size == 0 && map.cache == NULL && map.hashfunction == NULL,
              "create_map leaves map inert on allocation failure");

        /* Failure must leave the map inert and safe to free. */
        hashmap_free(&map);

        CHECK(fail_alloc_live() == live_before, "create_map frees partial allocations on failure");
    }
}

static void check_set_new_item_failures(void) {
    const char *key = "alpha";
    int value = 42;
    long live_before = fail_alloc_live();

    for (long index = 0;; ++index) {
        hashmap_t map = {0};
        if (hashmap_create(&map, 16, fnv1a64) != 0) {
            CHECK(0, "create_map succeeded for set OOM test setup");
            return;
        }

        fail_alloc_arm(index);
        int rc = hashmap_set(&map, (const uint8_t *)key, (int)strlen(key), &value);
        int triggered = fail_alloc_triggered();
        fail_alloc_disarm();

        if (!triggered) {
            CHECK(rc == 0, "set disarmed: returns 0");
            int *got = hashmap_get(&map, (const uint8_t *)key, (int)strlen(key));
            CHECK(got != NULL && *got == 42, "set disarmed: key retrievable");
            hashmap_free(&map);
            CHECK(fail_alloc_live() == live_before, "set disarmed: no leak");
            return;
        }

        CHECK(rc == -1, "set reports allocation failure");

        /* A failed insert must not leave a partially-built entry behind. */
        CHECK(hashmap_get(&map, (const uint8_t *)key, (int)strlen(key)) == NULL,
              "failed set leaves no partial entry");

        hashmap_free(&map);

        CHECK(fail_alloc_live() == live_before, "set frees partial allocations on failure");
    }
}

int main(void) {
    check_create_map_failures();
    check_set_new_item_failures();

    printf("\n%d test(s) failed\n", g_fails);
    return g_fails ? 1 : 0;
}
