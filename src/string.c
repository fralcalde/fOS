#include "string.h"
#include "mmu.h"

/**
 * memset asigna el valor c a un rango de memoria interpretado
 * como un rango de bytes de largo n que comienza en s
 * @param s es el puntero al comienzo del rango de memoria
 * @param c es el valor a asignar en cada byte de s[0..n-1]
 * @param n es el tamaño en bytes a asignar
 * @return devuelve el puntero al rango modificado (alias de s)
 */
void *memset(void *s, int c, size_t n) {
  uint8_t *dst = (uint8_t *)s;
  for (size_t i = 0; i < n; i++) {
    dst[i] = c;
  }
  return dst;
}

void memcpy(void *dst, void *src, size_t len) {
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

/**
 * memchr - Find a character in an area of memory.
 * Code stolen from linux. Thanks linus.
 * @s: The memory area
 * @c: The byte to search for
 * @n: The size of the area.
 *
 * returns the address of the first occurrence of @c, or %NULL
 * if @c is not found
 */
void *memchr(const void *s, int c, size_t n) {
  const uint8_t *p = s;
  while (n-- != 0) {
    if ((uint8_t)c == *p++) {
      return (void *)(p - 1);
    }
  }
  return NULL;
}

uint32_t strlen(const char *string) {
  uint32_t res = 0;
  while (*(string + res) != '\0') {
    res++;
  }

  return res;
}

void strcpy(char *dst, const char *src) {
  size_t len = strlen(src);
  BYTE_COPY_FWD(dst, src, len);

  *(dst + len) = '\0';
}

void strcat(char *dst, const char *src) {
  uint32_t dst_len = strlen(dst);
  uint32_t src_len = strlen(src);
  char *dst_end = (dst + dst_len);

  BYTE_COPY_FWD(dst_end, src, src_len);
  *(dst_end + src_len) = '\0';
}

void strcatc(char *dst, char c) {
  uint32_t dst_end = strlen(dst);
  *(dst + dst_end) = c;
  *(dst + dst_end + 1) = '\0';
}

void strbackspace(char *string) {
  if (strlen(string) == 0) {
    return;
  }

  uint32_t string_end = strlen(string);

  *(string + string_end - 1) = '\0';
}

void strclear(char *string) {
  while (*string != '\0') {
    *string = '\0';
    string++;
  }
}

/**
 * strchr - Find the first occurrence of a character in a string
 * Code stolen from linux. Thanks linus.
 * @s: The string to be searched
 * @c: The character to search for
 */
char *strchr(char *s, char c) {
  for (; *s != c; s++) {
    if (*s == '\0') {
      return NULL;
    }
  }

  return s;
}

uint32_t strspn(char *src, const char *delim) {
  uint32_t delim_size = strlen(delim);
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
 * @src. Source string.
 * @delim. Delimiter characters.
 * @return char pointer to a string representing the token.
 */
char *strtok(char *src, const char *delim) {
  char *token;
  uint32_t token_size = 0;

  if (src == NULL || *src == '\0') {
    return NULL;
  }

  // Scan leading delimiters
  token_size = strspn(src, delim);
  token = mmu_malloco(token_size);
  memcpy(token, src, token_size + 1);
  *(token + token_size) = '\0';

  return token;
}
