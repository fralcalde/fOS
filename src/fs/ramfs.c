#include "ramfs.h"
#include "../kassert.h"
#include "../mmu.h"
#include "../string.h"

static ramfs_fd_t files[RAMFS_MAX_OPEN_FILES];

void ramfs_init() {
  memset(files, 0, sizeof(ramfs_fd_t) * RAMFS_MAX_OPEN_FILES);
}

int ramfs_open(const char *path, int flags, ...) {
  // Find free file descriptor
  size_t i = 0;
  while (i < RAMFS_MAX_OPEN_FILES) {
    if (files[i].status == FREE) {
      // Found a free file descriptor
      break;
    }
    i++;
  }

  if (i >= RAMFS_MAX_OPEN_FILES) {
    return ERROR;
  }

  files[i].status = USED;
  files[i].id = i;
  files[i].flags = flags;
  files[i].file_addr = (paddr_t)mmu_kmalloc(PAGE_SIZE);
  files[i].file_size = 0;
  files[i].read_buf = 0;
  files[i].write_buf = 0;

  return i;
}

int ramfs_close(int fd) {
  files[fd].status = FREE;
  mmu_kpffree((vaddr_t)files[fd].file_addr);
  files[fd].file_size = 0;
  files[fd].read_buf = 0;
  files[fd].write_buf = 0;

  return 0;
}

size_t ramfs_read(int fd, void *buf, size_t nbytes) {
  ramfs_fd_t *f = &files[fd];

  if (f->read_buf + nbytes > f->file_size) {
    nbytes = f->file_size - f->read_buf;
  }

  memcpy((char *)buf, (char *)(f->file_addr + f->read_buf), nbytes);
  f->read_buf += nbytes;

  return nbytes;
}

size_t ramfs_write(int fd, const void *buf, size_t nbytes) {
  ramfs_fd_t *f = &files[fd];

  // If the file is not open in any of the write modes.
  if ((f->flags & (O_WRONLY | O_RDWR)) == 0) {
    return 0;
  }

  // If the file is open in APPEND mode we set the write pointer to the end of
  // the file befor any operations.
  if ((f->flags & O_APPEND) != 0) {
    f->write_buf = f->file_size;
  }

  kassert(
      f->write_buf + nbytes < PAGE_SIZE,
      "RAMFS: File run out of space! And expanding it is not supported yet.");

  memcpy((char *)(f->file_addr + f->write_buf), (char *)buf, nbytes);

  f->write_buf += nbytes;

  if (f->write_buf > f->file_size) {
    f->file_size = f->write_buf;
  }

  return nbytes;
}

size_t ramfs_lseek(int fs_specific_id, int offset, int whence) {
  ramfs_fd_t *fd = &files[fs_specific_id];
  size_t res = -1;

  // FIXME: The file 'mode' should define which offset we set.
  switch (whence) {
  case SEEK_SET:
    fd->read_buf = offset;
    fd->write_buf = offset;
    res = offset;
    break;

  case SEEK_CUR:
    res = fd->read_buf + offset;
    fd->read_buf += offset;
    fd->write_buf += offset;
    break;

  case SEEK_END:
    fd->write_buf = fd->file_size + offset;
    fd->read_buf = fd->file_size + offset;
    res = fd->file_size + offset;
    break;

  default:
    return ERROR;
  }

  return res;
}

/** \warn The problem with this function is that we don't keep track of
 * 'existing files'. We just open new ones everytime... So there's no way to
 * implement it.
 */
void ramfs_stat(const char *path, stat_t *statbuf) {
  kassert(false, "ramfs: stat not implemented.");
}

void ramfs_fstat(int fs_specific_id, stat_t *statbuf) {
  ramfs_fd_t *f = &files[fs_specific_id];

  statbuf->status = f->status;
  statbuf->fs_file_id = f->id;
  statbuf->flags = f->flags;
  statbuf->mountpoint = NULL;

  // char *filename = mmu_kmalloc(VFS_PATH_LENGTH);
  // sprintf(filename, "%zu", f->file_addr);
  // strcpy(statbuf->filename, filename);
  // mmu_kpffree((vaddr_t)filename);
  memset(statbuf->filename, '\0', VFS_PATH_LENGTH);
  *(size_t *)statbuf->filename = f->file_addr;

  statbuf->file_size = f->file_size;
  statbuf->buf_read_pos = f->read_buf;
  statbuf->buf_write_pos = f->write_buf;
}
