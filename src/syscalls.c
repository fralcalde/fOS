#include "syscalls.h"
#include "elf/elf.h"
#include "isr.h"
#include "kassert.h"
#include "mmu.h"
#include "sched.h"
#include "stdbool.h"
#include "tasks.h"
#include "types.h"
#include "vfs.h"

long syscall_handler(long sysc_nr, long arg1, long arg2, long arg3, long arg4,
                     long arg5, long arg6) {
  long __res = 0;

  switch (sysc_nr) {
  case __NR_reboot: {
    kassert(false, "Syscall: reboot not supported yet. Crazy I know.");
    break;
  }

  // syscall mmap
  // Using this version of the syscall:
  // 	void *mmap(size_t length);
  // arg1: size_t length
  case __NR_mmap: {
    size_t mmap_bytes = (size_t)arg1;
    size_t mmap_needed_pages = mmap_bytes / PAGE_SIZE + 1;
    __res = (long)mmu_pfalloc(current_task, mmap_needed_pages);
    break;
  }

  // syscall munmap
  // 	void mmu_free(vaddr_t vaddr)
  // arg1: vaddr_t vaddr
  case __NR_munmap: {
    vaddr_t munmap_vaddr = (vaddr_t)arg1;
    mmu_pffree(current_task, munmap_vaddr);
    break;
  }

    // syscall open
    // 	int open(const char *path, int flags);
    // arg1: const char *path
    // arg2: int flags
  case __NR_open: {
    const char *open_path = (char *)arg1;
    size_t open_flags = (int)arg2;
    int open_vfs_fd = (long)vfs_open(open_path, open_flags);
    __res = task_add_open_fd(current_task, open_vfs_fd);
    break;
  }

    // syscall read
    // 	int read(size_t fd, void *buf, size_t flags)
    // arg1: size_t fd
    // arg2: void *buf
    // arg3: size_t flags
  case __NR_read: {
    size_t read_fd = task_get_vfs_fd(current_task, (size_t)arg1);
    void *read_buf = (void *)arg2;
    size_t read_flags = (size_t)arg3;
    __res = (long)vfs_read(read_fd, read_buf, read_flags);
    break;
  }

  // syscall write
  // 	int write(size_t vfs_fd_id, void *buf, size_t nbytes);
  // arg1: size_t vfs_fd_id
  // arg2: void *buf
  // arg3: size_t nbytes
  case __NR_write: {
    size_t write_fd = task_get_vfs_fd(current_task, (size_t)arg1);
    void *write_buf = (void *)arg2;
    size_t write_nbytes = (size_t)arg3;
    __res = (long)vfs_write(write_fd, write_buf, write_nbytes);
    break;
  }

    // syscall close
    // 	int syscall_close(size_t vfs_fd_id);
    // arg1: size_t vfs_fd_id
  case __NR_close: {
    size_t close_fd = (size_t)arg1;
    size_t close_vfs_fd = task_get_vfs_fd(current_task, close_fd);
    task_remove_open_fd(current_task, close_fd);
    __res = (long)vfs_close(close_vfs_fd);
    break;
  }

  /** syscall stat
   * void syscall_stat(const char *path, stat_t *statbuf)
   */
  case __NR_stat: {
    const char *stat_path = (char *)arg1;
    stat_t *stat_statbuf = (stat_t *)arg2;
    vfs_stat(stat_path, stat_statbuf);
    __res = 1;
    break;
  }

  /** syscall fstat
   * void syscall_fstat(int fd, stat_t *statbuf)
   */
  case __NR_fstat: {
    size_t fstat_fd = (size_t)arg1;
    size_t fstat_vfs_fd = task_get_vfs_fd(current_task, fstat_fd);
    stat_t *fstat_statbuf = (stat_t *)arg2;
    vfs_fstat(fstat_vfs_fd, fstat_statbuf);
    __res = 1;
    break;
  }

  case __NR_execve: {
    const char *path = (const char *)arg1;
    const char **argv = (const char **)arg2;
    const char **envp = (const char **)arg3;
    __res = execve(path, argv, envp);
    break;
  }

    // syscall exit
    // 	[noreturn] exit()
  case __NR_exit: {
    // Print whatever was left from stdout into terminal
    tasks_screen_update();
    end_task(current_task);
    sched_deschedule(current_task);
    _isr89();
    break;
  }

  // And MANY MORE SYSCALLS. IF I had them...
  default: {
    kassert(false, "Unrecognized syscall number.");
  }
  }

  return __res;
}

int execve(const char *path, const char *argv[], const char *envp[]) {
  // Read file contents in memory.
  int program_fd = vfs_open(path, O_RDONLY);
  stat_t *statbuf = (stat_t *)mmu_kpfalloc(sizeof(stat_t));
  vfs_fstat(program_fd, statbuf);
  size_t program_size = statbuf->file_size;
  void *program = (void *)mmu_kpfalloc(program_size / PAGE_SIZE);
  vfs_read(program_fd, program, program_size);

  // Launch the program.
  size_t task_id = launch_elf(program);
  sched_enable_task(task_id);
  select_task(task_id);

  // Count number of arguments.
  // int argc = 0;
  //
  // while ((argv + argc) != NULL) {
  //   argc++;
  // }

  return task_id;
}
