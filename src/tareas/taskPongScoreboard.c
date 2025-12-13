#include "syscall.h"
#include "task_lib.h"

#define WIDTH TASK_VIEWPORT_WIDTH
#define HEIGHT TASK_VIEWPORT_HEIGHT

#define SHARED_SCORE_BASE_VADDR (PAGE_ON_DEMAND_BASE_VADDR + 0xF00)
#define CANT_PONGS 3

void task(void) {
  screen pantalla;
  // ¿Una tarea debe terminar en nuestro sistema?
  uint32_t *score = (uint32_t *)SHARED_SCORE_BASE_VADDR;
  while (true) {
    for (uint32_t task_id = 0; task_id < CANT_PONGS; task_id++) {
      uint32_t *p1_score = score + (task_id * 2);
      uint32_t *p2_score = p1_score + 1;
      task_print(pantalla, "Pong", 1, task_id + 5, C_FG_CYAN);
      task_print_dec(pantalla, *p1_score, 1, 6, task_id + 5, C_FG_CYAN);
      task_print_dec(pantalla, *p2_score, 1, 8, task_id + 5, C_FG_CYAN);
    }
    // Completar:
    // - Pueden definir funciones auxiliares para imprimir en pantalla
    // - Pueden usar `task_print`, `task_print_dec`, etc.
    syscall_draw(pantalla);
  }
}
