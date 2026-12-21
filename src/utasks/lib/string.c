// Referencias
// - https://github.com/torvalds/linux/blob/v2.6.12/lib/string.c

#include "string.h"
#include "../../defines.h"
#include "../../unistd.h"
#include "malloc.h"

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
 * memcmp - Compare two areas of memory. Thanks Linux.
 * @cs: One area of memory
 * @ct: Another area of memory
 * @count: The size of the area.
 */
int memcmp(const void *cs, const void *ct, size_t count) {
  const unsigned char *su1, *su2;
  int res = 0;

  for (su1 = cs, su2 = ct; 0 < count; ++su1, ++su2, count--)
    if ((res = *su1 - *su2) != 0)
      break;
  return res;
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

int strcmp(const char *s1, const char *s2) {
  size_t min_len = 0;
  size_t s1_len = strlen(s1);
  size_t s2_len = strlen(s2);

  if (s1_len <= s2_len) {
    min_len = s1_len;
  } else {
    min_len = s2_len;
  }

  return memcmp(s1, s2, min_len + 1);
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
  *(dst_end + src_len) = '\0';

  BYTE_COPY_FWD(dst_end, src, src_len);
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
 * strchr - Find the first occurrence of a character in a string.
 * Code stolen from linux. Thanks linus.
 * @s: The string to be searched.
 * @c: The character to search for.
 * @return: Pointer to the position where the first occurrence was found.
 */
char *strchr(char *s, char c) {
  for (; *s != c; s++) {
    if (*s == '\0') {
      return NULL;
    }
  }

  return s;
}

/**
 * strcchr - Count the number of occurrences of a character in a string.
 * This one I actually coded my self hehe.
 * @s: The string to be searched.
 * @c: The character to search for.
 * @return: The number of occurrences of character 'c' in string 's'.
 */
size_t strcchr(char *s, char c) {
  size_t count = 0;
  for (; *s != '\0'; s++) {
    if (*s == c) {
      count++;
    }
  }

  return count;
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
 * @warn Uses malloc.
 */
char *strtok(char *src, const char *delim) {
  char *token;
  uint32_t token_size = 0;

  if (src == NULL || *src == '\0') {
    return NULL;
  }

  // Scan leading delimiters
  token_size = strspn(src, delim);
  token = (char *)malloc(token_size);
  memcpy(token, src, token_size + 1);
  *(token + token_size) = '\0';

  return token;
}

/**
 * strstr - Find the first substring in a %NUL terminated string.
 * Thanks Linux.
 * @s1: The string to be searched
 * @s2: The string to search for
 */
char *strstr(const char *s1, const char *s2) {
  int l1, l2;

  l2 = strlen(s2);
  if (!l2)
    return (char *)s1;
  l1 = strlen(s1);
  while (l1 >= l2) {
    l1--;
    if (!memcmp(s1, s2, l2))
      return (char *)s1;
    s1++;
  }
  return NULL;
}
