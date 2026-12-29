#ifndef HASHMAP_TESTUTIL_H
#define HASHMAP_TESTUTIL_H

#include <stdio.h>

/*
 * Shared test check harness: CHECK always evaluates its condition (never
 * disabled by NDEBUG), records failures instead of aborting, and leaves the
 * exit code to main via g_fails.
 */

static int g_fails = 0;

#define CHECK(cond, name)                                                                          \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (name));                                                          \
            ++g_fails;                                                                             \
        }                                                                                          \
    } while (0)

#endif
