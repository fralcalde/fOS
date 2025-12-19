/* ** por compatibilidad se omiten tildes **
================================================================================
 TRABAJO PRACTICO 3 - System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Definicion de funciones del manejador de memoria
*/
#define unused __attribute__((unused))

#include "mmu.h"
#include "bitmap.h"
#include "defines.h"
#include "i386.h"
#include "sched.h"
#include "tasks.h"

#include "kassert.h"
#include "types.h"

static pd_entry_t *kpd = (pd_entry_t *)KERNEL_PAGE_DIR;
static pt_entry_t *kpt = (pt_entry_t *)KERNEL_PAGE_TABLE_0;

static unused const uint32_t identity_mapping_end = 0x003FFFFF;
static unused const uint32_t user_memory_pool_end = 0x02FFFFFF;

static unused paddr_t next_free_kernel_page = KERNEL_FREE_PAGES_START;
static unused paddr_t next_free_user_page = USER_FREE_PAGES_START;

static paddr_t kpage_bitmap = KERNEL_PAGE_BITMAP;
static paddr_t upage_bitmap = USER_PAGE_BITMAP;

/**
 * kmemset asigna el valor c a un rango de memoria interpretado
 * como un rango de bytes de largo n que comienza en s
 * @param s es el puntero al comienzo del rango de memoria
 * @param c es el valor a asignar en cada byte de s[0..n-1]
 * @param n es el tamaño en bytes a asignar
 * @return devuelve el puntero al rango modificado (alias de s)
 */
static inline void *kmemset(void *s, int c, size_t n) {
  uint8_t *dst = (uint8_t *)s;
  for (size_t i = 0; i < n; i++) {
    dst[i] = c;
  }
  return dst;
}

/**
 * zero_page limpia el contenido de una página que comienza en addr
 * @param addr es la dirección del comienzo de la página a limpiar
 */
static inline void zero_page(paddr_t addr) {
  kmemset((void *)addr, 0x00, PAGE_SIZE);
}

void mmu_init() {
  paddr_t page_directory = mmu_init_kernel_dir();
  lcr3(page_directory);
  mmu_enable_paging();
  mmu_init_bitmaps();
}

void mmu_enable_paging() {
  uint32_t cr0 = rcr0();
  cr0 = cr0 | 0x80000001; // Set CR0.PG = 1; CR0.PE = 1
  lcr0(cr0);
}

/**
 * mmu_init_kernel_dir inicializa las estructuras de paginación vinculadas al
 * kernel y realiza el identity mapping
 * @return devuelve la dirección de memoria de la página donde se encuentra el
 * directorio de páginas usado por el kernel
 */
paddr_t mmu_init_kernel_dir(void) {
  // Limpiar memoria. Para evitar cosa rara.
  // Present = 0
  pd_entry_t clean_page = (pd_entry_t){
      .attrs = 0x2,
      .pt = 0x0,
  };
  for (uint32_t i = 0; i < 1024; i++) {
    kpd[i] = clean_page;
  }

  // Inicializamos una entrada para area de kernel.
  // 0x0 a 0x3FFFFF
  // Una entrada de page directory direcciona a 1024 page tables.
  // Cada page table direcciona a 4Kb de memoria.
  // Por lo tanto, una entrada de page directory direcciona,
  // los primeros 4Mb de memoria. (4Kb * 1024 = 4Mb).
  // attrs:
  // 	- Present: 1
  // 	- R/W: 1
  // 	- U/S: 0
  // 	- PWT: 0
  // 	- PCD: 0
  // 	- Accessed: 0
  // 	- resto ignorado.
  kpd[0].attrs = 0x3;
  kpd[0].pt = VIRT_PAGE_TABLE(KERNEL_PAGE_TABLE_0);

  // Inicializamos las page tables
  for (uint32_t i = 0; i < 1024; i++) {
    kpt[i].page = i; // * 0x1000);
    kpt[i].attrs = 0x3;
  }

  // Se debe invalidar el cache de traducción de direcciones
  tlbflush();

  return KERNEL_PAGE_DIR;
}

/**
 * mmu_init_task_dir inicializa las estructuras de paginación vinculadas a una
 * tarea cuyo código se encuentra en la dirección phy_start
 * @param phy_start es la dirección donde comienzan las dos páginas de código
 * de la tarea asociada a esta llamada
 * @return el contenido que se ha de cargar en un registro CR3 para la tarea
 * asociada a esta llamada
 */
