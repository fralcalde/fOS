/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Definicion de funciones del scheduler
*/

#include "sched.h"
#include "kassert.h"
#include "tasks.h"
#include <stdint.h>

/**
 * Tarea actualmente en ejecución (excepto que esté pasuada, en cuyo caso se
 * corre la idle).
 */
size_t current_task = 0;

// We start the scheduler stopped
size_t sched_status = 1;

/**
 * Inicializa el scheduler
 */
void sched_init(void) { sched_status = 0; }

/**
 * Deshabilita una tarea en el scheduler
 *
 * @param task_id la tarea a deshabilitar
 */
void sched_disable_task(size_t task_id) {
  kassert(task_id >= 0 && task_id < MAX_TASKS,
          "sched_disable_task: Invalid task_id");
  task_block_t *tb = get_task_block(task_id);
  tb->state = TASK_PAUSED;
}

/**
 * Habilita un tarea en el scheduler
 *
 * @param task_id la tarea a habilitar
 */
void sched_enable_task(size_t task_id) {
  kassert(task_id >= 0 && task_id < MAX_TASKS,
          "sched_enable_task: Invalid task_id");
  task_block_t *tb = get_task_block(task_id);
  tb->state = TASK_RUNNABLE;
}

/**
 * Obtiene la siguiente tarea disponible con una política round-robin. Si no
 * hay tareas disponibles, se salta a la tarea Idle.
 *
 * @return uint16_t el selector de segmento de la tarea a saltar
 */
uint16_t sched_next_task(void) {
  // Pointer to the first task in the table.
  task_block_t *tb = get_task_block(0);
  if (sched_status != 0) {
    return (tb + current_task)->selector;
  }

  // Buscamos la próxima tarea viva (comenzando en la actual)
  size_t i;
  for (i = (current_task + 1); (i % MAX_TASKS) != current_task; i++) {
    // Si esta tarea está disponible la ejecutamos
    if ((tb + i % MAX_TASKS)->state == TASK_RUNNABLE) {
      break;
    }
  }

  // Ajustamos i para que esté entre 0 y MAX_TASKS-1
  i = i % MAX_TASKS;

  // Si la tarea que encontramos es ejecutable entonces vamos a correrla.
  if ((tb + i)->state == TASK_RUNNABLE) {
    current_task = i;
    return (tb + i)->selector;
  }

  // En el peor de los casos no hay ninguna tarea viva. Usemos la idle como
  // selector.
  return GDT_IDX_TASK_IDLE << 3;
}

void sched_deschedule(size_t task_id) {
  kassert(task_id >= 0 && task_id < MAX_TASKS,
          "sched_deschedule: Invalid task_id");
  task_block_t *tb = get_task_block(task_id);
  tb->state = TASK_SLOT_FREE;
}
