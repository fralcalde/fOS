/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Declaracion de las rutinas asociadas a las tareas
*/

#ifndef __TASK_H__
#define __TASK_H__
#define unused __attribute__((unused))

#include "bitmap.h"
#include "defines.h"
#include "gdt.h"
#include "screen.h"
#include "stdio.h"
#include "task_defines.h"
#include "tss.h"
#include "types.h"

typedef size_t task_id_t;

typedef struct task_block_t {
  task_id_t id;        // task_id.
  int16_t selector;    // Task gdt selector
  uint32_t cr3;        // Task page directory address
  task_state_t state;  // Should the scheduler run this task?
  byte *vspace_bitmap; // Page frame management bitmap
  size_t used_pages;   // Amount of used pages
  // int task_mountpoint; // This task's VFS mountpoint
  char *stdin;  // Standard input file descriptor (keyboard)
  char *stdout; // Standard output file descriptor
  int open_fds[TASKS_MAX_OPEN_FILES];
} task_block_t;

static task_block_t *task_blocks = (task_block_t *)TASK_BLOCKS_PAGE;

// We can select tasks to see their execution by pressing <Tab>.
static unused task_id_t selected_task = 0;

size_t create_task(paddr_t addr);
size_t end_task(task_id_t task_id);
void tasks_init(void);
void load_initial_task(void);
void jump_to_task(uint16_t selector);
void sycall_topo(task_block_t *);
void tasks_syscall_draw(ca *viewport);
void tasks_screen_update(void);
void tasks_screen_draw(void);
void tasks_input_process(uint8_t scancode);
void tasks_tick(void);
int tasks_get_current_task();

void syscall_waitchar();
char syscall_getchar();

#endif //  __TASK_H__