paddr_t mmu_init_task_dir(paddr_t phy_start) {
  pd_entry_t *tpd = (pd_entry_t *)mmu_kpfalloc(1);

  // Must clean the page if we want to initialize the paging structures.
  zero_page((paddr_t)tpd);

  // Mapeamos el area de kernel para esta tarea.
  // Identity mapping. 0x0 -> 0x3FFFFF
  for (uint32_t i = 0; i < 1024; i++) {
    mmu_map_page((uint32_t)tpd, i * PAGE_SIZE, i * PAGE_SIZE, MMU_P);
  }

  // Mapeo e inicializo el virtual space bitmap
  paddr_t vspace_bm = (paddr_t)mmu_kpfalloc(1);
  mmu_map_page((uint32_t)tpd, TASK_BITMAP_VADDR, vspace_bm, MMU_P | MMU_W);
  mmu_init_task_bitmap((byte *)vspace_bm);

  // Código de tarea en phy_start <-> Código en memoria virtual
  for (uint32_t i = 0; i < TASK_CODE_PAGES; i++) {
    mmu_map_page((uint32_t)tpd, TASK_CODE_VIRTUAL + i * PAGE_SIZE,
                 phy_start + i * PAGE_SIZE, MMU_U | MMU_P);
  }

  // Stack de la tarea en area de usuario <-> stack en memoria virtual
  // Notar que el stack crece para arriba.
  paddr_t stack = mmu_upfalloc(1);
  mmu_map_page((uint32_t)tpd, TASK_STACK_BASE - PAGE_SIZE, stack,
               MMU_U | MMU_W | MMU_P);

  // Memoria compartida
  mmu_map_page((uint32_t)tpd, TASK_SHARED_PAGE, SHARED, MMU_U | MMU_P);

  return (paddr_t)tpd;
}

void mmu_init_bitmaps() {
  zero_page(KERNEL_PAGE_BITMAP);
  zero_page(USER_PAGE_BITMAP);
}

/**
 * Todas las tasks inicializan su virtual space bitmap
 * de la misma forma.
 */
void mmu_init_task_bitmap(byte *vspace_bitmap) {
  size_t task_bitmap_pos =
      (TASK_BITMAP_VADDR - USER_FREE_PAGES_START) / PAGE_SIZE;
  size_t code_start_pos =
      (TASK_CODE_VIRTUAL - USER_FREE_PAGES_START) / PAGE_SIZE;
  size_t stack_pos =
      (TASK_STACK_BASE - PAGE_SIZE - USER_FREE_PAGES_START) / PAGE_SIZE;
  size_t shared_pos = (TASK_SHARED_PAGE - USER_FREE_PAGES_START) / PAGE_SIZE;
  size_t on_demand_pos =
      (ON_DEMAND_MEM_START_VIRTUAL - USER_FREE_PAGES_START) / PAGE_SIZE;

  bitmap_set(vspace_bitmap, task_bitmap_pos);
  bitmap_set(vspace_bitmap, code_start_pos);
  bitmap_set(vspace_bitmap, code_start_pos + 1);
  bitmap_set(vspace_bitmap, stack_pos);
  bitmap_set(vspace_bitmap, shared_pos);
  bitmap_set(vspace_bitmap, on_demand_pos);
}

/**
 * mmu_map_page agrega las entradas necesarias a las estructuras de paginación
 * de modo de que la dirección virtual virt se traduzca en la dirección física
 * phy con los atributos definidos en attrs
 * @param cr3 el contenido que se ha de cargar en un registro CR3 al realizar la
 * traducción
 * @param virt la dirección virtual que se ha de traducir en phy
 * @param phy la dirección física que debe ser accedida (dirección de destino)
 * @param attrs los atributos a asignar en la entrada de la tabla de páginas
 */
void mmu_map_page(uint32_t cr3, vaddr_t virt, paddr_t phy, uint32_t attrs) {
  uint32_t pd_index = VIRT_PAGE_DIR(virt);
  uint32_t pt_index = VIRT_PAGE_TABLE(virt);
  uint32_t offset = VIRT_PAGE_OFFSET(virt);

  // Page directory inicializada en address cr3
  pd_entry_t *pd = (pd_entry_t *)CR3_TO_PAGE_DIR(cr3);
  pd_entry_t pde = pd[pd_index];

  if ((pde.attrs & MMU_P) == 0x0) {
    // Page directory entry NOT PRESENT
    // Debemos definir la page directory entry.

    pde.pt = (mmu_kpfalloc(1) >> 12);
    pde.attrs = attrs;
    pd[pd_index] = pde;

    // Y limpiamos posible basura para poder definir
    // la page table
    zero_page(pde.pt);
  }

  // Si se pidió una página con permisos Nivel 3
  // Debo incrementar el nivel del Page Directory Entry
  pde.attrs = pde.attrs | attrs;
  pd[pd_index] = pde;

  pt_entry_t *pt = (pt_entry_t *)(MMU_ENTRY_PADDR(pde.pt));
  pt_entry_t pte = pt[pt_index];

  pte.page = (phy >> 12);
  pte.attrs = attrs;
  pt[pt_index] = pte;

  // No olvidar limpiar la translation-lookup cache
  tlbflush();
}

