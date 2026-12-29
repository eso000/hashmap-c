#ifndef HASHMAP
#define HASHMAP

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

/* Returns 0 on success, 1 for invalid arguments, -1 on allocation failure.
   On any failure, map is left inert (size == 0) and safe to pass to
   hashmap_free. */
int create_map(hashmap_t *map, size_t size,
               uint64_t (*hashfunction)(const uint8_t *data, size_t len));

void *get_key(hashmap_t *map, const uint8_t *key, size_t keylen);

int set(hashmap_t *map, const uint8_t *key, size_t keylen, void *val);

void hashmap_free(hashmap_t *map);

#endif
