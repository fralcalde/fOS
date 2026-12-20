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

// File opening flag definitions
/** \def O_RDONLY
 * \brief Read only access.
 *
 * \def O_WRONLY
 * \brief Write only access.
 *
 * \def O_RDWR
 * \brief Read/Write access.
 */
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 1 << 1

/** \def O_APPEND
 * \brief Write always moves the write pointer to the end of the file
 * before writing.
 */
#define O_APPEND 1 << 2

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

/** \struct stat_t
 * \brief The structure returned by the stat syscall
 * For now it's just the VFS' file descriptor structure.
 * \warn The mountpoint member points to a kernel memory region.
 */
typedef struct file_descriptor_t stat_t; // Forward declaration

/** \struct fs_operations_t
 * \brief Pointers to the specific file system functions
 */
typedef struct {
  int (*open)(const char *path, int flags, ...);
  int (*close)(int file_descriptor);
  size_t (*read)(int file_descriptor, void *read_buffer, size_t nbytes);
  size_t (*write)(int file_descriptor, const void *write_buffer, size_t nbytes);
  size_t (*lseek)(int file_descriptor, int offset, int whence);
  void (*stat)(const char *path, stat_t *statbuf);
  void (*fstat)(int file_descriptor, stat_t *statbuf);
} fs_operations_t;

// Mountpoints.
/** \struct mountpoint_t
 * \brief Mountpoint definition.
 */
typedef struct {
  char fs_type[VFS_TYPE_LENGTH];
  char device[VFS_PATH_LENGTH]; // Never used... Maybe some day :)
  char mountpoint[VFS_PATH_LENGTH];
  fs_operations_t *operations;
} mountpoint_t;

// File descriptors.
/** \struct file_descriptor_t
 * \brief File descriptor definition.
 */
typedef struct file_descriptor_t {
  vfs_fd_status status;           ///< Is this slot FREE or USED?
  int fs_file_id;                 ///< id in the specific impl of the FS.
  uint32_t flags;                 ///< File mode flags.
  mountpoint_t *mountpoint;       ///< The mountpoint it belongs to.
  char filename[VFS_PATH_LENGTH]; ///< The complete PATH of the file.
  size_t buf_read_pos;            ///< Position of the read pointer in the file.
  size_t buf_write_pos; ///< Position of the write pointer in the file.
  size_t file_size;     ///< File size.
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
void vfs_stat(const char *path, stat_t *statbuf);        // stat
void vfs_fstat(size_t vfs_fd_id, stat_t *statbuf);       // fstat

// Tasks module use this to get keyboard input without opening files every clock
// frame.
size_t vfs_keyboard_fd(void);
size_t vfs_terminal_fd(void);

#endif // !__VFS_H
