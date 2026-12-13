/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Controlador de teclado minimal
*/

#include "keyboard.h"
#include "kassert.h"
#include "string.h" // memcpy

// No idea what a good size is. For now let's go with 256.
#define KB_BUF_SIZE 256

static kb_event_t event_buf[KB_BUF_SIZE];
static uint32_t write_pos = 0;
static uint32_t read_pos = 0;
static uint8_t modifiers = 0;

// Reference: https://aeb.win.tue.nl/linux/kbd/scancodes-10.html#scancodesets
static const kscancode set1_mapping[] = {
    KEY_RESERVED,
    KEY_ESC,
    KEY_1,
    KEY_2,
    KEY_3,
    KEY_4,
    KEY_5,
    KEY_6,
    KEY_7,
    KEY_8,
    KEY_9,
    KEY_0,
    KEY_MINUS,
    KEY_EQUAL,
    KEY_BACKSPACE,
    KEY_TAB,
    KEY_Q,
    KEY_W,
    KEY_E,
    KEY_R,
    KEY_T,
    KEY_Y,
    KEY_U,
    KEY_I,
    KEY_O,
    KEY_P,
    KEY_LEFTBRACE,
    KEY_RIGHTBRACE,
    KEY_ENTER,
    KEY_LEFTCTRL,
    KEY_A,
    KEY_S,
    KEY_D,
    KEY_F,
    KEY_G,
    KEY_H,
    KEY_J,
    KEY_K,
    KEY_L,
    KEY_SEMICOLON,
    KEY_APOSTROPHE,
    KEY_BACKTICK,
    KEY_LEFTSHIFT,
    KEY_BACKSLASH,
    KEY_Z,
    KEY_X,
    KEY_C,
    KEY_V,
    KEY_B,
    KEY_N,
    KEY_M,
    KEY_COMMA,
    KEY_DOT,
    KEY_SLASH,
    KEY_RIGHTSHIFT,
    KEY_KPASTERISK,
    KEY_LEFTALT,
    KEY_SPACE,
    KEY_CAPSLOCK,
    KEY_F1,
    KEY_F2,
    KEY_F3,
    KEY_F4,
    KEY_F5,
    KEY_F6,
    KEY_F7,
    KEY_F8,
    KEY_F9,
    KEY_F10,
    KEY_NUMLOCK,
    KEY_SCROLLOCK,
    KEY_KP7,
    KEY_KP8,
    KEY_KP9,
    KEY_KPMINUS,
    KEY_KP4,
    KEY_KP5,
    KEY_KP6,
    KEY_KPPLUS,
    KEY_KP1,
    KEY_KP2,
    KEY_KP3,
    KEY_KP0,
    KEY_KPDOT,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_F11,
    KEY_F12,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_RESERVED,
    // Key Releases:
    [0x80] = KEY_RESERVED,
    KEYR_ESC,
    KEYR_1,
    KEYR_2,
    KEYR_3,
    KEYR_4,
    KEYR_5,
    KEYR_6,
    KEYR_7,
    KEYR_8,
    KEYR_9,
    KEYR_0,
    KEYR_MINUS,
    KEYR_EQUAL,
    KEYR_BACKSPACE,
    KEYR_TAB,
    KEYR_Q,
    KEYR_W,
    KEYR_E,
    KEYR_R,
    KEYR_T,
    KEYR_Y,
    KEYR_U,
    KEYR_I,
    KEYR_O,
    KEYR_P,
    KEYR_LEFTBRACE,
    KEYR_RIGHTBRACE,
    KEYR_ENTER,
    KEYR_LEFTCTRL,
    KEYR_A,
    KEYR_S,
    KEYR_D,
    KEYR_F,
    KEYR_G,
    KEYR_H,
    KEYR_J,
    KEYR_K,
    KEYR_L,
    KEYR_SEMICOLON,
    KEYR_APOSTROPHE,
    KEYR_BACKTICK,
    KEYR_LEFTSHIFT,
    KEYR_BACKSLASH,
    KEYR_Z,
    KEYR_X,
    KEYR_C,
    KEYR_V,
    KEYR_B,
    KEYR_N,
    KEYR_M,
    KEYR_COMMA,
    KEYR_DOT,
    KEYR_SLASH,
    KEYR_RIGHTSHIFT,
    KEYR_KPASTERISK,
    KEYR_LEFTALT,
    KEYR_SPACE,
    KEYR_CAPSLOCK,
    KEYR_F1,
    KEYR_F2,
    KEYR_F3,
    KEYR_F4,
    KEYR_F5,
    KEYR_F6,
    KEYR_F7,
    KEYR_F8,
    KEYR_F9,
    KEYR_F10,
    KEYR_NUMLOCK,
    KEYR_SCROLLOCK,
    KEYR_KP7,
    KEYR_KP8,
    KEYR_KP9,
    KEYR_KPMINUS,
    KEYR_KP4,
    KEYR_KP5,
    KEYR_KP6,
    KEYR_KPPLUS,
    KEYR_KP1,
    KEYR_KP2,
    KEYR_KP3,
    KEYR_KP0,
    KEYR_KPDOT,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_RESERVED,
    KEYR_F11,
    KEYR_F12,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_RESERVED,
    KEY_RESERVED,

};

