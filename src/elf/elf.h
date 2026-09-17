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

// Executable header
#define EI_NIDENT (16)

typedef struct {
  unsigned char e_ident[EI_NIDENT]; /* Magic number and other info */
  Elf32_Half e_type;                /* Object file type */
  Elf32_Half e_machine;             /* Architecture */
  Elf32_Word e_version;             /* Object file version */
  Elf32_Addr e_entry;               /* Entry point virtual address */
  Elf32_Off e_phoff;                /* Program header table file offset */
  Elf32_Off e_shoff;                /* Section header table file offset */
  Elf32_Word e_flags;               /* Processor-specific flags */
  Elf32_Half e_ehsize;              /* ELF header size in bytes */
  Elf32_Half e_phentsize;           /* Program header table entry size */
  Elf32_Half e_phnum;               /* Program header table entry count */
  Elf32_Half e_shentsize;           /* Section header table entry size */
  Elf32_Half e_shnum;               /* Section header table entry count */
  Elf32_Half e_shstrndx;            /* Section header string table index */
} Elf32_Ehdr;

bool verify_executable_header(Elf32_Ehdr *header);

#endif // !__ELF_H__
#define __ELF_H__
