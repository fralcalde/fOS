#include "../unistd.h"

void utask_test() {
  int res = syscall_open("/initramdisk/initramfs/lorem-ipsum", 0);

  for (unsigned long long i = 0;; i++) {
    if (i % 1000000 == 0) {
      syscall_write(1, "u", 1);
    }
  }
}

__attribute__((section(".text.main"))) int main(int argc, char *argv[]) {
  utask_test();
  syscall_exit();
  return 0;
}
