/* ** por compatibilidad se omiten tildes **
================================================================================
 TRABAJO PRACTICO 3 - System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Declaracion de funciones del manejador de memoria
*/

#ifndef __MMU_H__
#define __MMU_H__

#include "bitmap.h"
#include "mmu_defs.h"
#include "tasks.h"
#include "types.h"

typedef struct pd_entry_t {
  uint32_t attrs : 12;
  uint32_t pt : 20;
} __attribute__((packed)) pd_entry_t;

typedef struct pt_entry_t {
  uint32_t attrs : 12;
  uint32_t page : 20;
} __attribute__((packed)) pt_entry_t;

typedef struct page_bitmap_t {
  unsigned value : 1;
} __attribute__((packed)) page_bitmap_t;

// Inicialización de las estructuras de memoria
void mmu_init(void);
void mmu_enable_paging(void);
paddr_t mmu_init_kernel_dir(void);

// Funciones de inicialización de memoria de las tareas.
paddr_t mmu_init_task_dir();
void mmu_init_bitmaps();
void mmu_init_task_bitmap(byte *vspace_bitmap);

// Funciones de mapeo. Utilizadas por el kernel y las tareas.
void mmu_map_kernel(uint32_t cr3);
void mmu_map_vspace_bitmap(uint32_t cr3, paddr_t addr);
void mmu_map_user_stack(uint32_t cr3, paddr_t addr);
void mmu_map_page(uint32_t cr3, vaddr_t virt, paddr_t phy, uint32_t attrs);
paddr_t mmu_unmap_page(uint32_t cr3, vaddr_t virt);

bool page_fault_handler(vaddr_t virt);

// Page frame allocator
paddr_t mmu_kpfalloc(size_t pages);
paddr_t mmu_upfalloc(size_t pages);
void *mmu_pfalloc(task_id_t task_id, size_t pages);
void mmu_kpffree(vaddr_t virt);
void mmu_pffree(task_id_t task_id, vaddr_t virt);

// malloc / free
void *mmu_kmalloc(size_t bytes);
void mmu_free(vaddr_t virt);

#endif //  __MMU_H__