void kb_init() { memset(event_buf, 0, sizeof(kb_event_t) * KB_BUF_SIZE); }

/* write_buf - Maintains the internal input buffer.
 * Any scancode that would overflow the buffer is ignored.
 */
static void kb_write_buffer(kb_event_t ev) {
  if (write_pos++ >= KB_BUF_SIZE) {
    write_pos = 0;
  }

  event_buf[write_pos] = ev;
}

char kb_read_buffer() {
  if (read_pos >= write_pos) {
    return '\0';
  }

  kb_event_t ev = event_buf[read_pos];
  char chr = kb_get_printable_char(ev);
  read_pos++;

  if (read_pos == KB_BUF_SIZE) {
    read_pos = 0;
  }

  return chr;
}

void kb_process_scancode(uint8_t scancode) {
  kb_event_t event;
  kscancode code = kb_get_kscancode(scancode);

  kb_process_modifiers(code);

  event.scancode = code;
  event.modifiers = modifiers;

  kb_write_buffer(event);
}

kscancode kb_get_kscancode(uint8_t scancode) { return set1_mapping[scancode]; }

static void kb_process_modifiers(kscancode code) {
  switch (code) {
  case KEY_LEFTSHIFT:
    modifiers |= 1 << SHIFT_MOD_MASK;
    break;

  case KEYR_LEFTSHIFT:
    modifiers &= ~(1 << SHIFT_MOD_MASK);
    break;

  case KEY_LEFTCTRL:
    modifiers |= 1 << CTRL_MOD_MASK;
    break;

  case KEYR_LEFTCTRL:
    modifiers &= ~(1 << CTRL_MOD_MASK);
    break;

  case KEY_LEFTMETA:
    modifiers |= 1 << META_MOD_MASK;
    break;

  case KEYR_LEFTMETA:
    modifiers |= ~(1 << META_MOD_MASK);
    break;

  case KEY_LEFTALT:
    modifiers |= 1 << ALT_MOD_MASK;
    break;

  case KEYR_LEFTALT:
    modifiers &= ~(1 << ALT_MOD_MASK);
    break;

  default:
    break;
  }
}

static char kb_get_printable_char(kb_event_t ev) {
  char chr = '\0';

  // Key releases are not printable characters
  if (ev.scancode >= KEYR_ESC) {
    return '\0';
  }

  if (ev.modifiers >> SHIFT_MOD_MASK & 1) {
    chr = kcode_to_shifted_char[ev.scancode];
  } else {
    chr = kcode_to_char[ev.scancode];
  }
  return chr;
}

// --- File system stuff ---
// We don't keep track of "different keyboards".
// Always return file descriptor 0.
int keyboard_open(const char *path_ignored, int flags, ...) { return 0; }
int keyboard_close(int fd_ignored) { return 0; }

size_t keyboard_read(int fd_ignored, void *buf, size_t nbytes) {
  size_t i = 0;
  char c = '\0';

  while (i < nbytes) {
    c = kb_read_buffer();
    if (c == '\0') {
      break;
    }

    *(char *)(buf + i) = c;
    i++;
  }

  *(char *)(buf + i) = '\0';
  return i;
}

size_t keyboard_write(int fd_ignored, const void *buf, size_t nbytes) {
  kassert(false, "Keyboard: Why are we writing to the keyboard?");
  return -1;
}

size_t keyboard_lseek(int fd_ignored, int offset, int whence) {
  kassert(false, "Keyboard: WHAT? LSEEK ON THE KEYBOARD?");
  return -1;
}
