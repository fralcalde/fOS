#include "task_lib.h"

void task(void) {
  task_block_t *tbs = (task_block_t *)malloco(MAX_TASKS * sizeof(task_block_t));
  screen pantalla;

  while (true) {
    task_sleep(1000);
    topo(tbs);

    for (uint32_t i = 0; i < MAX_TASKS; i++) {
      task_print(pantalla, "Tarea ", 1, i, C_FG_WHITE);
      task_print_dec(pantalla, i, 1, 8, i, C_FG_WHITE);
      task_print_dec(pantalla, (tbs + i)->id, 2, 10, i, C_FG_WHITE);
      task_print_dec(pantalla, (tbs + i)->used_pages, 3, 15, i, C_FG_WHITE);
    }

    syscall_draw(pantalla);
  }
}
