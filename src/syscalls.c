#include "syscalls.h"
#include "isr.h"
#include "kassert.h"
#include "mmu.h"
#include "mmu_defs.h"
#include "sched.h"
#include "stdbool.h"
#include "types.h"
#include "vfs.h"

long syscall_handler(long sysc_nr, long arg1, long arg2, long arg3, long arg4,
                     long arg5, long arg6) {
  long __res = 0;

  switch (sysc_nr) {
  case __NR_reboot:
    kassert(false, "Syscall: reboot not supported yet. Crazy I know.");
    break;

  // syscall mmap
  // Using this version of the syscall:
  // 	void *mmap(size_t length);
  // arg1: size_t length
  //
  // BUT THIS EXISTS (Check linux manual man 2 mmap):
  // 	void *mmap(void addr[length], size_t length, int prot, int
  // 	flags, int fd, off_t offset);
  case __NR_mmap:
    // kassert(arg3 == (PROT_READ | PROT_WRITE),
    //         "mmap: Only READ WRITE is supported.");
    // kassert(arg4 == MAP_ANONYMOUS, "mmap: Only anonymous pages.");
    // kassert(arg5 == 0, "mmap: Only fd == 0 is supported.");
    // size_t bytes = arg2;
    size_t mmap_bytes = (size_t)arg1;
    size_t mmap_needed_pages = mmap_bytes / PAGE_SIZE + 1;
    __res = (long)mmu_pfalloc(current_task, mmap_needed_pages);
    break;

  // syscall munmap
  // 	void mmu_free(vaddr_t vaddr)
  // arg1: vaddr_t vaddr
  case __NR_munmap:
    vaddr_t munmap_vaddr = (vaddr_t)arg1;
    mmu_pffree(current_task, munmap_vaddr);
    break;

    // syscall open
    // 	int open(const char *path, int flags);
    // arg1: const char *path
    // arg2: int flags
  case __NR_open:
    const char *open_path = (char *)arg1;
    size_t open_flags = (int)arg2;
    __res = (long)open(open_path, open_flags);
    break;

    // syscall read
    // 	int read(size_t fd, void *buf, size_t flags)
    // arg1: size_t fd
    // arg2: void *buf
    // arg3: size_t flags
  case __NR_read:
    size_t read_fd = (size_t)arg1;
    void *read_buf = (void *)arg2;
    size_t read_flags = (size_t)arg3;
    __res = (long)read(read_fd, read_buf, read_flags);
    break;

  // syscall write
  // 	int write(size_t vfs_fd_id, void *buf, size_t nbytes);
  // arg1: size_t vfs_fd_id
  // arg2: void *buf
  // arg3: size_t nbytes
  case __NR_write:
    size_t write_fd = (size_t)arg1;
    void *write_buf = (void *)arg2;
    size_t write_nbytes = (size_t)arg3;
    __res = (long)write(write_fd, write_buf, write_nbytes);
    break;

    // syscall close
    // 	int syscall_close(size_t vfs_fd_id);
    // arg1: size_t vfs_fd_id
  case __NR_close:
    size_t close_fd = (size_t)arg1;
    __res = (long)close(close_fd);
    break;

  case __NR_execve:
    kassert(false, "__NR_execve syscall not implemented yet.");
    break;

    // syscall exit
    // 	[noreturn] exit()
  case __NR_exit:
    _isr89();
    break;

  // And MANY MORE SYSCALLS. IF I had them...
  default:
    kassert(false, "Unrecognized syscall number. how did this even happen? "
                   "Please! I NEED TO KNOW!!!");
  }

  return __res;
}
