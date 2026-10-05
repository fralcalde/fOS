/** \file vfs.h
 *  \brief Virtual file system.
 *
 *  Provides an abstraction layer for files.
 */
#ifndef __VFS_H
#define __VFS_H

#include "types.h"

/** \def VFS_TYPE_LENGTH The maximum number of characters the name of a file
 * system type can have
 * \def VFS_PATH_LENGTH The maximum number of characters a path can use.
 * \def MAX_MOUNTPOINTPS The maximum number of mountpoints the VFS supports.
 * \def MAX_OPENED_FILES The maximum number of open files the VFS supports at a
 * time.
 */
#define VFS_TYPE_LENGTH 32
#define VFS_PATH_LENGTH 64
#define MAX_MOUNTPOINTS 32
#define MAX_OPENED_FILES 64

/** \def SEEK_SET
 * \brief The file offset is set to the given offset.
 *
 * \def SEEK_CUR
 * \brief The file offset is set to the current location plus the given offset.
 *
 * \def SEEK_END
 * \brief The file offset is set to the size of the file plus the given offset.
 */
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

// Pre-defined mountpoints:
// 		Mountpoint for keyboard.
#define MP_KEYB 0
#define MP_KEYB_PATH "/dev/keyboard"
#define MP_KEYB_FSTYPE "keyboard"

// 		Mountpoint for terminal.
#define MP_TERMINAL 1
#define MP_TERMINAL_PATH "/dev/terminal"
#define MP_TERMINAL_FSTYPE "terminal"

// 		Mountpoint for the initial ramdisk.
#define MP_INITRAMDISK 2
#define MP_INITRAMDISK_PATH "/initramdisk"
#define MP_INITRAMDISK_FSTYPE "ustar"

#define ERROR -1

typedef enum {
  FREE,
  USED,
} vfs_fd_status;

/** \struct fs_operations_t
 * \brief Pointers to the specific file system functions
 */
typedef struct {
  int (*open)(const char *path, int flags, ...);
  int (*close)(int file_desriptor);
  size_t (*read)(int file_descriptor, void *read_buffer, size_t nbytes);
  size_t (*write)(int file_descriptor, const void *write_buffer, size_t nbytes);
  size_t (*lseek)(int file_descriptor, int offset, int whence);
} fs_operations_t;

// Mountpoints.
typedef struct {
  char fs_type[VFS_TYPE_LENGTH];
  char device[VFS_PATH_LENGTH]; // Never used... Maybe some day :)
  char mountpoint[VFS_PATH_LENGTH];
  fs_operations_t *operations;
} mountpoint_t;

// File descriptors.
typedef struct {
  // USED file descriptor?
  // FREE file descriptor?
  vfs_fd_status status;
  int fs_file_id; // File system specific identification.
  mountpoint_t *mountpoint;
  char filename[VFS_PATH_LENGTH];
  size_t buf_read_pos;
  size_t buf_write_pos;
  size_t file_size;
  char *file_buffer;
} file_descriptor_t;

void vfs_init(void);
int vfs_mount(char *device, char *target, char *fs_type);
int vfs_umount(char *device, char *target);
static mountpoint_t *get_mountpoint(const char *path);
static size_t get_mountpoint_depth(mountpoint_t *m);
static char *get_specific_fs_path(mountpoint_t *mp, const char *abs_path);
int vfs_open(const char *path, int flags, ...);
int vfs_close(size_t vfs_fd_id);
int vfs_read(size_t vfs_fd_id, void *buf, size_t nbytes);
int vfs_write(size_t vfs_fd_id, void *buf, size_t nbytes);
int vfs_lseek(size_t vfs_fd_id, int offset, int whence); // long seek

#endif // !__VFS_H
