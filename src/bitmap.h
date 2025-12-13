#ifndef __BITMAP__
#define __BITMAP__

#include "types.h"
#define BITS (8 * sizeof(byte))
#define BITMAP_BIT_NOT_FOUND -1

typedef uint8_t byte;

bool bitmap_get(byte *, size_t);
void bitmap_set(byte *, size_t);
void bitmap_reset(byte *, size_t);
size_t bitmap_search(byte *, bool, size_t, size_t);
size_t bitmap_search_seq(byte *, bool, size_t, size_t);

#endif
