#include "vfs.h"
#include "fs/ramfs.h"
#include "fs/ustar.h"
#include "kassert.h"
#include "keyboard.h"
#include "mmu.h"
#include "sched.h"
#include "stdio.h"
#include "string.h"
#include "tasks.h"
#include "terminal.h"

#define SEPARATOR '/'

mountpoint_t *mountpoints;
file_descriptor_t vfs_open_files[MAX_OPENED_FILES];

void vfs_init() {
  mountpoints = mmu_kmalloc(MAX_MOUNTPOINTS * sizeof(mountpoint_t));
  memset(mountpoints, 0, MAX_MOUNTPOINTS * sizeof(mountpoint_t));

  // Initialize devices
  vfs_mount("ignored", MP_KEYB_PATH, MP_KEYB_FSTYPE);
  // strcpy(mountpoints[MP_KEYB].mountpoint, MP_KEYB_PATH);
  // strcpy(mountpoints[MP_KEYB].fs_type, MP_KEYB_FSTYPE);
  // mountpoints[MP_KEYB].operations = mmu_kmalloc(sizeof(fs_operations_t));
  // mountpoints[MP_KEYB].operations->open = &keyboard_open;
  // mountpoints[MP_KEYB].operations->read = &keyboard_read;
  // mountpoints[MP_KEYB].operations->write = &keyboard_write;

  vfs_mount("ignored", MP_TERMINAL_PATH, MP_TERMINAL_FSTYPE);
  // strcpy(mountpoints[MP_TERMINAL].mountpoint, MP_TERMINAL_PATH);
  // strcpy(mountpoints[MP_TERMINAL].fs_type, MP_TERMINAL_FSTYPE);
  // mountpoints[MP_TERMINAL].operations = mmu_kmalloc(sizeof(fs_operations_t));
  // mountpoints[MP_TERMINAL].operations->open = &terminal_open;
  // mountpoints[MP_TERMINAL].operations->read = &terminal_read;
  // mountpoints[MP_TERMINAL].operations->write = &terminal_write_from_buf;

  // Initialize first FS. Probably the ram disk. ("/")
  vfs_mount("ignored", MP_INITRAMDISK_PATH, MP_INITRAMDISK_FSTYPE);
  // strcpy(mountpoints[MP_INITRAMDISK].mountpoint, MP_INITRAMDISK_PATH);
  // strcpy(mountpoints[MP_INITRAMDISK].fs_type, MP_INITRAMDISK_FSTYPE);
  // mountpoints[MP_INITRAMDISK].operations =
  // mmu_kmalloc(sizeof(fs_operations_t));
  // mountpoints[MP_INITRAMDISK].operations->open = &ustar_open;
  // mountpoints[MP_INITRAMDISK].operations->read = &ustar_read;

  // Initialize all vfs file_descriptors.
  memset(vfs_open_files, 0, MAX_OPENED_FILES * sizeof(file_descriptor_t));
}

int vfs_mount(char *device, char *target, char *fs_type) {
  size_t i = 0;
  while (i < MAX_MOUNTPOINTS) {
    if ((mountpoints[i]).mountpoint[0] == '\0') {
      break;
    }
    i++;
  }

  if (i >= MAX_MOUNTPOINTS) {
    return ERROR;
  }

  strcpy(mountpoints[i].mountpoint, target);
  strcpy(mountpoints[i].fs_type, fs_type);
  strcpy(mountpoints[i].device, device);
  mountpoints[i].operations = mmu_kmalloc(sizeof(fs_operations_t));

  if (strcmp(fs_type, "ramfs")) {
    mountpoints[i].operations->open = &ramfs_open;
    mountpoints[i].operations->read = &ramfs_read;
    mountpoints[i].operations->write = &ramfs_write;
    mountpoints[i].operations->close = &ramfs_close;
  }

  if (strcmp(fs_type, "ustar")) {
    mountpoints[i].operations->open = &ustar_open;
    mountpoints[i].operations->read = &ustar_read;
    mountpoints[i].operations->write = &ustar_write;
    mountpoints[i].operations->close = &ustar_close;
  }

  if (strcmp(fs_type, "keyboard")) {
    mountpoints[i].operations->open = &keyboard_open;
    mountpoints[i].operations->read = &keyboard_read;
    mountpoints[i].operations->write = &keyboard_write;
    mountpoints[i].operations->close = &keyboard_close;
  }

  if (strcmp(fs_type, "terminal")) {
    mountpoints[i].operations->open = &terminal_open;
    mountpoints[i].operations->read = &terminal_read;
    mountpoints[i].operations->write = &terminal_write_from_buf;
    mountpoints[i].operations->close = &terminal_close;
  }

  return i;
}

