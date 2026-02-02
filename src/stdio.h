#ifndef C_STDIO_H
#define C_STDIO_H

#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

// File specific. Prints to stdout.
int printf(const char *format, ...);
// Kernel specific. Always prints.
int kprintf(const char *format, ...);
int sprintf(char *buffer, const char *format, ...);

#endif // !C_STDIO_H
