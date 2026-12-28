#ifndef __HASHMAP__
#define __HASHMAP__

#include <stdint.h>

typedef struct ListItem {
    void *val;
    uint8_t *key;
    int keylen;
    struct ListItem *next;
    } ListItem_t;


typedef struct hashmap {
   uint64_t (*hashfunction)(const uint8_t *data, int len);
   int size;
   ListItem_t **cache;
    } hashmap_t;

/* Returns 0 on success, 1 for invalid arguments, -1 on allocation failure.
   On any failure, map is left inert (size == 0) and safe to pass to hashmap_free. */
int  create_map(hashmap_t *map, int size, uint64_t (*hashfunction)(const uint8_t *data, int len));

void *get_key(hashmap_t *map,const uint8_t *key, int keylen);

int  set(hashmap_t *map, const uint8_t *key, int keylen, void *val);

void hashmap_free(hashmap_t *map);

#endif
