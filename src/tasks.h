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

#define TASK_KERNEL 0
#define TASK_USER 1

typedef size_t task_id_t;
typedef size_t task_type_t;

typedef struct task_block_t {
  task_id_t id;        // task_id.
  int16_t selector;    // Task gdt selector
  uint32_t cr3;        // Task page directory address
  task_type_t type;    // Task type (KERNEL | USER)
  task_state_t state;  // Should the scheduler run this task?
  vaddr_t entry;       // Code entry address
  byte *vspace_bitmap; // Page frame management bitmap
  size_t used_pages;   // Amount of used pages
  int open_fds[TASKS_MAX_OPEN_FILES];
} task_block_t;

// Physical address of the task block table
static task_block_t *task_blocks = (task_block_t *)TASK_BLOCKS_PAGE;

// We can select tasks to see their execution by pressing <Tab>.
static unused task_id_t selected_task = 0;

// Kernel initialization functions
void tasks_init(void);
void load_initial_task(void);
void jump_to_idle_task(void);

// Task creation and destruction
size_t tasks_get_free_gdt_id();
size_t tasks_get_free_task_id();
void task_init_fds(size_t task_id);
size_t create_kernel_task(paddr_t entrypoint);
size_t create_user_task(vaddr_t entrypoint);
size_t end_task(task_id_t task_id);
size_t end_ktask(task_id_t task_id);
size_t end_utask(task_id_t task_id);

// Tasks update loop
void tasks_update(void);
void tasks_gather_input(void);
void tasks_screen_update(void);

// TASK space file descriptors <- translation -> VFS space file descriptors
int task_get_vfs_fd(size_t task_id, int task_fd);
int task_add_open_fd(size_t task_id, int vfs_fd);
void task_remove_open_fd(size_t task_id, int task_fd);

// Keyboard interrupt handler
void tasks_input_process(uint8_t scancode);

uint32_t get_task_cr3(size_t task_id);
void select_task(size_t task_id);
void tasks_tick(void);
int tasks_get_current_task();

#endif //  __TASK_H__
