#ifndef __SPINLOCK_H
#define __SPINLOCK_H

#include <stdbool.h>

typedef struct {
  volatile bool locked;
} spinlock_t;

void acquire(spinlock_t *lock);
void release(spinlock_t *lock);

#endif // !__SPINLOCK_H
