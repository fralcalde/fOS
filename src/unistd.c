#include "unistd.h"
#include "types.h"

_syscall0(int, reboot);
_syscall1(size_t, mmap, size_t, length);
_syscall1(int, munmap, vaddr_t, vaddr);
_syscall2(int, open, const char *, path, int, flags);
_syscall3(int, read, size_t, fd, void *, buf, size_t, count);
_syscall3(int, write, size_t, fd, void *, buf, size_t, count);
_syscall1(int, close, size_t, fd);
_syscall0(int, exit);
