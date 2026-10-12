#include "terminal.h"
#include "defines.h"
#include "shared.h"
#include "stdio.h"
#include "string.h"
#include "tasks.h"
#include "vfs.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NEWLINE '\n'
#define BACKSPACE '\b'
#define TAB '\t'
#define TAB_SPACES 4

/* Hardware text mode color constants. */
enum vga_color {
  VGA_COLOR_BLACK = 0,
  VGA_COLOR_BLUE = 1,
  VGA_COLOR_GREEN = 2,
  VGA_COLOR_CYAN = 3,
  VGA_COLOR_RED = 4,
  VGA_COLOR_MAGENTA = 5,
  VGA_COLOR_BROWN = 6,
  VGA_COLOR_LIGHT_GREY = 7,
  VGA_COLOR_DARK_GREY = 8,
  VGA_COLOR_LIGHT_BLUE = 9,
  VGA_COLOR_LIGHT_GREEN = 10,
  VGA_COLOR_LIGHT_CYAN = 11,
  VGA_COLOR_LIGHT_RED = 12,
  VGA_COLOR_LIGHT_MAGENTA = 13,
  VGA_COLOR_LIGHT_BROWN = 14,
  VGA_COLOR_WHITE = 15,
};

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
  return fg | bg << 4;
}

static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
  return (uint16_t)uc | (uint16_t)color << 8;
}

/* We want to reserve the first and last lines of the console for context
 * info.
 *
 * The screen should look like follows:
 *
 * |----------------------|
 * |_RESERVED_FOR_CONTEXT_|
 * |                      |
 * |                      |
 * |                      |
 * |                      |
 * |                      |
 * |_RESERVED_FOR_CONTEXT_|
 * |----------------------|
 *
 */

#define VGA_WIDTH COLS
#define VGA_HEIGHT ROWS - 2
#define VGA_MEMORY VIDEO + VGA_WIDTH

size_t terminal_row;
size_t terminal_column;
uint8_t terminal_color;
uint16_t *terminal_buffer = (uint16_t *)VGA_MEMORY;

void terminal_initialize(void) {
  terminal_row = 0;
  terminal_column = 0;
  terminal_color = vga_entry_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);

  for (size_t y = 0; y < VGA_HEIGHT; y++) {
    for (size_t x = 0; x < VGA_WIDTH; x++) {
      const size_t index = y * VGA_WIDTH + x;
      terminal_buffer[index] = vga_entry(' ', terminal_color);
    }
  }
}

void terminal_setcolor(uint8_t color) { terminal_color = color; }

void terminal_putentryat(char c, uint8_t color, size_t x, size_t y) {
  const size_t index = y * VGA_WIDTH + x;
  terminal_buffer[index] = vga_entry(c, color);
}

void terminal_putchar(char c) {
  switch (c) {
  case NEWLINE:
    terminal_column = 0;
    terminal_row++;
    break;

  case BACKSPACE:
    terminal_column--;
    terminal_putentryat(' ', terminal_color, terminal_column, terminal_row);
    break;

  case TAB:
    terminal_column = next_tab_stop(terminal_column);
    break;

  default:
    terminal_putentryat(c, terminal_color, terminal_column, terminal_row);
    if (++terminal_column == VGA_WIDTH) {
      terminal_column = 0;
      terminal_row++;
    }
  }

  if (terminal_row >= VGA_HEIGHT) {
    terminal_scroll();
    terminal_row = VGA_HEIGHT - 1;
  }
}

size_t terminal_write(const char *data, size_t size) {
  for (size_t i = 0; i < size; i++)
    terminal_putchar(data[i]);
  return size;
}

void terminal_writestring(const char *data) {
  terminal_write(data, strlen(data));
}

void terminal_scroll() {
  for (uint32_t line = 1; line < VGA_HEIGHT; line++) {
    uint16_t *line0 = terminal_buffer + (line - 1) * VGA_WIDTH;
    uint16_t *line1 = terminal_buffer + line * VGA_WIDTH;
    memcpy(line0, line1, VGA_WIDTH * sizeof(uint16_t));
  }

  memset((terminal_buffer + (VGA_HEIGHT - 1) * VGA_WIDTH), '\0',
         VGA_WIDTH * sizeof(uint16_t));
}

void terminal_clear() { terminal_initialize(); }

size_t next_tab_stop(size_t column) {
  // WARN: "x / TAB_SPACES * TAB_SPACES" DOES NOT EQUAL "x * 1"!!
  // because the '/' operator cuts the floating point part.
  return (column + TAB_SPACES) / TAB_SPACES * TAB_SPACES;
}

//  _._     _,-'""`-._
// (,-.`._,'(       |\`-/|
//     `-.-' \ )-`( , o o)
//           `-    \`_`"'-

void terminal_draw_cat() {
  terminal_writestring("\n");
  terminal_writestring("  _._     _,-'\"\"`-._    \n");
  terminal_writestring(" (,-.`._,'(       |\\`-/| \n");
  terminal_writestring("     `-.-' \\ )-`( , o o) \n");
  terminal_writestring("           `-    \\`_`\"'-\n");
  terminal_writestring("\n");
}

void terminal_init(void) {
  // Clean the screen
  memset((uint16_t *)VIDEO, 0, ROWS * COLS * sizeof(uint16_t));
  /* Initialize terminal interface */
  terminal_initialize();

  /* Newline support is left as an exercise. */
  terminal_draw_cat();
  terminal_writestring("Welcome to fOS.\n");
}

// File system stuff
// We do this so we can use the terminal as a mountpoint.
int terminal_open(const char *ignored, int flags, ...) { return 0; }
int terminal_close(int ignored) { return 0; }

size_t terminal_read(int fd_ignored, void *buf, size_t nbytes) {
  int read_bytes = 0;

  for (; read_bytes < nbytes && read_bytes < VGA_WIDTH * VGA_HEIGHT;
       read_bytes++) {
    *(char *)(buf + read_bytes) =
        (char)(*(terminal_buffer + read_bytes) & 0xFF);
  }

  return read_bytes;
}

size_t terminal_write_from_buf(int fd, const void *buf, size_t nbytes) {
  terminal_write(buf, nbytes);
  return nbytes;
}
