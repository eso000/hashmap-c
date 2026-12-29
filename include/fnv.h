#ifndef FNV_HASHES
#define FNV_HASHES

#include <stddef.h>
#include <stdint.h>

uint64_t fnv1a32(const uint8_t *data, size_t len);
uint64_t fnv132(const uint8_t *data, size_t len);
uint64_t fnv1a64(const uint8_t *data, size_t len);
uint64_t fnv164(const uint8_t *data, size_t len);

#endif