/**
 * mmu_unmap_page elimina la entrada vinculada a la dirección virt en la tabla
 * de páginas correspondiente
 * @param virt la dirección virtual que se ha de desvincular
 * @return la dirección física de la página desvinculada
 */
// Asumo que está presenta ya que debe devolver una paddr_t.
// Si hubiera que considerar las no presentes, creo que sirve devolver la
// direccion 0x0
paddr_t mmu_unmap_page(uint32_t cr3, vaddr_t virt) {
  uint32_t pd_index = VIRT_PAGE_DIR(virt);
  uint32_t pt_index = VIRT_PAGE_TABLE(virt);

  pd_entry_t *pd = (pd_entry_t *)CR3_TO_PAGE_DIR(cr3);
  pd_entry_t pde = pd[pd_index];

  pt_entry_t *pt = (pt_entry_t *)MMU_ENTRY_PADDR(pde.pt);
  pt_entry_t pte = pt[pt_index];

  // Setear la page como no presente
  pte.attrs = pte.attrs & ~((uint32_t)1 << 0);
  pt[pt_index] = pte;

  tlbflush();

  return MMU_ENTRY_PADDR(pte.page);
}

#define DST_VIRT_PAGE 0xA00000
#define SRC_VIRT_PAGE 0xB00000

/**
 * copy_page copia el contenido de la página física localizada en la dirección
 * src_addr a la página física ubicada en dst_addr
 * @param dst_addr la dirección a cuya página queremos copiar el contenido
 * @param src_addr la dirección de la página cuyo contenido queremos copiar
 *
 * Esta función mapea ambas páginas a las direcciones SRC_VIRT_PAGE y
 * DST_VIRT_PAGE, respectivamente, realiza la copia y luego desmapea las
 * páginas. Usar la función rcr3 definida en i386.h para obtener el cr3 actual
 */
void copy_page(paddr_t dst_addr, paddr_t src_addr) {
  uint32_t cr3 = rcr3();
  mmu_map_page(cr3, DST_VIRT_PAGE, dst_addr, 0x3);
  mmu_map_page(cr3, SRC_VIRT_PAGE, src_addr, 0x3);

  for (uint32_t i = 0; i < PAGE_SIZE; i++) {
    uint8_t *byte_dst = (uint8_t *)(DST_VIRT_PAGE + i);
    uint8_t *byte_src = (uint8_t *)(SRC_VIRT_PAGE + i);
    *byte_dst = *byte_src;
  }

  mmu_unmap_page(cr3, SRC_VIRT_PAGE);
  mmu_unmap_page(cr3, DST_VIRT_PAGE);
}

uint32_t test() { return (uint32_t)mmu_init_task_dir(0x18000); }

// COMPLETAR: devuelve true si se atendió el page fault y puede continuar la
// ejecución y false si no se pudo atender
bool page_fault_handler(vaddr_t virt) {
  print("Atendiendo page fault...", 0, 0, C_FG_WHITE | C_BG_BLACK);
  // Chequeemos si el acceso fue dentro del area on-demand
  // En caso de que si, mapear la pagina
  bool se_pudo_atender = false;
  uint32_t cr3 = rcr3();

  if ((ON_DEMAND_MEM_START_VIRTUAL <= virt) &
      (virt < ON_DEMAND_MEM_END_VIRTUAL)) {
    mmu_map_page(cr3, ON_DEMAND_MEM_START_VIRTUAL, ON_DEMAND_MEM_START_PHYSICAL,
                 MMU_U | MMU_W | MMU_P);
    se_pudo_atender = true;
  }

  return se_pudo_atender;
}

/* mmu_kpfalloc Kernel page frame allocator. Selects a sequence of free page
 * frames from kernel area, and returns the virtual address of the first one.
 * @param pages. The amount of contiguous pages needed.
 * @return the physical addresss of the first page.
 */
paddr_t mmu_kpfalloc(size_t pages) {
  // Search for free contiguous pages on kernel space bitmap.
  size_t bitpos =
      bitmap_search_seq((byte *)kpage_bitmap, false, pages, PAGE_SIZE);

  // Set the bits for the selected pages
  for (uint32_t i = 0; i < pages; i++) {
    bitmap_set((byte *)kpage_bitmap, bitpos + i);
  }

  return (paddr_t)(bitpos * PAGE_SIZE + KERNEL_FREE_PAGES_START);
}

/* mmu_upfalloc User page frame allocator. Selects a sequence of free page
 * frames from user area, and returns the virtual address of the first one.
 * @param pages. The amount of contiguous pages needed.
 * @return the physical addresss of the first page.
 */
