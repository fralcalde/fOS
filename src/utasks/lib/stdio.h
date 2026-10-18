#ifndef C_STDIO_H
#define C_STDIO_H

#include "../../kassert.h"
#include "../../types.h"
#include "../../unistd.h"

#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 1 << 1

// File specific. Prints to stdout.
int printf(const char *format, ...);
// Kernel specific. Always prints.
int kprintf(const char *format, ...);
int sprintf(char *buffer, const char *format, ...);

#endif // !C_STDIO_H
