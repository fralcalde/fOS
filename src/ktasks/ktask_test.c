#include "ktask_test.h"
#include "../elf/elf.h"
#include "../mmu.h"
#include "../string.h"
#include "../unistd.h"
#include "../vfs.h"
#include <stdbool.h>

void ktask_file_test() {
  // File testing!!

  // Reading file from initramdisk.
  char *data = mmu_kmalloc(32);
  memset(data, '\0', 32);
  int fd = open("/initramdisk/initramfs/lorem-ipsum", 0);
  read(fd, data, 31);
  printf(
      "Reading 32 bytes from file /initramdisk/initramfs/lorem-ipsum: \n%s\n",
      data);
  mmu_kpffree((vaddr_t)data);

  // Reading from terminal
  char *terminal = mmu_kmalloc(80 * 5);
  memset(terminal, '\0', PAGE_SIZE);
  int fd2 = open("/dev/terminal", 0);
  read(fd2, terminal, 80 * 5);
  // terminal_read(0, terminal, 80 * 5);
  printf("Reading from terminal: \n%s\n", terminal);

  // Writing to terminal
  data = "Escribir directo a /dev/terminal es todo un tema viste...\n";
  int fd3 = open("/dev/terminal", 0);
  write(fd3, data, strlen(data));

  // Reading from keyboard
  // For this test we need to enable interrupts and load this task into TR
  // This works like a minimal shell :D
  int fd4 = open("/dev/keyboard", 0);
  char *keyb_data = mmu_kmalloc(256);
  char *keyb_char = mmu_kmalloc(1);
  while (true) {
    printf("Keyb input: ");
    do {
      read(fd4, keyb_char, 1);
      printf("%c", keyb_char);
      strcatc(keyb_data, *keyb_char);
    } while (*keyb_char != '\n');

    printf("Entered line was: %s", keyb_data);
    memset(keyb_data, '\0', 256);
  }

  mmu_kpffree((vaddr_t)keyb_data);
  mmu_kpffree((vaddr_t)keyb_char);

  while (true) {
  }
}

void ktask_test2() {
  char *data = mmu_kmalloc(100);
  for (size_t i = 0;; i++) {
    if (i % 10000000 == 0) {
      sprintf(data, "/dev/task%i/stdin", i);
      printf("%s\n", data);
    }
  }

  sprintf(data, "Algo de texto: %s", "jejeje");
  printf("%s\n", data);

  while (true) {
  }
}

void ktask_elf_test() {
  // Read the file from the RAMDISK.
  // We don't have a way to know the file size yet... I just get it from the
  // host machine's file system.
  size_t file_size = PAGE_SIZE;
  void *file = mmu_kmalloc(file_size);
  memset(file, '\0', file_size);
  int fd = open("/initramdisk/initramfs/utask_test.elf", 0);
  read(fd, file, file_size);

  Elf32_Ehdr *ehdr = file;
  printf("Header E_IDENT: %s\n", ehdr->e_ident);
  printf("Verifying header content: ");
  bool res = verify_executable_header(ehdr);
  if (res) {
    printf("ACCEPTED!!!\n");
  } else {
    printf("REJECTED ):\n");
  }

  Elf32_Phdr *phdr = (Elf32_Phdr *)((Elf32_Addr)ehdr + ehdr->e_phoff);
  printf("Program header type: %i\n", phdr->p_type);

  for (uint32_t i = 0; i < 10000000; i++) {
  };
  syscall_exit();
}

void ktask_syscall_test() {
  while (true) {
    syscall_write(1, "un string jej", 10);
  }
}
