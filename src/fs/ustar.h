/* USTAR
 *
 * References:
 *
 * - https://wiki.osdev.org/USTAR
 * - https://chromium.googlesource.com/native_client/nacl-newlib/+/refs/heads/
 *   master/newlib/libc/include/tar.h
 * - https://github.com/dreamportdev/Osdev-Notes/blob/master/
 *   08_VirtualFileSystem/03_TarFileSystem.md
 *
 */

#ifndef __USTAR_H__
#define __USTAR_H__

#include "../types.h"
#include "../vfs.h"

/* General definitions */
#define TMAGIC "ustar" /* ustar plus null byte. */
#define TMAGLEN 6      /* Length of the above. */
#define TVERSION "00"  /* 00 without a null byte. */
#define TVERSLEN 2     /* Length of the above. */

/* Typeflag field definitions */
#define REGTYPE '0'  /* Regular file. */
#define LNKTYPE '1'  /* Link. */
#define SYMTYPE '2'  /* Symbolic link. */
#define CHRTYPE '3'  /* Character special. */
#define BLKTYPE '4'  /* Block special. */
#define DIRTYPE '5'  /* Directory. */
#define FIFOTYPE '6' /* FIFO special. */
#define CONTTYPE '7' /* Reserved. */

// The size of blocks written by the tape writer
#define BLOCKSIZE 512

// Error
#define EFILENOTFOUND -1

typedef struct {
  char file_name[100];
  char file_mode[8];          // Octal
  char uid[8];                // Octal
  char gid[8];                // Octal
  char file_size[12];         // Octal
  char last_modification[12]; // Octal
  char checksum[8];
  char type_flag;
  char linked_file_name[100];
  char ustar_indicator[TMAGLEN];
  char version[TVERSLEN];
  char owner_user_name[32];
  char onwer_group_name[32];
  char dev_major_num[8];
  char dev_minor_num[8];
  char file_name_prefix[155];
} __attribute__((__packed__, aligned(512))) ustar_header_t;

void ustar_fs_init(paddr_t fs_start);
static size_t octascii2dec(char *str, size_t size);
static bool is_zeroed_record(ustar_header_t *header);
ustar_header_t *tar_file_lookup(const char *filename);
int ustar_open(const char *filename, int flags, ...);
int ustar_close(int file_descriptor);
size_t ustar_read(int file_descriptor, void *buf, size_t nbytes);
size_t ustar_write(int file_descriptor, const void *buf, size_t nbytes);
void ustar_stat(const char *path, stat_t *statbuf);
void ustar_fstat(int file_descriptor, stat_t *statbuf);

#endif // !__USTAR_H__
