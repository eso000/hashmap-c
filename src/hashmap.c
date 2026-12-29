#include "hashmap.h"

#include <stdlib.h>
#include <string.h>

static int hashmap_compare_bytes(const uint8_t *data_a, size_t len_a, const uint8_t *data_b,
                                 size_t len_b) {
    if (len_a != len_b)
        return -1;
    for (size_t i = 0; i < len_b; ++i) {
        if (data_a[i] != data_b[i])
            return -1;
    }
    return 0;
}

static ListItem_t *hashmap_new_item(uint8_t const *key, size_t keylen, void *val) {

    size_t key_size = keylen > 0 ? (size_t)keylen : 1;
    uint8_t *key_tmp = (uint8_t *)malloc(key_size);
    if (key_tmp == NULL)
        return NULL;
    if (keylen > 0)
        memcpy(key_tmp, key, key_size);
    ListItem_t *new = (ListItem_t *)malloc(sizeof(ListItem_t));
    if (new == NULL) {
        free(key_tmp);
        return NULL;
    }
    new->key = key_tmp;
    new->keylen = keylen;
    new->next = NULL;
    new->val = val;

    return new;
}

int hashmap_create(hashmap_t *map, size_t size,
                   uint64_t (*hashfunction)(const uint8_t *data, size_t len)) {
    if (map == NULL || size == 0 || hashfunction == NULL)
        return 1;

    hashmap_free(map);

    map->cache = calloc(size, sizeof(ListItem_t *));
    if (map->cache == NULL)
        return -1;

    map->size = size;
    map->hashfunction = hashfunction;
    return 0;
}

int hashmap_has(const hashmap_t *map, const uint8_t *key, size_t keylen) {
    if (map == NULL || map->size == 0 || key == NULL)
        return 0;
    uint64_t key_hashed = map->hashfunction(key, keylen) % map->size;
    const ListItem_t *bucket = map->cache[key_hashed];
    while (bucket) {
        if (hashmap_compare_bytes(bucket->key, bucket->keylen, key, keylen) == 0)
            return 1;
        bucket = bucket->next;
    }
    return 0;
}

void *hashmap_get(const hashmap_t *map, const uint8_t *key, size_t keylen) {
    if (map == NULL || map->size == 0 || key == NULL)
        return NULL;
    uint64_t key_hashed = map->hashfunction(key, keylen) % map->size;
    const ListItem_t *bucket = map->cache[key_hashed];
    while (bucket) {
        if (hashmap_compare_bytes(bucket->key, bucket->keylen, key, keylen) == 0)
            return bucket->val;
        bucket = bucket->next;
    }
    return NULL;
}

int hashmap_set(hashmap_t *map, const uint8_t *key, size_t keylen, void *val) {
    if (map == NULL || map->size == 0 || key == NULL)
        return 1;
    uint64_t key_hashed = map->hashfunction(key, keylen) % map->size;
    ListItem_t *bucket = map->cache[key_hashed];

    while (bucket) {
        if (hashmap_compare_bytes(bucket->key, bucket->keylen, key, keylen) == 0) {
            bucket->val = val;
            return 0;
        }
        bucket = bucket->next;
    }
    ListItem_t *new = hashmap_new_item(key, keylen, val);
    if (new == NULL)
        return -1;
    new->next = map->cache[key_hashed];
    map->cache[key_hashed] = new;
    return 0;
}

void hashmap_free(hashmap_t *map) {
    if (map == NULL)
        return;

    if (map->cache != NULL) {
        for (size_t i = 0; i < map->size; i++) {
            ListItem_t *curr = map->cache[i];
            while (curr != NULL) {
                ListItem_t *next = curr->next;
                free(curr->key);
                free(curr);
                curr = next;
            }
        }
        free(map->cache);
        map->cache = NULL;
    }
    map->size = 0;
    map->hashfunction = NULL;
}