int vfs_umount(char *device, char *target) {
  // TODO: do.
  return 0;
}

mountpoint_t *get_mountpoint(const char *path) {
  kassert(path[0] == SEPARATOR, "VFS: No relative paths yet!");

  mountpoint_t *deepest_mountpoint = NULL;
  size_t longest = 0;

  for (size_t i = 0; i < MAX_MOUNTPOINTS; i++) {
    mountpoint_t *m = (mountpoints + i);
    size_t length = strlen(m->mountpoint);
    char *includes = strstr(path, m->mountpoint);

    if ((includes != NULL) && (length > longest)) {
      deepest_mountpoint = m;
      longest = length;
    }
  }

  return deepest_mountpoint;
}

size_t get_mountpoint_depth(mountpoint_t *m) {
  return strcchr(m->mountpoint, SEPARATOR);
}

char *get_specific_fs_path(mountpoint_t *mp, const char *abs_path) {
  return strstr(abs_path, mp->mountpoint) + strlen(mp->mountpoint) + 1;
}

int vfs_open(const char *path, int flags, ...) {
  mountpoint_t *mountpoint = get_mountpoint(path);
  size_t vfs_id = 0;

  kassert(mountpoint != NULL, "VFS: no mountpoint found");
  kassert(mountpoint->operations != NULL,
          "VFS: mountpoint with null 'operations' member");
  kassert(mountpoint->operations->open != NULL,
          "VFS: mountpoint with NULL function pointer for 'open'");

  char *rel_path = get_specific_fs_path(mountpoint, path);

  int fs_specific_id = mountpoint->operations->open(rel_path, flags);
  kassert(fs_specific_id != ERROR, "VFS: FS driver returned error");

  // Search for available vfs file descriptor:
  while (vfs_open_files[vfs_id].status == USED && vfs_id < MAX_OPENED_FILES) {
    vfs_id++;
  }

  kassert(vfs_id < MAX_OPENED_FILES, "VFS: Too many opened files.");

  vfs_open_files[vfs_id] = (file_descriptor_t){
      .status = USED,
      .fs_file_id = fs_specific_id,
      .mountpoint = mountpoint,
      .buf_read_pos = 0,
      .buf_write_pos = 0,
      .file_size = 0,
      .file_buffer = 0,
  };

  strcpy(vfs_open_files[vfs_id].filename, path);

  return vfs_id;
}

int vfs_close(size_t vfs_fd_id) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];

  if (vfs_fd->status == FREE) {
    return 0;
  }

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  int fs_close_res = mp->operations->close(fs_specific_id);

  if (fs_close_res == 0) {
    vfs_fd->status = FREE;
  }

  return fs_close_res;
}

int vfs_read(size_t vfs_fd_id, void *buf, size_t nbytes) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];
  int bytes_read = 0;

  if (vfs_fd->status == FREE) {
    return ERROR;
  }

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  bytes_read = mp->operations->read(fs_specific_id, buf, nbytes);

  if (vfs_fd->buf_read_pos + nbytes < vfs_fd->file_size) {
    vfs_fd->buf_read_pos += nbytes;
  } else {
    vfs_fd->buf_read_pos = vfs_fd->file_size;
  }

  return bytes_read;
}

int vfs_write(size_t vfs_fd_id, void *buf, size_t nbytes) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];
  int bytes_written = 0;

  if (vfs_fd->status == FREE) {
    return ERROR;
  }

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  bytes_written = mp->operations->write(fs_specific_id, buf, nbytes);

  vfs_fd->buf_write_pos += nbytes;
  if (vfs_fd->buf_write_pos > vfs_fd->file_size) {
    vfs_fd->file_size = vfs_fd->buf_write_pos;
  }

  return bytes_written;
}

int vfs_lseek(size_t vfs_fd_id, int offset, int whence) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];
  int res_offset = 0;

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  res_offset = mp->operations->lseek(fs_specific_id, offset, whence);

  return res_offset;
}

size_t vfs_fd_from_task_fd(size_t task_fd) {
  size_t vfs_fd;
  task_block_t *tb = &task_blocks[current_task];
  vfs_fd = tb->open_fds[task_fd];
  return vfs_fd;
}
