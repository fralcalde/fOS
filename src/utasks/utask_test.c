#include "../unistd.h"
#include "lib/malloc.h"
#include "lib/stdio.h"

#define PAGE_SIZE 4096
#define CHAR_ENTER '\n'

void wait_for_enter() {
  char *input = malloc(1);
  while (*input != CHAR_ENTER) {
    syscall_read(STDIN_FILENO, input, 1);
  }
  free(input);
}

void utask_test() {
  // Open a file
  int fd = syscall_open("/initramdisk/initramfs/lorem-ipsum", 0);

  // Query file size
  stat_t *statbuf = malloc(sizeof(stat_t));
  syscall_fstat(fd, statbuf);
  printf("File size: %zu\n", statbuf->file_size);

  // Reserve some memory
  char *mem = malloc(statbuf->file_size);

  // Read file contents into reserved memory
  size_t rbytes = syscall_read(fd, mem, statbuf->file_size);

  // Print
  printf("%s\n", mem);
  printf("Bytes read: %zu\n", rbytes);

  // Reserve some memory with malloc
  char *mem2 = malloc(8);
  mem2 = "Termine.";
  printf("%s\n", mem2);

  // Free the memory
  free(mem2);
  free(mem);

  printf("Press enter to end task.");
  wait_for_enter();
  return;
}

int main(int argc, char *argv[]) {
  utask_test();
  return 0;
}

void _start() {
  int res = main(0, NULL);
  syscall_exit();
}
