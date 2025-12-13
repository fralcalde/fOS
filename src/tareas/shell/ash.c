#include "ash.h"
#include "../task_lib.h"

#define GREETING "ASH 0.0.1\n"
#define PROMPT "$> "

// Character definitions
#define CHAR_BACKSPACE 127
#define CHAR_NEWLINE '\n'

screen *pantalla;
char *shell;

struct cursor_t {
  size_t x;
  size_t y;
};

/* ----------------------------------------------------------------------
 * ""C LIBRARY's string.h""
 * was most of the work actually...
 * I need to roll my own C library because my kernel doesn't follow any
 * standard (i.e. POSIX)... Damn...
 * ----------------------------------------------------------------------
 */

#undef BYTE_COPY_FWD
#define BYTE_COPY_FWD(dst_bp, src_bp, nbytes)                                  \
  do {                                                                         \
    int __d0;                                                                  \
    __asm__ volatile(/* Clear the direction flag, so copying goes forward.*/   \
                     "cld\n" /* Copy bytes.  */                                \
                     "rep\n"                                                   \
                     "movsb"                                                   \
                     : "=D"(dst_bp), "=S"(src_bp), "=c"(__d0)                  \
                     : "0"(dst_bp), "1"(src_bp), "2"(nbytes)                   \
                     : "memory");                                              \
  } while (0)

void c_memcpy(void *dst, void *src, size_t len) {
  // Linux checks for a threshold here. If the len is greater than the
  // threshold then it does some crazy optimizations.
  // Like:
  // - Copy some bytes until we reach some aligned memory position.
  // - Then do some pagination virtual address DARK SORCERY.
  // - Copy the tail of the bytes.
  //
  // I just copy the bytes one by one :)

  BYTE_COPY_FWD(dst, src, len);
}

uint32_t c_strlen(const char *string) {
  uint32_t res = 0;
  while (*(string + res) != '\0') {
    res++;
  }

  return res;
}

void c_strcpy(char *dst, const char *src) {
  size_t len = c_strlen(src);
  BYTE_COPY_FWD(dst, src, len);

  *(dst + len) = '\0';
}

void c_strcat(char *dst, const char *src) {
  uint32_t dst_len = c_strlen(dst);
  uint32_t src_len = c_strlen(src);
  char *dst_end = (dst + dst_len);

  BYTE_COPY_FWD(dst_end, src, src_len);
  *(dst_end + src_len) = '\0';
}

void c_strcatc(char *dst, char c) {
  uint32_t dst_end = c_strlen(dst);
  *(dst + dst_end) = c;
  *(dst + dst_end + 1) = '\0';
}

void c_strbackspace(char *string) {
  if (c_strlen(string) == 0) {
    return;
  }

  uint32_t string_end = c_strlen(string);

  *(string + string_end - 1) = '\0';
}

void c_strclear(char *string) {
  while (*string != '\0') {
    *string = '\0';
    string++;
  }
}

uint32_t c_strspn(char *src, const char *delim) {
  uint32_t delim_size = c_strlen(delim);
  uint32_t res = 0;

  while (*src != '\0') {
    // Check if current char is in delim
    for (uint32_t i = 0; i < delim_size; i++) {
      if (*src == delim[i]) {
        goto end;
      }
    }

    src++;
    res++;
  }

end:
  return res;
}

/* Returns the first token in src string terminated by any character in
 * delim.
 *
 * @param src. Source string.
 * @param delim. Delimiter characters.
 * @return char pointer to a string representing the token.
 */
char *c_strtok(char *src, const char *delim) {
  char *token;
  uint32_t token_size = 0;

  if (src == NULL || *src == '\0') {
    return NULL;
  }

  // Scan leading delimiters
  token_size = c_strspn(src, delim);
  token = malloco(token_size);
  c_memcpy(token, src, token_size + 1);
  *(token + token_size) = '\0';

  return token;
}

/*  ------------------
 * |""C Library"" end |
 *  ------------------
 */

void clear_screen(screen *pantalla) {
  task_draw_box(pantalla, 0, 0, TASK_VIEWPORT_WIDTH, TASK_VIEWPORT_HEIGHT, ' ',
                C_FG_WHITE | C_BG_BLACK);
}

// Task entry point.
// AKA main()
void task(void) {
  shell = malloco(PAGE_SIZE);
  screen *pantalla =
      malloco(TASK_VIEWPORT_HEIGHT * TASK_VIEWPORT_WIDTH * sizeof(screen));
  char *greeting = GREETING;
  char *prompt = PROMPT;
  char *input = malloco(PAGE_SIZE);
  struct cursor_t cursor = {0, 0};

  c_strcat(shell, greeting);
  c_strcat(shell, prompt);
  cursor.y = 1;
  cursor.x = c_strlen(prompt);
  task_print(pantalla, shell, 0, 0, C_FG_WHITE);
  syscall_draw(pantalla);

  while (true) {
    clear_screen(pantalla);

    char c = getchar();

    switch (c) {
    case CHAR_BACKSPACE:
      c_strbackspace(input);
      cursor.x--;
      break;

    case CHAR_NEWLINE:
      c_strcat(shell, input);
      c_strcatc(shell, c);

      handle_input(input);
      c_strclear(input);

      c_strcat(shell, PROMPT);
      cursor.y++;
      break;

    default:
      c_strcatc(input, c);
      cursor.x++;
    }

    task_print(pantalla, shell, 0, 0, C_FG_WHITE);
    task_print(pantalla, input, c_strlen(prompt), cursor.y, C_FG_WHITE);
    // task_print_dec(pantalla, cursor.x, 2, 30, 30, C_FG_RED);
    // task_print_dec(pantalla, cursor.y, 2, 31, 31, C_FG_RED);
    syscall_draw(pantalla);
  }
}

void handle_input(char *input) {
  // TODO: Do something...
  // Maybe tokenize input and see if the first token is a supported command
  // and then handle "arguments" depending on the command.

  // char **tokens = malloco(PAGE_SIZE);
  // uint32_t num_tokens = 0;
  //
  // num_tokens = tokenize(tokens, input);
}

/* Separates the src string by spaces into tokens in dst and returns
 * the number of tokens.
 * @param dst pointer to array of pointers to strings.
 * @param src pointer to start of input string.
 * @return number of tokens.
 */
uint32_t tokenize(char **dst, char *src) {
  uint32_t sep_pos = 0;
  uint32_t tokens = 0;

  while (src[sep_pos] != '\0') {
    if (src[sep_pos] != ' ') {
    }
  }

  return tokens;
}
