#include "task_lib.h"

void task(void) {
  screen *pantalla =
      malloco(TASK_VIEWPORT_WIDTH * TASK_VIEWPORT_HEIGHT * sizeof(screen));
  char *message = malloco(17 * sizeof(char));
  *message = 'T';
  // message = "Task that ends..";

  char *mem_dst = malloco(2096 * sizeof(char));
  *mem_dst = 'A';
  *(mem_dst + 1) = 'B';
  *(mem_dst + 2) = 'C';
  *(mem_dst + 3) = 0;

  task_print(pantalla, message, 1, 5, C_FG_CYAN);
  task_print_hex(pantalla, (uint32_t)mem_dst, 1, 6, C_FG_CYAN);
  task_print(pantalla, mem_dst, 1, 7, C_FG_CYAN);

  syscall_draw(pantalla);

  freeloco(message);
  freeloco(mem_dst);
}
