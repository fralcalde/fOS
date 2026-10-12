#ifndef __TERMINAL_H
#define __TERMINAL_H

#include "types.h"

void terminal_init(void);
void terminal_scroll(void);
void terminal_putchar(char);
size_t terminal_write(const char *data, size_t size);
void terminal_clear(void);

size_t next_tab_stop(size_t column);

// File abstraction stuff
int terminal_open(const char *ignored, int flags, ...);
int terminal_close(int ignored);
size_t terminal_read(int ignored, void *buf, size_t nbytes);
size_t terminal_write_from_buf(int fd, const void *buf, size_t nbytes);

#endif // !__TERMINAL_H
