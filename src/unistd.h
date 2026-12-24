#ifndef __UNISTD_H_
#define __UNISTD_H_
// fOS syscalls

#include "errno.h"
#include "types.h"
#include "vfs.h"

#define __NR_reboot 0 // TODO:!
#define __NR_mmap 1
#define __NR_munmap 2
#define __NR_open 3
#define __NR_read 4
#define __NR_write 5
#define __NR_close 6
#define __NR_stat 7
#define __NR_fstat 8
#define __NR_execve 9 // TODO:!
#define __NR_exit 10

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
// - https://gcc.gnu.org/onlinedocs/gcc/Machine-Constraints.html
#define _syscall0(ret_t, name)                                                 \
  ret_t syscall_##name(void) {                                                 \
    long __res;                                                                \
    __asm__ volatile("int $0x80" : "=a"(__res) : "0"(__NR_##name));            \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall1(ret_t, name, arg1_t, arg1)                                   \
  ret_t syscall_##name(arg1_t arg1) {                                          \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)));                 \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall2(ret_t, name, arg1_t, arg1, arg2_t, arg2)                     \
  ret_t syscall_##name(arg1_t arg1, arg2_t arg2) {                             \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)));                                   \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall3(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3)       \
  ret_t syscall_##name(arg1_t arg1, arg2_t arg2, arg3_t arg3) {                \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)));              \
    __syscall_return(ret_t, __res);                                            \
  }

#define _syscall4(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3,       \
                  arg4_t, arg4)                                                \
  ret_t syscall_##name(arg1_t arg1, arg2_t arg2, arg3_t arg3, arg4_t arg4) {   \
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
  ret_t syscall_##name(arg1_t arg1, arg2_t arg2, arg3_t arg3, arg4_t arg4,     \
                       arg5_t arg5) {                                          \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)),               \
                       "S"((arg4_t)(arg4)), "D"((arg5_t)(arg5)));              \
    __syscall_return(ret_t, __res);                                            \
  }

// Wow! This is smart.
// Since we don't have enough registers to handle 6 parameters, we borrow ebp
// for a while. Thanks Linux and Linus.
// It is done with some assembly instructions since gcc doesn't provide
// constraints for the ebp register.
// Reference: Linux v2.6.12/include/asm-i386/unistd.h:378
#define _syscall6(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3,       \
                  arg4_t, arg4, arg5_t, arg5, arg6_t, arg6)                    \
  ret_t syscall_##name(arg1_t arg1, arg2_t arg2, arg3_t arg3, arg4_t arg4,     \
                       arg5_t arg5, arg6_t arg6) {                             \
    long __res;                                                                \
    __asm__ volatile("push %%ebp; \n"                                          \
                     "movl %%eax, %%ebp; \n"                                   \
                     "movl %1, %%eax; \n"                                      \
                     "int $0x80; \n"                                           \
                     "pop %%ebp"                                               \
                     : "=a"(__res)                                             \
                     : "i"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)),               \
                       "S"((arg4_t)(arg4)), "D"((arg5_t)(arg5)),               \
                       "0"((arg6_t)(arg6)));                                   \
    __syscall_return(ret_t, __res);                                            \
  }

int syscall_reboot();
size_t syscall_mmap(size_t length);
int syscall_munmap(vaddr_t vaddr);
int syscall_open(const char *path, int flags);
int syscall_read(size_t task_fd, void *buf, size_t nbytes);
int syscall_write(size_t fd, void *buf, size_t count);
int syscall_close(size_t task_fd);
int syscall_stat(const char *path, stat_t *statbuf);
int syscall_fstat(size_t fd, stat_t *statbuf);
int syscall_execve(const char *path, const char *argv[], const char *envp[]);
int syscall_exit();

#endif // !__UNISTD_H_
