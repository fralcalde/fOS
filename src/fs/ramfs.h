#ifndef __RAMFS_H__
#define __RAMFS_H__

#include "../types.h"
#include "../vfs.h"

#define RAMFS_MAX_OPEN_FILES 256

typedef struct {
  vfs_fd_status status;
  size_t id;
  uint32_t flags;
  paddr_t file_addr;
  size_t file_size;
  size_t read_buf;
  size_t write_buf;
} ramfs_fd_t;

void ramfs_init(void);
int ramfs_open(const char *path, int flags, ...);
int ramfs_close(int fs_specific_id);
size_t ramfs_read(int fs_specific_id, void *buf, size_t nbytes);
size_t ramfs_write(int fs_specific_id, const void *buf, size_t nbytes);
size_t ramfs_lseek(int fs_specific_id, int offset, int whence);

#endif // !__RAMFS_H__
