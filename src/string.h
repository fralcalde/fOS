#ifndef __STRING_H
#define __STRING_H

#include "types.h"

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

void c_memcpy(void *dst, void *src, size_t len);
uint32_t c_strlen(const char *string);
void c_strcpy(char *dst, const char *src);
void c_strcat(char *dst, const char *src);
void c_strcatc(char *dst, char c);
void c_strbackspace(char *string);
void c_strclear(char *string);
uint32_t c_strspn(char *src, const char *delim);

/* Returns the first token in src string terminated by any character in
 * delim.
 *
 * @param src. Source string.
 * @param delim. Delimiter characters.
 * @return char pointer to a string representing the token.
 */
char *c_strtok(char *src, const char *delim);

#endif // !__STRING_H
