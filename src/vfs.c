#include "vfs.h"
#include "kassert.h"
#include "mmu.h"
#include "stdio.h"
#include "string.h"

#define SEPARATOR '/'

mountpoint_t *mountpoints;
file_descriptor_t vfs_open_files[MAX_OPENED_FILES];

void vfs_init() {
  mountpoints = mmu_kmalloc(MAX_MOUNTPOINTS * sizeof(mountpoint_t));
  memset(mountpoints, 0, MAX_MOUNTPOINTS * sizeof(mountpoint_t));
  // Initialize first FS. Probably the ram disk.
  strcpy(mountpoints->fs_type, "ustar");
  memset(mountpoints->device, '\0', VFS_TYPE_LENGTH);
  strcpy(mountpoints->mountpoint, "/");

  memset((mountpoints + 1)->fs_type, '\0', VFS_TYPE_LENGTH);
  memset((mountpoints + 1)->device, '\0', VFS_TYPE_LENGTH);
  strcpy((mountpoints + 1)->mountpoint, "/home/gopro");

  memset((mountpoints + 2)->fs_type, '\0', VFS_TYPE_LENGTH);
  memset((mountpoints + 2)->device, '\0', VFS_TYPE_LENGTH);
  strcpy((mountpoints + 2)->mountpoint, "/mnt");

  // Initialize all vfs file_descriptors.
  memset(vfs_open_files, 0, MAX_OPENED_FILES * sizeof(file_descriptor_t));

  char *s1 = "/home/gopro/Documents";
  char *res1 = get_specific_fs_path(&mountpoints[1], s1);
  printf("The fs specific path is: %s\n", res1);
}

int vfs_mount(char *device, char *target, char *fs_type) {
  mountpoint_t *mountpoint = mmu_kmalloc(sizeof(mountpoint_t));
  if (mountpoint == NULL) {
    return -1;
  }

  strcpy(mountpoint->device, device);
  strcpy(mountpoint->mountpoint, target);
  strcpy(mountpoint->fs_type, fs_type);
  mountpoint->operations = NULL;

  return 0;
}

int vfs_umount(char *device, char *target) {
  // TODO: do.
  return 0;
}

mountpoint_t *get_mountpoint(const char *path) {
  kassert(path[0] == SEPARATOR, "No relative paths yet!");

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
  return strstr(abs_path, mp->mountpoint) + strlen(mp->mountpoint);
}

int open(const char *path, int flags, ...) {
  mountpoint_t *mountpoint = get_mountpoint(path);
  size_t vfs_id = 0;

  kassert(mountpoint != NULL, "VFS: no mountpoint found");

  char *rel_path = get_specific_fs_path(mountpoint, path);

  int fs_specific_id = mountpoint->operations->open(path, flags);
  kassert(fs_specific_id != ERROR, "VFS: FS driver returned error");

  // Search for available vfs file descriptor:
  while (vfs_open_files[vfs_id].status != USED && vfs_id < MAX_OPENED_FILES) {
    vfs_id++;
  }

  kassert(vfs_id < MAX_OPENED_FILES, "VFS: Too many opened files.");

  vfs_open_files[vfs_id] = (file_descriptor_t){
      .status = USED,
      .fs_file_id = fs_specific_id,
      .mountpoint = mountpoint,
      .filename = (char *)path,
      .buf_read_pos = 0,
      .buf_write_pos = 0,
      .file_size = 0,
      .file_buffer = 0,
  };

  return vfs_id;
}

int close(size_t vfs_fd_id) {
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

int read(size_t vfs_fd_id, void *buf, size_t nbytes) {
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

int write(size_t vfs_fd_id, void *buf, size_t nbytes) {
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
