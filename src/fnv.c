#include <stdint.h>
#include <stdio.h>

#define FNV_prime32 0x01000193
#define FNV_offset_basis32 0x811c9dc5

#define FNV_prime64 0x00000100000001b3
#define FNV_offset_basis64 0xcbf29ce484222325

uint64_t fnv1a32(const uint8_t *data, size_t len) {
    uint32_t hash = FNV_offset_basis32;

    for (uint8_t const *byte = data; byte < data + len; ++byte) {
        hash ^= *byte;
        hash *= FNV_prime32;
    }
    return (uint64_t)hash;
}

uint64_t fnv132(const uint8_t *data, size_t len) {
    uint32_t hash = FNV_offset_basis32;

    for (uint8_t const *byte = data; byte < data + len; ++byte) {
        hash *= FNV_prime32;
        hash ^= *byte;
    }
    return (uint64_t)hash;
}

uint64_t fnv1a64(const uint8_t *data, size_t len) {
    uint64_t hash = FNV_offset_basis64;

    for (uint8_t const *byte = data; byte < data + len; ++byte) {
        hash ^= *byte;
        hash *= FNV_prime64;
    }
    return hash;
}

uint64_t fnv164(const uint8_t *data, size_t len) {
    uint64_t hash = FNV_offset_basis64;

    for (uint8_t const *byte = data; byte < data + len; ++byte) {
        hash *= FNV_prime64;
        hash ^= *byte;
    }
    return hash;
}
