/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================
*/

#include "tasks.h"
#include "bitmap.h"
#include "colors.h"
#include "defines.h"
#include "kassert.h"
#include "keyboard.h"
#include "mmu.h"
#include "sched.h"
#include "screen.h"
#include "shared.h"
#include "task_defines.h"
#include "tasks/ktask_test.h"
#include "tss.h"
#include "types.h"

void tasks_screen_draw();

size_t create_kernel_task(paddr_t addr) {
  size_t gdt_id;
  size_t task_id;
  task_block_t *tb = task_blocks;

  for (gdt_id = GDT_TSS_START; gdt_id < GDT_COUNT; gdt_id++) {
    if (gdt[gdt_id].p == 0) {
      break;
    }
  }
  kassert(gdt_id < GDT_COUNT, "No hay entradas disponibles en la GDT");

  size_t i = 0;
  while (i < MAX_TASKS && tb->state != TASK_SLOT_FREE) {
    i++;
    tb += 1;
  }

  task_id = i;

  tss_tasks[task_id] = tss_create_kernel_task(addr);
  gdt[gdt_id] = tss_gdt_entry_for_task(&tss_tasks[task_id]);

  // Task block
  tb->id = task_id;
  tb->selector = gdt_id << 3;
  tb->cr3 = tss_tasks[task_id].cr3;
  tb->state = TASK_PAUSED;
  tb->vspace_bitmap = (byte *)TASK_BITMAP_VADDR;
  tb->used_pages = 2;
  tb->stdin = '\0';

  selected_task = task_id;
  return task_id;
}

/**
 * Crea una tarea en base a su tipo e indice número de tarea en la GDT
 */
size_t create_task(paddr_t addr) {
  size_t gdt_id;
  size_t task_id;
  task_block_t *tb = task_blocks;

  for (gdt_id = GDT_TSS_START; gdt_id < GDT_COUNT; gdt_id++) {
    if (gdt[gdt_id].p == 0) {
      break;
    }
  }
  kassert(gdt_id < GDT_COUNT, "No hay entradas disponibles en la GDT");

  size_t i = 0;
  while (i < MAX_TASKS && tb->state != TASK_SLOT_FREE) {
    i++;
    tb += 1;
  }

  task_id = i;

  tss_tasks[task_id] = tss_create_user_task(addr);
  gdt[gdt_id] = tss_gdt_entry_for_task(&tss_tasks[task_id]);

  // Task block
  tb->id = task_id;
  tb->selector = gdt_id << 3;
  tb->cr3 = tss_tasks[task_id].cr3;
  tb->state = TASK_PAUSED;
  tb->vspace_bitmap = (byte *)TASK_BITMAP_VADDR;
  tb->used_pages = 2;
  tb->stdin = '\0';

  selected_task = task_id;
  return task_id;
}

size_t end_task(task_id_t task_id) {
  size_t gdt_id;
  task_block_t *tb = &task_blocks[task_id];

  // Free all used memory
  // mmu_free_all(tb->vspace_bitmap);
  byte *bmp = tb->vspace_bitmap;
  // The first page is the vspace bitmap, if we unmap it, then we can't read
  // from it anymore...
  // So we start at the second page:
  size_t start = 1;
  size_t vbitpos = bitmap_search(bmp, true, start, PAGE_SIZE);
  while (vbitpos != BITMAP_BIT_NOT_FOUND) {
    vaddr_t virt = vbitpos * PAGE_SIZE + TASK_DATA_PAGES_START;
    mmu_pffree(current_task, virt);
    vbitpos = bitmap_search(bmp, true, vbitpos, PAGE_SIZE);
  }

  // We still need to free the page used for the vspace bitmap:
  mmu_pffree(current_task, (vaddr_t)tb->vspace_bitmap);
  // --- Freed all used memory

  // Unset this task's gdt entry 'Present' bit.
  gdt_id = tb->selector >> 3;
  gdt[gdt_id].p = 0;

  // Unschedule task
  tb->state = TASK_SLOT_FREE;

  // wait a sec..
  return 0;
}

/**
 * Inicializa el sistema de manejo de tareas
 */
void tasks_init(void) {
  size_t task_id;
  // Dibujamos la interfaz principal
  // tasks_screen_draw();

  // Creamos las tareas
  task_id = create_kernel_task((paddr_t)&ktask_test);
  sched_enable_task(task_id);
  // task_id = create_task(task_ash_code_start);
  // sched_enable_task(task_id);
  // task_id = create_task(TASK_A_CODE_START);
  // sched_enable_task(task_id);
  // task_id = create_task(TASK_B_CODE_START);
  // sched_enable_task(task_id);
  // task_id = create_task(TASK_ASH_CODE_START);
  // sched_enable_task(task_id);
}

