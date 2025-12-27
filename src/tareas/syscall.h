/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================
  Definicion de llamadas a sistema, para usar desde las tareas.
*/

#ifndef __SYSCALL_H__
#define __SYSCALL_H__

#include "../errno.h"
#include "../kassert.h"
#include "../mmu_defs.h"
#include "../screen.h"
#include "../task_defines.h"
#include "../unistd.h" // syscall macros

extern int errno;

typedef struct task_block_t {
  uint32_t id;         // task_id.
  int16_t selector;    // Task gdt selector
  task_state_t state;  // Should the scheduler run this task?
  void *vspace_bitmap; // Page frame management bitmap.
  uint32_t used_pages; // Amount of used pages.
} task_block_t;

typedef ca screen;
typedef __SIZE_TYPE__ size_t;

#define LS_INLINE static __inline __attribute__((always_inline))

/**
 * Llamada al sistema que dibuja la pantalla pasada por parámetro.
 */
LS_INLINE void syscall_draw(screen *text) {
  __asm__ volatile("int $88" /* int. de soft. 88 */
                   :
                   : "a"(text)
                   : "memory",
                     "cc"); /* announce to the compiler that the memory and
                               condition codes have been modified */
}

LS_INLINE void syscall_task_ended() { __asm__ volatile("int $89"); }

LS_INLINE void *malloco(size_t bytes) {
  void *dst;
  __asm__ volatile("int $90" /* int. de soft. 90: malloco */
                   : "=a"(dst)
                   : "a"(bytes)
                   : "memory", "cc");
  return dst;
}

LS_INLINE void freeloco(void *virt) {
  __asm__ volatile("int $91" /* int. de soft. 91: freeloco */
                   :
                   : "a"(virt)
                   : "memory", "cc");
}

LS_INLINE task_block_t *topo(task_block_t *tbs) {
  __asm__ volatile("int $92" /* int. de soft. 92: topo */
                   :
                   : "a"(tbs)
                   : "memory", "cc");

  return tbs;
}

LS_INLINE char getchar(void) {
  char dst;
  __asm__ volatile("int $93" /* int. de soft. 93: getchar */
                   : "=a"(dst)
                   :
                   : "memory", "cc");
  return dst;
}

// Interrupt 0x80 syscalls:
LS_INLINE _syscall6(long, mmap, void *, addr, size_t, length, int, prot, int,
                    flags, int, fd, size_t, offset);

LS_INLINE _syscall2(long, munmap, void *, addr, size_t, length);

#endif //  __SYSCALL_H__
