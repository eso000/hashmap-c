#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fnv.h"
#include "hashmap.h"
#include "fail_alloc.h"

/*
 * Each operation performs a small, fixed number of allocations. Fail each one
 * in turn and require the operation to report failure without crashing or
 * leaking, and to leave the map in a safe state.
 */

static void check_create_map_failures(void) {
    long live_before = fail_alloc_live();

    for (long index = 0;; ++index) {
        hashmap_t map;
        memset(&map, 0xff, sizeof(map));

        fail_alloc_arm(index);
        int rc = create_map(&map, 16, fnv1a64);
        int triggered = fail_alloc_triggered();
        fail_alloc_disarm();

        if (!triggered) {
            assert(rc == 0);
            assert(map.cache != NULL);
            assert(map.size == 16);
            hashmap_free(&map);
            assert(fail_alloc_live() == live_before);
            return;
        }

        assert(rc == -1);
        assert(map.size == 0);
        assert(map.cache == NULL);
        /* Failure must leave the map inert and safe to free. */
        hashmap_free(&map);
        assert(fail_alloc_live() == live_before);
    }
}

static void check_set_new_item_failures(void) {
    const char *key = "alpha";
    int value = 42;
    long live_before = fail_alloc_live();

    for (long index = 0;; ++index) {
        hashmap_t map;
        assert(create_map(&map, 16, fnv1a64) == 0);
        fail_alloc_arm(index);

        int rc = set(&map, (const uint8_t *)key, (int)strlen(key), &value);
        int triggered = fail_alloc_triggered();
        fail_alloc_disarm();

        if (!triggered) {
            assert(rc == 0);
            int *got = get_key(&map, (const uint8_t *)key, (int)strlen(key));
            assert(got != NULL && *got == 42);
            hashmap_free(&map);
            assert(fail_alloc_live() == live_before);
            return;
        }

        assert(rc == -1);
        /* A failed insert must not leave a partially-built entry behind. */
        assert(get_key(&map, (const uint8_t *)key, (int)strlen(key)) == NULL);
        hashmap_free(&map);
        assert(fail_alloc_live() == live_before);
    }
}

int main(void) {
    check_create_map_failures();
    check_set_new_item_failures();

    printf("All hashmap OOM tests passed!\n");
    return 0;
}
