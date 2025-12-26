#ifndef __UNISTD_H
#define __UNISTD_H
// fOS syscalls

#include "errno.h"

#define __NR_reboot 0
#define __NR_mmap 1
#define __NR_munmap 2

extern int errno;

#define __syscall_return(ret_t, value)                                         \
  if (value >= 0) {                                                            \
    return (ret_t)value;                                                       \
  }                                                                            \
  errno = -value;                                                              \
  return -1;

// By using these macros one can execute a syscall with the apropriate number
// of arguments
// How this works:
//
// 	1. We declare a 'long' variable named __res which will receive the
// 	result from the kernel.
// 	2. Using inline assembler we call the interrupt number 0x80.
// 	It may be confusing the use of the constraint "0", but in short it
// 	always refers to the register eax.
// 		- eax will contain the syscall number (defined above).
// 		- ebx will contain the first argument.
// 		- ecx will contain the second argument.
// 		- And so on...
// 		- Finally we expect to receive the result on register eax which
// 		is represented by variable __res in C.
// 	3. If the __res var is positive: SUCCESS!
// 	4. Else, it represents some ERROR!
//
// Thanks again Linux and Linus.
//
// References:
//
// - https://github.com/torvalds/linux/blob/v2.6.12/include/asm-i386/unistd.h
// - https://gcc.gnu.org/onlinedocs/gcc/Simple-Constraints.html
#define _syscall0(ret_t, name)                                                 \
  ret_t name(void) {                                                           \
    long __res;                                                                \
    __asm__ volatile("int $0x80" : "=a"(__res) : "0"(__NR_##name));            \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall1(ret_t, name, arg1_t, arg1)                                   \
  ret_t name(arg1_t arg1) {                                                    \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)));                 \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall2(ret_t, name, arg1_t, arg1, arg2_t, arg2)                     \
  ret_t name(arg1_t a, arg2_t b) {                                             \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)));                                   \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall3(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3)       \
  ret_t name(arg1_t arg1, arg2_t arg2, arg3_t arg3) {                          \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)));              \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall4(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3,       \
                  arg4_t, arg4)                                                \
  ret_t name(arg1_t arg1, arg2_t arg2, arg3_t arg3, arg4_t arg4) {             \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)),               \
                       "S"((arg4_t)(arg4)));                                   \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall5(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3,       \
                  arg4_t, arg4, arg5_t, arg5)                                  \
  ret_t name(arg1_t arg1, arg2_t arg2, arg3_t arg3, arg4_t arg4,               \
             arg5_t arg5) {                                                    \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)),               \
                       "S"((arg4_t)(arg4)), "D"((arg5_t)(arg5)));              \
    __syscall_return(ret_t, __res);                                            \
  }

#endif // !__UNISTD_H
