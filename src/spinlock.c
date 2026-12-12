#include "spinlock.h"

/** Spinlocks.
 * References:
 * - https://gcc.gnu.org/onlinedocs/gcc/_005f_005fatomic-Builtins.html
 *
 *
 */

void acquire(spinlock_t *lock) {
  // The next code would be the equivalent
  // while (lock->locked) {}
  // lock->locked = true;
  while (__atomic_test_and_set(&lock->locked, __ATOMIC_RELAXED))
    ;
}

void release(spinlock_t *lock) {
  // lock->locked = false;
  __atomic_clear(&lock->locked, __ATOMIC_RELAXED);
}

// Multi processor implementation possible:
// void acquire(spinlock_t *lock) {
//   while (__atomic_test_and_set(&lock->locked, __ATOMIC_ACQUIRE))
//     ;
// }
//
// void release(spinlock_t *lock) {
//   __atomic_release(&lock->locked, __ATOMIC_RELEASE);
// }
