#include "../unistd.h"
#include "lib/malloc.h"
#include "lib/stdio.h"

#define PAGE_SIZE 4096

void utask_test() {
  // Reserve some memory
  char *mem = (char *)syscall_mmap(PAGE_SIZE);

  // Open a file
  int fd = syscall_open("/initramdisk/initramfs/lorem-ipsum", 0);

  // Read file contents into reserved memory
  size_t rbytes = syscall_read(fd, mem, PAGE_SIZE);

  // Print
  printf("%s\n", mem);
  printf("Bytes read: %zu\n", rbytes);

  // Reserve some memory with malloc
  char *mem2 = malloc(8);
  mem2 = "Termine.";
  printf("%s\n", mem2);

  // Free the memory
  free(mem2);

  for (size_t i = 0;; i++) {
    if (i % 1000000 == 0) {
      printf("u");
    }
  }
}

int main(int argc, char *argv[]) {
  utask_test();
  return 0;
}

void _start() {
  int res = main(0, NULL);
  syscall_exit();
}
