/* ** por compatibilidad se omiten tildes **
==============================================================================
TALLER System Programming - Arquitectura y Organizacion de Computadoras - FCEN
==============================================================================

  Definiciones globales del sistema.
*/

#ifndef __DEFINES_H__
#define __DEFINES_H__

#define GDT_IDX_CODE_0 1
#define GDT_IDX_DATA_0 3
#define GDT_IDX_INITIAL_TASK 11
#define INITIAL_TASK_SEL (GDT_IDX_INITIAL_TASK << 3)
#define GDT_IDX_IDLE_TASK 12
#define IDLE_TASK_SEL (GDT_IDX_IDLE_TASK << 3)

#define CS_RING_0_SEL (GDT_IDX_CODE_0 << 3)
#define DS_RING_0_SEL (GDT_IDX_DATA_0 << 3)

// The physical address of the kernel stack
#define STACK_START 0x25000
// The size of the kernel stack (4KB).
#define STACK_SIZE 0x1000

/* Misc */
/* -------------------------------------------------------------------------- */
// Y Filas
#define SIZE_N 25
#define ROWS SIZE_N

// X Columnas
#define SIZE_M 80
#define COLS SIZE_M

/* Indices en la gdt */
/* -------------------------------------------------------------------------- */
#define GDT_COUNT 35

#define GDT_IDX_NULL_DESC 0
#define GDT_IDX_CODE_0 1
#define GDT_IDX_CODE_3 2
#define GDT_IDX_DATA_0 3
#define GDT_IDX_DATA_3 4
#define GDT_IDX_VIDEO 5

/* Offsets en la gdt */
/* -------------------------------------------------------------------------- */
#define GDT_OFF_NULL_DESC (GDT_IDX_NULL_DESC << 3)
#define GDT_OFF_VIDEO (GDT_IDX_VIDEO << 3)

/* COMPLETAR - Valores para los selectores de segmento de la GDT
 * Definirlos a partir de los índices de la GDT, definidos más arriba
 * Hint: usar operadores "<<" y "|" (shift y or) */

#define GDT_CODE_0_SEL (GDT_IDX_CODE_0 << 3)
#define GDT_DATA_0_SEL (GDT_IDX_DATA_0 << 3)
#define GDT_CODE_3_SEL (GDT_IDX_CODE_3 << 3) | 3
#define GDT_DATA_3_SEL (GDT_IDX_DATA_3 << 3) | 3

#define MASK_SEL_PRIVILEGES 0x3

// Macros para trabajar con segmentos de la GDT.

// SEGM_LIMIT_4KIB es el limite de segmento visto como bloques de 4KIB
// principio del ultimo bloque direccionable.
#define GDT_LIMIT_4KIB(X) (((X) / 4096) - 1)
#define GDT_LIMIT_BYTES(X) ((X) - 1)

#define GDT_LIMIT_LOW(limit) (uint16_t)(((uint32_t)(limit)) & 0x0000FFFF)
#define GDT_LIMIT_HIGH(limit) (uint8_t)((((uint32_t)(limit)) >> 16) & 0x0F)

#define GDT_BASE_LOW(base) (uint16_t)(((uint32_t)(base)) & 0x0000FFFF)
#define GDT_BASE_MID(base) (uint8_t)((((uint32_t)(base)) >> 16) & 0xFF)
#define GDT_BASE_HIGH(base) (uint8_t)((((uint32_t)(base)) >> 24) & 0xFF)

/* COMPLETAR - Valores de atributos */
#define DESC_CODE_DATA (uint8_t)(0x01)
#define DESC_SYSTEM (uint8_t)(0x00)
#define DESC_TYPE_EXECUTE_READ (uint8_t)(0xA)
#define DESC_TYPE_READ_WRITE (uint8_t)(0x02)

/* COMPLETAR - Tamaños de segmentos */
#define FLAT_SEGM_SIZE (817 * 1024 * 1024)
#define VIDEO_SEGM_SIZE COLS * ROWS * 2

/* Direcciones de memoria */
/* -------------------------------------------------------------------------- */

// direccion fisica de comienzo del bootsector (copiado)
#define BOOTSECTOR 0x00001000
// direccion fisica de comienzo del kernel
#define KERNEL 0x00001200
// direccion fisica del buffer de video
#define VIDEO 0x000B8000
// direccion fisica de la pagina de memoria compartida
#define SHARED 0x00023000

/* MMU */
/* -------------------------------------------------------------------------- */
/* Definan:
VIRT_PAGE_OFFSET(X) devuelve el offset dentro de la página, donde X es una
        dirección virtual
VIRT_PAGE_TABLE(X) devuelve la page table entry correspondiente, donde X
        es una dirección virtual
VIRT_PAGE_DIR(X) devuelve el page directory entry, donde X es una dirección
        virtual
CR3_TO_PAGE_DIR(X) devuelve el page directory, donde X es el contenido del
        registro CR3
MMU_ENTRY_PADDR(X) devuelve la dirección física de la base de un page frame o
        de un page table, donde X es el campo de 20 bits en una PTE o PDE
*/

#define VIRT_PAGE_OFFSET(X) (X & 0xFFF)
#define VIRT_PAGE_TABLE(X) ((X >> 12) & 0x3FF)
#define VIRT_PAGE_DIR(X) ((X >> 22) & 0x3FF)
#define CR3_TO_PAGE_DIR(X) (X & 0xFFFFF000)
#define MMU_ENTRY_PADDR(X) (X << 12)

#define MMU_P (1 << 0)
#define MMU_W (1 << 1)
#define MMU_U (1 << 2)

#define PAGE_SIZE 4096

// Direcciones fisicas para páginas libres
#define KERNEL_FREE_PAGES_START (0x100000)
#define USER_FREE_PAGES_START (0x4000000)

// direccion virtual del codigo
#define TASK_CODE_VIRTUAL 0x08000000
#define TASK_CODE_PAGES 2
#define TASK_STACK_BASE 0x08003000
#define TASK_SHARED_PAGE 0x08003000
#define TASK_DATA_PAGES_START USER_FREE_PAGES_START

// direccion virtual de memoria compartida on demand
#define ON_DEMAND_MEM_START_VIRTUAL 0x07000000
#define ON_DEMAND_MEM_END_VIRTUAL 0x07000FFF
#define ON_DEMAND_MEM_START_PHYSICAL 0x11000000

/* Direcciones fisicas de directorios y tablas de paginas del KERNEL */
#define KERNEL_PAGE_DIR (0x00025000)
#define KERNEL_PAGE_TABLE_0 (0x00026000)
#define KERNEL_STACK (0x00025000)

/* Direccion fisica para TASK BLOCKS */
#define TASK_BLOCKS_PAGE (0x00027000)

// Direccion fisica para bitmaps de páginas
#define KERNEL_PAGE_BITMAP (0x00028000)
#define USER_PAGE_BITMAP (0x00029000)

// Direccion virtual para bitmap de tareas
#define TASK_BITMAP_VADDR (TASK_DATA_PAGES_START)

/* Task switching defines */
/* -------------------------------------------------------------------------- */
#define DESC_TYPE_32BIT_TSS (0x9)

#endif //  __DEFINES_H__