// Load into task register the initial task
void load_initial_task() {
  __asm__ volatile("mov %0, %%ax\n"
                   "ltr %%ax"
                   :
                   : "i"(INITIAL_TASK_SEL)
                   : "memory", "cc");
  // mov ax, INITIAL_TASK_SEL
  // ltr ax
}

void jump_to_task(uint16_t selector) {
  __asm__ volatile("ljmp %0,%1"
                   :
                   : "i"(IDLE_TASK_SEL), "i"(0x0)
                   : "memory", "cc");
  // jmp selector:0x0
}

// Asume table has enough space.
void syscall_topo(task_block_t *table) {
  task_block_t *tb = task_blocks;
  for (size_t i = 0; i < MAX_TASKS; i++) {
    *(table + i) = *(tb + i);
  }
}

/**
 * Dibuja la pantalla de la tarea actual en su rectángulo correspondiente.
 */
void tasks_syscall_draw(ca *viewport) {
  // If the current task is not the selected task, ignore the draw request
  if (current_task != selected_task) {
    return;
  }
  // La tarea nos dió un puntero para mostrar en su ventanita, antes de hacer
  // algo estaría bueno chequear que ese puntero es efectivamente de la tarea
  uintptr_t viewport_addr = (uintptr_t)viewport;
  // Si el viewport termina después de la memoria de la tarea ignoramos la
  // syscall NOTA: `sizeof(*viewport)` nos da el tamaño del array :)
  if (TASK_SHARED_PAGE <= viewport_addr + sizeof(*viewport))
    return;
  size_t task_id = current_task;
  kassert(task_id <= MAX_TASKS, "task_id fuera del rango valido!");

  // Copiamos el viewport al lugar destino
  ca(*p)[VIDEO_COLS] = (ca(*)[VIDEO_COLS])VIDEO;
  for (uint32_t y = 0; y < TASK_VIEWPORT_HEIGHT; y++) {
    for (uint32_t x = 0; x < TASK_VIEWPORT_WIDTH; x++) {
      p[y + 1][x] = *(viewport + y * TASK_VIEWPORT_WIDTH + x);
    }
  }
}

/**
 * Actualiza la "interfaz" del sistema.
 */
void tasks_screen_update(void) {
  // Clock
  uint32_t ticks = ENVIRONMENT->tick_count;
  print("Ticks:", 0, 49, C_FG_WHITE | C_BG_RED);
  print_dec(ticks, 10, 8, 49, C_FG_WHITE | C_BG_RED);

  print("Selected task: ", 20, 49, C_FG_WHITE | C_BG_RED);
  print_dec(selected_task, 2, 35, 49, C_FG_WHITE | C_BG_RED);

  switch (task_blocks[selected_task].state) {
  case TASK_SLOT_FREE: /* Tarea 1A */
    print("TASK_SLOT_FREE", 20, 0, C_FG_WHITE | C_BG_BLACK);
    break;
  case TASK_RUNNABLE: /* Tarea 1B */
    print("TASK_RUNNABLE", 20, 0, C_FG_WHITE | C_BG_GREEN);
    break;
  case TASK_PAUSED: /* Tarea 2A */
    print("TASK_PAUSED", 20, 0, C_FG_WHITE | C_BG_RED);
    break;
  case TASK_WAIT_STDIN:
    print("TASK_WAIT_STDIN", 20, 0, C_FG_WHITE | C_BG_RED);
  }
}

/**
 * Dibuja los marcos y títulos iniciales de la "interfaz" del sistema.
 */
void tasks_screen_draw(void) {
  screen_draw_box(0, 0, TASK_VIEWPORT_HEIGHT, TASK_VIEWPORT_WIDTH, ' ',
                  C_BG_BLACK);
  tasks_screen_update();
}

/**
 * Updates shared structures when keyboard interrupts happen.
 * Updates the selected task if the pressed key is <Tab>.
 */
void tasks_input_process(uint8_t scancode) {
  uint8_t *keyboard_state = (uint8_t *)&ENVIRONMENT->keyboard;
  task_block_t *sel_tb = &task_blocks[selected_task];
  keyboard_state[scancode & 0x7F] = (scancode & 0x80) == 0;

  // If user presses 'Tab' select next task
  if (scancode == 0x0f) {
    selected_task = (selected_task + 1) % MAX_TASKS;
    return;
  }

  // Send key press to selected task if it is waiting for it and unpause it.
  if (sel_tb->state == TASK_WAIT_STDIN) {
    // sel_tb->stdin = kbgetc(scancode);
    sel_tb->state = TASK_RUNNABLE;
  }
}

void syscall_waitchar() {
  task_block_t *current_tb = &task_blocks[current_task];
  current_tb->state = TASK_WAIT_STDIN;
}

char syscall_getchar() { return kb_read_buffer(); }

/**
 * Actualiza las estructuras compartidas a las tareas al ocurrir un tick del
 * reloj.
 */
void tasks_tick(void) {
  ENVIRONMENT->tick_count++;
  ENVIRONMENT->task_id = current_task;
}
