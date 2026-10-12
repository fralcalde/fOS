#ifndef __MALLOC_H__
#define __MALLOC_H__
#include "../../types.h"

#define MIN_ALLOC 4096

typedef size_t Align; // For aligning

union header {
  struct {
    union header *ptr;
    size_t size;
  } s;

  Align x;
};

typedef union header Header;

void *malloc(size_t nbytes);
void free(void *addr);

#endif // !__MALLOC_H__
