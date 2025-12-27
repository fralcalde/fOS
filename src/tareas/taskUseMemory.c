#include "syscall.h"
#include "task_lib.h"

// void task(void) {
//   screen pantalla;
//
//   while (true) {
//     task_sleep(5000);
//     int random_state = ENVIRONMENT->tick_count + ENVIRONMENT->task_id;
//     uint32_t pages = task_random(&random_state);
//     pages = pages % 5;
//
//     for (uint32_t i = 0; i < pages; i++) {
//       malloco(0);
//     }
//
//     task_print(pantalla, "Please gimme ", 1, 1, C_FG_WHITE);
//     task_print_dec(pantalla, pages, 1, 13, 1, C_FG_WHITE);
//
//     syscall_draw(pantalla);
//   }
// }

void task(void) {
  screen *pantalla = (screen *)mmap(
      0, TASK_VIEWPORT_WIDTH * TASK_VIEWPORT_HEIGHT * sizeof(screen),
      PROT_READ | PROT_WRITE, MAP_ANONYMOUS, 0, 0);
  char *s = (char *)mmap(0, 4 * sizeof(char), PROT_READ | PROT_WRITE,
                         MAP_ANONYMOUS, 0, 0);
  task_print(pantalla, "Hola, algo de texto en una página.", 1, 1,
             C_FG_WHITE | C_BG_BLACK);
  munmap(s, 1);

  while (true) {
    syscall_draw(pantalla);
  }
}
