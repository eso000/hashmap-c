#include "hashmap.h"

#include <string.h>
#include <stdlib.h>


static int compare_bytes(const uint8_t *data_a, int len_a, const uint8_t *data_b, int len_b){
        if (len_a != len_b)
            return len_a-len_b;
        for (int i = 0; i<len_b; ++i){
            if (data_a[i] != data_b[i])
                return -1;
        }
    return 0;
}


static ListItem_t* newItem(uint8_t const *key,int keylen, void *val){
        
    if(keylen < 0 || key == NULL)
        return NULL;
    size_t key_size = keylen > 0 ? (size_t)keylen : 1;
    uint8_t* key_tmp = (uint8_t*) malloc(key_size);
    if (key_tmp == NULL)
        return NULL;
    if (keylen > 0)
        memcpy(key_tmp, key, key_size);
    ListItem_t *new = (ListItem_t*) malloc(sizeof(ListItem_t));
    if (new == NULL){
        free(key_tmp);
        return NULL;
    }
    new->key = key_tmp;
    new->keylen = keylen;
    new->next= NULL;
    new->val = val;

    return new;
}


int create_map(hashmap_t *map,int size,uint64_t (*hashfunction)(const uint8_t *data, int len)){
    if (map == NULL)
        return 1;

    map->size = 0;
    map->cache = NULL;
    map->hashfunction = NULL;

    if (size <= 0 || hashfunction == NULL)
        return 1;

    map->cache = calloc((size_t)size, sizeof(ListItem_t*));
    if (map->cache == NULL)
        return -1;

    map->size = size;
    map->hashfunction = hashfunction;
    return 0;
}

void *get_key(hashmap_t *map,const uint8_t *key, int keylen){
    if (map == NULL || map->size <= 0 || key == NULL || keylen < 0)
        return NULL;
    uint64_t key_hashed = map->hashfunction(key, keylen)%map->size;
    const ListItem_t *bucket = map->cache[key_hashed];
    while(bucket){
        if (compare_bytes(bucket->key, bucket->keylen, key, keylen) == 0)
            return bucket->val;
        bucket = bucket ->next;
    }
    return NULL;
}

int  set(hashmap_t *map, const uint8_t *key, int keylen, void *val){
    if (map == NULL || map->size <= 0 || key == NULL || keylen < 0)
        return 1;
    uint64_t key_hashed = map->hashfunction(key, keylen) % map->size;
    ListItem_t *bucket = map->cache[key_hashed];

    while(bucket){
        if(compare_bytes(bucket->key, bucket->keylen, key, keylen) == 0){
            bucket->val = val;
            return 0;
        }
        bucket = bucket->next;

    }
    ListItem_t *new = newItem(key, keylen, val);
    if (new == NULL)
        return -1;
    new->next=map->cache[key_hashed];
    map->cache[key_hashed] = new;
    return 0;
}


void hashmap_free(hashmap_t *map) {
    if (map == NULL)
        return;

    if (map->cache != NULL) {
        for (int i = 0; i < map->size; i++) {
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
}