paddr_t mmu_upfalloc(size_t pages) {
  // Search for free contiguous pages on user space bitmap.
  size_t bitpos =
      bitmap_search_seq((byte *)upage_bitmap, false, pages, PAGE_SIZE);

  // Set the bits for the selected pages
  for (uint32_t i = 0; i < pages; i++) {
    bitmap_set((byte *)upage_bitmap, bitpos + i);
  }

  return (paddr_t)(bitpos * PAGE_SIZE + USER_FREE_PAGES_START);
}

/* mmu_kpffree Kernel page frame free. Frees the page frame given by 'phy' in
 * the kernel area. Since it is kernel area the address is guaranteed to be
 * mapped to itself (Kernel area uses identity mapping).
 * @param paddr_t phy. The page frame to free.
 */
void mmu_kpffree(paddr_t phy) {
  kassert(phy % PAGE_SIZE == 0, "vaddr is not a page frame address.");

  size_t bitpos = (phy - KERNEL_FREE_PAGES_START) / PAGE_SIZE;
  bitmap_reset((byte *)kpage_bitmap, bitpos);
}

void mmu_upffree(paddr_t phy) {
  // We shouldn't be freeing pages this way...
  // If a user page was allocated it was also probably mapped to a task's
  // virtual address space.
  // Somekind design decision is wrong if we tried to use this.
  kassert(0 == 1, "Why are we trying to free a page with upffree?");
}

/**
 * mmu_pfalloc Page frame allocator. Selects a sequence of free page frames,
 * maps them, and returns the virtual address of the first one.
 * @param pages. The amount of contiguous pages needed.
 * @return the virtual address of the first page.
 */
void *mmu_pfalloc(task_id_t task_id, size_t pages) {
  task_block_t *tb = &task_blocks[task_id];
  size_t cr3 = tb->cr3;
  byte *task_bitmap = tb->vspace_bitmap;

  // Search for free contigous pages on virtual space bitmap.
  size_t vbitpos =
      bitmap_search_seq((byte *)task_bitmap, false, pages, PAGE_SIZE);

  // For each virtual space page, search for a physical page and map it.
  for (uint32_t i = 0; i < pages; i++) {
    bitmap_set((byte *)task_bitmap, vbitpos + i);

    // Search for free page on physical user space bitmap and set it.
    paddr_t paddr = (paddr_t)mmu_upfalloc(1);

    // Compute the virtual address for selected page.
    vaddr_t vaddr = (vbitpos + i) * PAGE_SIZE + TASK_DATA_PAGES_START;

    // Map the selected pages
    mmu_map_page(cr3, vaddr, paddr, MMU_P | MMU_W | MMU_U);
  }

  tb->used_pages += pages;
  return (void *)(vbitpos * PAGE_SIZE + TASK_DATA_PAGES_START);
}

/**
 * mmu_pffree Page frame free. Desmapea una página asignada por mmu_pfalloc.
 * Actualiza todas las estructuras de seguimiento de paginas.
 * Falla si la dirección virtual proporcionada no es multiplo de PAGE_SIZE.
 * @param la dirección virtual de la página a desalojar.
 */
void mmu_pffree(task_id_t task_id, vaddr_t virt) {
  kassert(virt % PAGE_SIZE == 0, "vaddr is not a page frame address.");
  task_block_t *tb = &task_blocks[current_task];
  uint32_t cr3 = tb->cr3;
  byte *task_bitmap = tb->vspace_bitmap;
  uint32_t pd_index = VIRT_PAGE_DIR(virt);
  uint32_t pt_index = VIRT_PAGE_TABLE(virt);

  pd_entry_t *pd = (pd_entry_t *)CR3_TO_PAGE_DIR(cr3);
  pd_entry_t pde = pd[pd_index];

  pt_entry_t *pt = (pt_entry_t *)MMU_ENTRY_PADDR(pde.pt);
  pt_entry_t pte = pt[pt_index];

  paddr_t phy = MMU_ENTRY_PADDR(pte.page);

  size_t bitpos = (phy - USER_FREE_PAGES_START) / PAGE_SIZE;
  size_t task_bitpos = (virt - USER_FREE_PAGES_START) / PAGE_SIZE;

  bitmap_reset((byte *)upage_bitmap, bitpos);
  bitmap_reset(task_bitmap, task_bitpos);
  mmu_unmap_page(cr3, virt);
  tb->used_pages -= 1;
}

// Syscall entries
void *mmu_malloco(size_t bytes) {
  size_t needed_pages = bytes / PAGE_SIZE + 1;
  return mmu_pfalloc(current_task, needed_pages);
}

void *mmu_kmalloc(size_t bytes) {
  size_t needed_pages = bytes / PAGE_SIZE + 1;
  return (void *)mmu_kpfalloc(needed_pages);
}

void mmu_free(vaddr_t vaddr) {
  mmu_pffree(current_task, vaddr);
  return;
}
