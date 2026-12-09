/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================
*/

#include "tasks.h"
#include "bitmap.h"
#include "colors.h"
#include "defines.h"
#include "fs/ramfs.h"
#include "kassert.h"
#include "keyboard.h"
#include "ktasks/ktask_test.h"
#include "mmu.h"
#include "sched.h"
#include "screen.h"
#include "shared.h"
#include "stdio.h"
#include "string.h"
#include "task_defines.h"
#include "terminal.h"
#include "tss.h"
#include "types.h"

void tasks_screen_draw();

size_t tasks_get_free_gdt_id() {
  size_t gdt_id;
  // Find available gdt entry id.
  for (gdt_id = GDT_TSS_START; gdt_id < GDT_COUNT; gdt_id++) {
    if (gdt[gdt_id].p == 0) {
      break;
    }
  }
  kassert(gdt_id < GDT_COUNT, "No hay entradas disponibles en la GDT");

  return gdt_id;
}

size_t tasks_get_free_task_id() {
  task_block_t *tb = task_blocks;
  // Find available task entry id.
  size_t i = 0;
  while (i < MAX_TASKS && tb->state != TASK_SLOT_FREE) {
    i++;
    tb += 1;
  }

  return i;
}

void task_init_fds(size_t task_id) {
  task_block_t *tb = &task_blocks[task_id];

  // Set all open fds to -1
  memset(tb->open_fds, -1, TASKS_MAX_OPEN_FILES);
  // Reserve memory for each file's path.
  char *task_path = mmu_kmalloc(VFS_PATH_LENGTH);

  // Add standard input
  sprintf(task_path, "/dev/tasks/task%zu/stdin", task_id);
  int fd_stdin = vfs_open(task_path, O_RDWR | O_APPEND);
  tb->open_fds[STDIN_FILENO] = fd_stdin;

  // Clean path so we don't have any garbage in it
  memset(task_path, '\0', VFS_PATH_LENGTH);

  // Standard output
  sprintf(task_path, "/dev/tasks/task%zu/stdout", task_id);
  int fd_stdout = vfs_open(task_path, O_RDWR | O_APPEND);
  tb->open_fds[STDOUT_FILENO] = fd_stdout;

  mmu_kpffree((vaddr_t)task_path);
}

size_t create_kernel_task(paddr_t addr) {
  size_t gdt_id = tasks_get_free_gdt_id();
  size_t task_id = tasks_get_free_task_id();
  task_block_t *tb = task_blocks + task_id;

  // A kernel task is the kernel itself. We don't need to map it, nor create a
  // new page directory.

  tss_tasks[task_id] = tss_create_kernel_task(addr);
  gdt[gdt_id] = tss_gdt_entry_for_task(&tss_tasks[task_id]);

  // Task block
  tb->id = task_id;
  tb->selector = gdt_id << 3;
  tb->cr3 = KERNEL_PAGE_DIR;
  tb->type = TASK_KERNEL;
  tb->state = TASK_PAUSED;
  tb->entry = (vaddr_t)addr;
  tb->vspace_bitmap = NULL; // Not used by kernel
  tb->used_pages = 0;       // TODO: See how many we use at task creation.

  task_init_fds(task_id);

  return task_id;
}

size_t create_user_task(vaddr_t entry) {
  size_t gdt_id = tasks_get_free_gdt_id();
  size_t task_id = tasks_get_free_task_id();
  task_block_t *tb = task_blocks + task_id;

  uint32_t cr3 = mmu_init_task_dir();
  mmu_map_kernel(cr3);
  paddr_t vspace_bitmap = (paddr_t)mmu_kpfalloc(1);
  mmu_map_vspace_bitmap(cr3, (paddr_t)vspace_bitmap);
  paddr_t user_stack = (paddr_t)mmu_kpfalloc(1);
  mmu_map_user_stack(cr3, user_stack);

  tss_tasks[task_id] = tss_create_user_task(cr3, entry);
  gdt[gdt_id] = tss_gdt_entry_for_task(&tss_tasks[task_id]);

  // Task block
  tb->id = task_id;
  tb->selector = gdt_id << 3;
  tb->cr3 = cr3;
  tb->type = TASK_USER;
  tb->state = TASK_PAUSED;
  tb->entry = entry;
  tb->vspace_bitmap = (byte *)vspace_bitmap;
  tb->used_pages = 2; // TODO:Check how much memory we use at task creation.

  task_init_fds(task_id);

  return task_id;
}

size_t end_task(task_id_t task_id) {
  size_t gdt_id;
  task_block_t *tb = &task_blocks[task_id];
  size_t ret_code = 0;

  if (tb->type == TASK_KERNEL) {
    ret_code = end_ktask(task_id);
  }

  if (tb->type == TASK_USER) {
    ret_code = end_utask(task_id);
  }

  // Wait a sec... But WHO are we returning it to?!?
  return ret_code;
}

size_t end_ktask(task_id_t task_id) {
  size_t gdt_id;
  task_block_t *tb = &task_blocks[task_id];

  // TODO: Free used kernel memory (stdin, stdout).

  // Unset this task's gdt entry 'Present' bit.
  gdt_id = tb->selector >> 3;
  gdt[gdt_id].p = 0;

  // Unschedule task
  tb->state = TASK_SLOT_FREE;

  // wait a sec..
  return 0;
}

