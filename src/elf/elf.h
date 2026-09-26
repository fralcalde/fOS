#ifndef __ELF_H__
#define __ELF_H__

#include "../types.h"

// Reference:
// - https://gist.github.com/x0nu11byt3/bcb35c3de461e5fb66173071a2379779
// - https://github.com/dreamportdev/Osdev-Notes/tree/master/09_Loading_Elf
// - https://en.wikipedia.org/wiki/Executable_and_Linkable_Format

typedef uint8_t Elf32_Word;
typedef uint16_t Elf32_Half;
typedef uint32_t Elf32_Addr;
typedef uint32_t Elf32_Off;

// Executable header defines
#define EI_NIDENT (16)
#define ELF32_MAGIC                                                            \
  "\x7f"                                                                       \
  "ELF"

typedef struct {
  unsigned char e_ident[EI_NIDENT]; /* Magic number and other info */
  Elf32_Half e_type;                /* Object file type */
  Elf32_Half e_machine;             /* Architecture */
  Elf32_Word e_version;             /* Object file version */
  Elf32_Addr e_entry;               /* Entry point virtual address */
  Elf32_Off e_phoff;                /* Program header table file offset */
  Elf32_Off e_shoff;                /* Section header table file offset */
  Elf32_Addr e_flags;               /* Processor-specific flags */
  Elf32_Half e_ehsize;              /* ELF header size in bytes */
  Elf32_Half e_phentsize;           /* Program header table entry size */
  Elf32_Half e_phnum;               /* Program header table entry count */
  Elf32_Half e_shentsize;           /* Section header table entry size */
  Elf32_Half e_shnum;               /* Section header table entry count */
  Elf32_Half e_shstrndx;            /* Section header string table index */
} Elf32_Ehdr;                       // ELF header

// Program header defines
#define PT_NULL 0 /* Program header table entry unused */
#define PT_LOAD 1 /* Loadable program segment */

#define PF_X (1 << 0)          /* Segment is executable */
#define PF_W (1 << 1)          /* Segment is writable */
#define PF_R (1 << 2)          /* Segment is readable */
#define PF_MASKOS 0x0ff00000   /* OS-specific */
#define PF_MASKPROC 0xf0000000 /* Processor-specific */

typedef struct {
  Elf32_Addr p_type;   /* Segment type */
  Elf32_Off p_offset;  /* Segment file offset */
  Elf32_Addr p_vaddr;  /* Segment virtual address */
  Elf32_Addr p_paddr;  /* Segment physical address */
  Elf32_Addr p_filesz; /* Segment size in file */
  Elf32_Addr p_memsz;  /* Segment size in memory */
  Elf32_Addr p_flags;  /* Segment flags */
  Elf32_Addr p_align;  /* Segment alignment */
} Elf32_Phdr;          // Program header

bool verify_executable_header(Elf32_Ehdr *header);
void print_eheader(Elf32_Ehdr *ehdr);
void print_pheader(Elf32_Phdr *phdr);
void print_pheaders(Elf32_Ehdr *ehdr);
size_t launch_elf(void *addr);

#endif // !__ELF_H__
#define __ELF_H__
