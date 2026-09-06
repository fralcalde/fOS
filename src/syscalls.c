#include "syscalls.h"
#include "kassert.h"
#include "mmu.h"
#include "mmu_defs.h"
#include "sched.h"
#include "stdbool.h"

long syscall_handler(long sysc_nr, long arg1, long arg2, long arg3, long arg4,
                     long arg5, long arg6) {
  long __res = 0;

  switch (sysc_nr) {
  case __NR_reboot:
    kassert(false, "Syscall: reboot not supported yet. Crazy I know.");
    break;

    // syscall mmap
    // 	void *mmap(void addr[length], size_t length, int prot, int
    // 	flags, int fd, off_t offset);
    // arg1: void addr[length]
    // arg2: size_t length
    // arg3: int prot
    // arg4: int flags
    // arg5: int fd
    // arg6: off_t offset
  case __NR_mmap:
    kassert(arg3 == (PROT_READ | PROT_WRITE),
            "mmap: Only READ WRITE is supported.");
    kassert(arg4 == MAP_ANONYMOUS, "mmap: Only anonymous pages.");
    kassert(arg5 == 0, "mmap: Only fd == 0 is supported.");
    size_t bytes = arg2;
    size_t needed_pages = bytes / PAGE_SIZE + 1;
    __res = (long)mmu_pfalloc(current_task, needed_pages);
    break;

    // syscall munmap
    // 	int munmap(void addr[length], size_t length);
    // arg1: void addr[length]
    // arg2: size_t length
  case __NR_munmap:
    mmu_pffree(current_task, (vaddr_t)arg1);
    break;

    // And MANY MORE SYSCALLS. IF I had them...

  default:
    kassert(false, "Unrecognized syscall number. how did this even happen? "
                   "Please! I NEED TO KNOW!!!");
  }

  return __res;
}
