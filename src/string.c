#include "string.h"
#include "mmu.h"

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
  token = mmu_malloco(token_size);
  c_memcpy(token, src, token_size + 1);
  *(token + token_size) = '\0';

  return token;
}
