#ifndef HASHMAP_H
#define HASHMAP_H

#include <stddef.h>
#include <stdint.h>

typedef struct ListItem {
    void *val;
    uint8_t *key;
    size_t keylen;
    struct ListItem *next;
} ListItem_t;

typedef struct hashmap {
    uint64_t (*hashfunction)(const uint8_t *data, size_t len);
    size_t size;
    ListItem_t **cache;
} hashmap_t;

/* Error codes for hashmap_create and hashmap_set:
 *   0  - success
 *   1  - invalid arguments (NULL map/key, zero bucket count, NULL hash
 *        function, or an uninitialized / inert map)
 *  -1  - allocation failure
 *
 * hashmap_create leaves map inert (size == 0, cache == NULL,
 * hashfunction == NULL) on failure, except when size or hashfunction is
 * invalid, in which case an existing map is left unchanged. On a successful
 * call it frees any previous internal storage first; caller-owned values are
 * not freed.
 *
 * hashmap_set leaves the map and its existing entries unchanged on failure.
 */
int hashmap_create(hashmap_t *map, size_t size,
                   uint64_t (*hashfunction)(const uint8_t *data, size_t len));

void *hashmap_get(const hashmap_t *map, const uint8_t *key, size_t keylen);

int hashmap_has(const hashmap_t *map, const uint8_t *key, size_t keylen);

int hashmap_set(hashmap_t *map, const uint8_t *key, size_t keylen, void *val);

void hashmap_free(hashmap_t *map);

#endif
