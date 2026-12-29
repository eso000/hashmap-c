#include "fnv.h"
#include "testutil.h"
#include <stdio.h>

struct kat_vector {
  const char *input;
  size_t len;
  uint64_t fnv132;
  uint64_t fnv1a32;
  uint64_t fnv164;
  uint64_t fnv1a64;
};

struct kat_vector vectors[] = {
    {"", 0, 0x811c9dc5ULL, 0x811c9dc5ULL, 0xcbf29ce484222325ULL,
     0xcbf29ce484222325ULL},
    {"a", 1, 0x050c5d7eULL, 0xe40c292cULL, 0xaf63bd4c8601b7beULL,
     0xaf63dc4c8601ec8cULL},
    {"foobar", 6, 0x31f0b262ULL, 0xbf9cf968ULL, 0x340d8765a4dda9c2ULL,
     0x85944171f73967e8ULL},
    {"Hello, World!", 13, 0x4291a886ULL, 0x5aecf734ULL, 0x7b5ea4c513c14886ULL,
     0x6ef05bd7cc857c54ULL},
};

int main(void) {
  size_t vec_len = sizeof(vectors) / sizeof(vectors[0]);

  for (size_t i = 0; i < vec_len; ++i) {
    CHECK(fnv1a32((uint8_t *)vectors[i].input, vectors[i].len) ==
              vectors[i].fnv1a32,
          "fnv1a32 known-answer vector");
    CHECK(fnv1a64((uint8_t *)vectors[i].input, vectors[i].len) ==
              vectors[i].fnv1a64,
          "fnv1a64 known-answer vector");
    CHECK(fnv132((uint8_t *)vectors[i].input, vectors[i].len) ==
              vectors[i].fnv132,
          "fnv132 known-answer vector");
    CHECK(fnv164((uint8_t *)vectors[i].input, vectors[i].len) ==
              vectors[i].fnv164,
          "fnv164 known-answer vector");
  }

  printf("\n%d test(s) failed\n", g_fails);
  return g_fails ? 1 : 0;
}
