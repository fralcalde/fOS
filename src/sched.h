/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Declaracion de funciones del scheduler.
*/

#ifndef __SCHED_H__
#define __SCHED_H__

#include "task_defines.h"
#include "tasks.h"
#include "types.h"

extern size_t current_task;

// STOPPED = 1, RUNNING = 0
extern size_t sched_status;

int8_t sched_add_task(uint16_t selector);
void sched_disable_task(size_t task_id);
void sched_enable_task(size_t task_id);

void sched_init();

uint16_t sched_next_task();
void sched_deschedule(size_t task_id);
#endif //  __SCHED_H__
