#ifndef __SYSCALLS_H
#define __SYSCALLS_H

#include "unistd.h"

long syscall_handler(long nr, long arg1, long arg2, long arg3, long arg4,
                     long arg5, long arg6);

int execve(const char *path, const char *argv[], const char *envp[]);

#endif // !__SYSCALLS_H
