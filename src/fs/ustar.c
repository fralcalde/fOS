#include "ustar.h"
#include "../kassert.h"
#include "../stdio.h"
#include "../string.h"

paddr_t fs_start = 0x0;

void ustar_fs_init(paddr_t start) { fs_start = start; }

size_t octascii2dec(char *str, size_t size) {
  size = size - 1;
  size_t n = 0;
  char *c = str;
  while (size-- > 0) {
    n *= 8;
    n += *c - '0';
    c++;
  }
  return n;
}

ustar_header_t *tar_file_lookup(const char *filename) {
  char tar_filename[256];
  memset(tar_filename, '\0', 256);
  int zero_counter = 0;

  ustar_header_t *current_record = (ustar_header_t *)fs_start;

  while (zero_counter < 2) {
    if (is_zeroed_record(current_record)) {
      zero_counter++;
      continue;
    }

    zero_counter = 0;

    if (current_record->file_name_prefix[0] == '\0') {
      // We need to merge the two strings
      strcpy(tar_filename, current_record->file_name_prefix);
      strcat(tar_filename, current_record->file_name);
    } else {
      strcpy(tar_filename, current_record->file_name);
    }

    if (strcmp(tar_filename, filename) == 0) {
      return current_record;
    }

    uint32_t current_file_size = octascii2dec(current_record->file_size, 12);
    size_t offset =
        current_file_size + (BLOCKSIZE - current_file_size % BLOCKSIZE);

    // C's pointer arithmetic EFFED ME here. We want to search for the next file
    // in 'current_file_size' bytes. NOT IN 'current_file_size' ustar headers.
    // First we skip the header:
    current_record += 1;
    // Second we skip the WHOLE file data plus whatever is the reminder of the
    // block size. For historical reasons.
    current_record = (ustar_header_t *)((size_t)current_record + offset);
  }

  // If we exited the lookup here, it means we didn't find the file.
  // We should probably return a NULL pointer.
  current_record = NULL;
  return current_record;
}

static bool is_zeroed_record(ustar_header_t *header) {
  bool res = header->file_name[0] == '\0';
  return res;
}

int ustar_open(const char *filename, int flags, ...) {
  ustar_header_t *f_header = tar_file_lookup(filename);

  if (f_header == NULL) {
    return EFILENOTFOUND;
  }

  return (size_t)f_header;
}

int ustar_close(int file_descriptor) { return 0; }

size_t ustar_read(int file_descriptor, void *buf, size_t nbytes) {
  ustar_header_t *f_header = (ustar_header_t *)file_descriptor;
  size_t fsize = octascii2dec(f_header->file_size, 12);

  if (fsize < nbytes) {
    nbytes = fsize;
  }

  // f_header + 1 is the start of the file's data.
  // f_header + 1 translates to f_header + 512bytes which is the size in bytes
  // of the header.
  memcpy(buf, f_header + 1, nbytes);

  return nbytes;
}

size_t ustar_write(int file_descriptor, const void *buf, size_t nbytes) {
  kassert(false, "USTAR: Writing is not supported.");
  return 0;
}

void ustar_stat(const char *path, stat_t *statbuf) {
  ustar_header_t *f_header = tar_file_lookup(path);
  size_t file_size = octascii2dec(f_header->file_size, 12);

  statbuf->status = FREE;
  statbuf->fs_file_id = -1;
  statbuf->flags = 0;
  statbuf->mountpoint = NULL;
  strcpy(statbuf->filename, path);
  statbuf->buf_read_pos = 0;
  statbuf->buf_write_pos = 0;
  statbuf->file_size = file_size;
}

void ustar_fstat(int file_descriptor, stat_t *statbuf) {
  ustar_header_t *f_header = (ustar_header_t *)file_descriptor;
  size_t file_size = octascii2dec(f_header->file_size, 12);
  char tar_filename[256];
  memset(tar_filename, '\0', 256);

  if (f_header->file_name_prefix[0] == '\0') {
    // We need to merge the two strings
    strcpy(tar_filename, f_header->file_name_prefix);
    strcat(tar_filename, f_header->file_name);
  } else {
    strcpy(tar_filename, f_header->file_name);
  }

  statbuf->status = FREE;
  statbuf->fs_file_id = file_descriptor;
  statbuf->flags = 0;
  statbuf->mountpoint = NULL;
  strcpy(statbuf->filename, tar_filename);
  statbuf->buf_read_pos = 0;
  statbuf->buf_write_pos = 0;
  statbuf->file_size = file_size;
}
