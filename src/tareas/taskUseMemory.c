#include "syscall.h"
#include "task_lib.h"

void task(void) {
  screen pantalla;

  while (true) {
    task_sleep(5000);
    int random_state = ENVIRONMENT->tick_count + ENVIRONMENT->task_id;
    uint32_t pages = task_random(&random_state);
    pages = pages % 5;

    for (uint32_t i = 0; i < pages; i++) {
      malloco(0);
    }

    task_print(pantalla, "Please gimme ", 1, 1, C_FG_WHITE);
    task_print_dec(pantalla, pages, 1, 13, 1, C_FG_WHITE);

    syscall_draw(pantalla);
  }
}
