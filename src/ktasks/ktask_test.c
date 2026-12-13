#include "ktask_test.h"
#include "../elf/elf.h"
#include "../mmu.h"
#include "../sched.h"
#include "../shared.h"
#include "../string.h"
#include "../unistd.h"
#include "../vfs.h"
#include <stdbool.h>

void wait_for_enter() {
  char *input = mmu_kmalloc(1);
  while (*input != '\n') {
    syscall_read(STDIN_FILENO, input, 1);
  }
  memset(input, '\0', 1);
  mmu_kpffree((vaddr_t)input);
}

void ktask_file_test() {
  // File testing!!

  printf("This kernel task performs some file tests.\n"
         "1. First let's try opening a file and reading only 32 bytes of data "
         "from it.\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  // Reading file from initramdisk.
  char *data = mmu_kmalloc(32);
  memset(data, '\0', 32);
  int fd = vfs_open("/initramdisk/lorem-ipsum", O_RDONLY);
  vfs_read(fd, data, 31);
  printf("Reading 32 bytes from file /initramdisk/lorem-ipsum: \n%s\n\n", data);

  printf("2. Now let's try to read some file stats:\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  // ustar_fstat testing
  stat_t *lorem_stat = mmu_kmalloc(sizeof(stat_t));
  vfs_fstat(fd, lorem_stat);
  printf("fstat returned: \n");
  printf("\tstatus: %i\n", lorem_stat->status);
  printf("\tfs_file_id: %i\n", lorem_stat->fs_file_id);
  printf("\tflags: %b\n", lorem_stat->flags);
  printf("\tfile_size: %zu\n", lorem_stat->file_size);
  printf("\n");

  printf("3. Now that we know the file size we can read the whole thing:\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  memset(data, '\0', PAGE_SIZE - 1);
  vfs_read(fd, data, lorem_stat->file_size);
  printf("%s\n", data);
  mmu_kpffree((vaddr_t)data);

  printf("4. And then close it with vfs_close.\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  vfs_close(fd);

  printf(
      "5. Let's try to read directly from the terminal (/dev/terminal). Since "
      "it is handled like a file through the VFS.\n");
  printf("Don't worry if it looks a bit wrong, it is not supposed to be used "
         "like this!\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  // Reading from terminal
  char *terminal = mmu_kmalloc(80 * 5);
  memset(terminal, '\0', PAGE_SIZE);
  int fd2 = vfs_open("/dev/terminal", 0);
  vfs_read(fd2, terminal, 80 * 5);
  // terminal_read(0, terminal, 80 * 5);
  printf("Reading from terminal: \n%s\n\n", terminal);

  printf("6. What about WRITING directly to the terminal?? That shouldn't be "
         "legal...\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  // Writing to terminal
  data = "Escribir directo a /dev/terminal es todo un tema viste...\n\n";
  int fd3 = vfs_open("/dev/terminal", 0);
  vfs_write(fd3, data, strlen(data));
  vfs_close(fd3);

  // Reading from keyboard
  // For this test we need to enable interrupts and load this task into TR
  // This works like a minimal shell :D
  printf("7. We will now read directly from the keyboard driver.\n");
  printf(
      "Beware!! The keyboard probably won't respond properly to user input!\n");
  printf("This is because we are \"stealing\" characters from the keyboard's "
         "input buffer at the same time as the kernel tries to read them.\n");
  printf("Oh well... It's just for show...\n");
  printf("Press enter to continue...\n\n");
  wait_for_enter();

  int fd4 = vfs_open("/dev/keyboard", 0);
  char *keyb_data = mmu_kmalloc(256);
  char *keyb_char = mmu_kmalloc(1);
  while (true) {
    printf("Input 'end' to kill this task.\n");
    printf("Keyb input: ");
    memset(keyb_data, '\0', 256);
    memset(keyb_char, '\0', 1);

    while (true) {
      vfs_read(fd4, keyb_char, 1);

      if (*keyb_char == '\n') {
        break;
      }

      if (*keyb_char == '\0') {
        continue;
      }

      printf("%c", keyb_char);
      // The terminal will remove characters but the backspace characters will
      // stay in memory. We have to remove them from the line.
      if (*keyb_char == '\b') {
        strbackspace(keyb_data);
      } else {
        strcatc(keyb_data, *keyb_char);
      }
    }

    if (strcmp(keyb_data, "end") == 0) {
      goto end;
    }

    printf("\nEntered line was: %s\n\n", keyb_data);
  }

end:
  vfs_close(fd4);
  printf("\nSYSCALL_EXIT()\n");
  mmu_kpffree((vaddr_t)keyb_data);
  mmu_kpffree((vaddr_t)keyb_char);
  syscall_exit();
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
}

void ktask_elf_test() {
  int fd = vfs_open("/initramdisk/utask_test.elf", 0);
  stat_t *statbuf = (stat_t *)mmu_kmalloc(sizeof(stat_t));
  vfs_fstat(fd, statbuf);

  // Read the file from the RAMDISK.
  // We don't have a way to know the file size yet... I just get it from the
  // host machine's file system.
  size_t file_size = statbuf->file_size;
  void *file = mmu_kmalloc(file_size);
  memset(file, '\0', file_size);

  vfs_read(fd, file, file_size);

  print_eheader((Elf32_Ehdr *)file);
  print_pheaders((Elf32_Ehdr *)file);

  size_t task_id = launch_elf(file);
  sched_enable_task(task_id);
  select_task(task_id);

  for (size_t i = 0;; i++) {
    if (i % 10000000 == 0) {
      syscall_write(1, "k", 1);
    }
  }

  syscall_exit();
}

void ktask_syscall_test() {
  while (true) {
    syscall_write(1, "un string jej", 10);
  }
}

void ktask_lseek_test() {
  char *data = mmu_kmalloc(32);
  int fd = vfs_open("/random-file", O_RDWR);
  char *text = "Some text in the file.";
  size_t len = strlen(text);
  int offset = 0;

  memset(data, '\0', 32);
  vfs_write(fd, text, len);
  vfs_read(fd, data, len);
  printf("Reading: %s\n", data);

  offset = 5;
  memset(data, '\0', 32);
  vfs_lseek(fd, offset, SEEK_SET);
  vfs_read(fd, data, len - offset);
  printf("SEEK_SET offset 5: %s\n", data);

  memset(data, '\0', 32);
  offset = -5;
  vfs_lseek(fd, offset, SEEK_CUR);
  vfs_read(fd, data, 5);
  printf("SEEK_CUR offset -5: %s\n", data);

  memset(data, '\0', 32);
  offset = -5;
  vfs_lseek(fd, offset, SEEK_END);
  vfs_read(fd, data, 5);
  printf("SEEK_END offset -5: %s\n", data);

  while (true)
    ;
}

void ktask_launch_shell() {
  // Open file
  int fd = vfs_open("/initramdisk/ashell.elf", 0);
  // Read file stat for file size
  stat_t *statbuf = (stat_t *)mmu_kmalloc(sizeof(stat_t));
  vfs_fstat(fd, statbuf);
  size_t file_size = statbuf->file_size;
  // Reserve needed memory
  void *file = mmu_kmalloc(file_size);
  memset(file, '\0', file_size);
  // Move file contents into memory
  vfs_read(fd, file, file_size);

  print_eheader((Elf32_Ehdr *)file);
  print_pheaders((Elf32_Ehdr *)file);

  size_t task_id = launch_elf(file);
  sched_enable_task(task_id);
  select_task(task_id);

  syscall_exit();
}
