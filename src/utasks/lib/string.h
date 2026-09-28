#ifndef __STRING_H
#define __STRING_H

#include "../../types.h"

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

void *memset(void *s, int c, size_t n);
void memcpy(void *dst, void *src, size_t len);
int memcmp(const void *cs, const void *ct, size_t count);
uint32_t strlen(const char *string);
int strcmp(const char *s1, const char *s2);
void strcpy(char *dst, const char *src);
void strcat(char *dst, const char *src);
void strcatc(char *dst, char c);
void strbackspace(char *string);
void strclear(char *string);
char *strchr(char *s, char c);
size_t strcchr(char *s, char c);
uint32_t strspn(char *src, const char *delim);
char *strtok(char *src, const char *delim);
char *strstr(const char *s1, const char *s2);

#endif // !__STRING_H
