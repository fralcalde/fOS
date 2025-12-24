// fOS syscalls

#define __NR_reboot 0
#define __NR_mmap 1
#define __NR_munmap 2

extern int errno;

#define __syscall_return(type, value)                                          \
  if (value >= 0) {                                                            \
    return (type)value;                                                        \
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
#define _syscall0(type, name)                                                  \
  type name(void) {                                                            \
    long __res;                                                                \
    __asm__ volatile("int $0x80" : "=a"(__res) : "0"(__NR_##name));            \
    __syscall_return(type, __res);                                             \
  }

#define _syscall1(type, name, atype, a)                                        \
  type name(atype a) {                                                         \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((atype)(a)));                     \
    __syscall_return(type, __res);                                             \
  }

#define _syscall2(type, name, atype, a, btype, b)                              \
  type name(atype a, btype b) {                                                \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((atype)(a)), "c"((btype)));       \
    __syscall_return(type, __res);                                             \
  }
