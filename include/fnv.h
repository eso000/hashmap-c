#ifndef __FNV_HASHES__
#define __FNV_HASHES__

#include <stdint.h>

uint64_t fnv1a32(const uint8_t *data, int len);
uint64_t fnv132(const uint8_t *data, int len);
uint64_t fnv1a64(const uint8_t *data, int len);
uint64_t fnv164(const uint8_t *data, int len);

#endif