size_t end_utask(task_id_t task_id) {
  size_t gdt_id;
  task_block_t *tb = &task_blocks[task_id];

  // --- Free all used memory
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

  // TODO: Free used kernel memory (stdin, stdout).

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
  // Creamos las tareas
  size_t task_id = 0;
  // task_id = create_kernel_task((paddr_t)&ktask_elf_test);
  // sched_enable_task(task_id);
  task_id = create_kernel_task((paddr_t)&ktask_file_test);
  sched_enable_task(task_id);
  task_id = create_kernel_task((paddr_t)&ktask_launch_shell);
  sched_enable_task(task_id);
  // select_task(task_id);
}

uint32_t get_task_cr3(size_t task_id) { return tss_tasks[task_id].cr3; }

void select_task(size_t task_id) {
  terminal_clear();
  selected_task = task_id;
}

int task_get_vfs_fd(size_t task_id, int task_fd) {
  int vfs_fd = -1;
  task_block_t *tb = &task_blocks[task_id];
  vfs_fd = tb->open_fds[task_fd];
  return vfs_fd;
}

int task_add_open_fd(size_t task_id, int vfs_fd) {
  int task_fd = -1;
  task_block_t *tb = &task_blocks[task_id];
  int *open_fds = tb->open_fds;

  for (size_t i = 0; i < TASKS_MAX_OPEN_FILES; i++) {
    int fd = tb->open_fds[i];
    if (fd == -1) {
      tb->open_fds[i] = vfs_fd;
      task_fd = i;
    }
  }

  kassert(task_fd != -1, "The task exceeded TASKS_MAX_OPEN_FILES");

  return task_fd;
}

void task_remove_open_fd(size_t task_id, int task_fd) {
  task_block_t *tb = &task_blocks[task_id];
  tb->open_fds[task_fd] = -1;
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

void jump_to_idle_task() {
  __asm__ volatile("ljmp %0,%1"
                   :
                   : "i"(IDLE_TASK_SEL), "i"(0x0)
                   : "memory", "cc");
  // jmp selector:0x0
}

// Asume table has enough space.
// FIXME: Old and ugly.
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

void tasks_update(void) {
  task_block_t *sel_tb = &task_blocks[selected_task];
  // Gather input
  char input = '\0';
  int read_bytes = keyboard_read(0, &input, 1);

  // Pass input
  vfs_write(sel_tb->open_fds[STDIN_FILENO], &input, read_bytes);

  // Update screen
  tasks_screen_update();
}

/**
 * Actualiza la "interfaz" del sistema.
 */
void tasks_screen_update(void) {
  // Read standard output from the selected task
  task_block_t *sel_tb = &task_blocks[selected_task];

  if (sel_tb->state != TASK_SLOT_FREE) {
    int stdout_fd = sel_tb->open_fds[STDOUT_FILENO];
    char data[32] = {'\0'};
    int bytes_read = vfs_read(stdout_fd, data, 32);
    terminal_write(data, bytes_read);
  }

  // Clock
  uint32_t ticks = ENVIRONMENT->tick_count;
  print("Ticks:", 0, VIDEO_FILS - 1, C_FG_WHITE | C_BG_RED);
  print_dec(ticks, 10, 8, VIDEO_FILS - 1, C_FG_WHITE | C_BG_RED);

  // Selected task
  print("Selected task: ", 20, VIDEO_FILS - 1, C_FG_WHITE | C_BG_RED);
  print_dec(selected_task, 2, 35, VIDEO_FILS - 1, C_FG_WHITE | C_BG_RED);

  switch (sel_tb->state) {
  case TASK_SLOT_FREE: /* Tarea 1A */
    print("TASK_SLOT_FREE", 20, 0, C_FG_WHITE | C_BG_BLACK);
    break;
  case TASK_RUNNABLE: /* Tarea 1B */
    print("TASK_RUNNABLE", 20, 0, C_FG_WHITE | C_BG_GREEN);
    break;
  case TASK_PAUSED: /* Tarea 2A */
    print("TASK_PAUSED", 20, 0, C_FG_WHITE | C_BG_RED);
    break;
  default:
    print("update tasks' state list pls", 20, 0, C_FG_WHITE | C_BG_RED);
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

  // Update shared structure: keyboard state (Old AyOC2's method.)
  // I keep it since it is also useful for real-time things like PONG.
  // Instead of reading input from the file interface, PONG checks the shared
  // state each frame...
  keyboard_state[scancode & 0x7F] = (scancode & 0x80) == 0;

  // If user presses 'Tab' select next task
  if (kb_get_kscancode(scancode) == KEY_TAB) {
    selected_task = (selected_task + 1) % MAX_TASKS;
    sel_tb = &task_blocks[selected_task];
    terminal_clear();

    // FIXME: Probably impacting performance when the stdout grows too much.
    // We just need to read enough to fill the screen with the last output.
    // But right now we read the WHOOOLE thing.
    vfs_lseek(sel_tb->open_fds[STDOUT_FILENO], 0, SEEK_SET);
    return;
  }

  // Keyboard update internal buffer
  kb_process_scancode(scancode);
}

/**
 * Actualiza las estructuras compartidas a las tareas al ocurrir un tick del
 * reloj.
 */
void tasks_tick(void) {
  ENVIRONMENT->tick_count++;
  ENVIRONMENT->task_id = current_task;
}

int tasks_get_current_task() { return current_task; }
