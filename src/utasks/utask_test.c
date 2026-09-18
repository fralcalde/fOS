#include "../unistd.h"

void utask_test() {
  int res = syscall_open("/initramdisk/initramfs/lorem-ipsum", 0);
  syscall_write(1, "un string jej", 14);
  syscall_write(1, "un string jej", 14);
  syscall_exit();
}

int main(int argc, char *argv[]) {
  utask_test();
  return 0;
}
