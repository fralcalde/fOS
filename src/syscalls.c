#include "syscalls.h"
#include "kassert.h"
#include "mmu.h"
#include "sched.h"
#include "stdbool.h"

long syscall_handler(long sysc_nr, long arg1, long arg2, long arg3, long arg4,
                     long arg5) {
  long __res = 0;

  switch (sysc_nr) {
  case __NR_mmap:
    __res = (long)mmu_pfalloc(current_task, (size_t)arg2);
    break;

  default:
    kassert(false, "unrecognized syscall number. how did this even happen? "
                   "Please! I NEED TO KNOW!!!");
  }

  return __res;
}
