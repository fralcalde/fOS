#include "spinlock.h"

void acquire(spinlock_t *lock) {
  while (true) {
    if (lock->locked == false) {
      lock->locked = true;
      return;
    }
  }
}

void release(spinlock_t *lock) { lock->locked = false; }

// Multi processor implementation possible:
// void acquire(spinlock_t *lock) {
//   while (__atomic_test_and_set(&lock->locked, __ATOMIC_ACQUIRE))
//     ;
// }
//
// void release(spinlock_t *lock) {
//   __atomic_release(&lock->locked, __ATOMIC_RELEASE);
// }
