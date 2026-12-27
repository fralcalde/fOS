#include "elf.h"
#include "../mmu.h"
#include "../string.h"

bool verify_executable_header(Elf32_Ehdr *header) {
  bool res = false;
  // The ELF MAGIC is 4 bytes long
  res = memcmp(ELF32_MAGIC, (const char *)header->e_ident, 4) == 0;
  return res;
}

void print_eheader(Elf32_Ehdr *ehdr) {
  printf("e_ident: %s\n", ehdr->e_ident);
  printf("e_type: %i\n", ehdr->e_type);
}

void print_pheader(Elf32_Phdr *phdr) {
  printf("p_type: %u\n", phdr->p_type);
  printf("p_offset: %u\n", phdr->p_offset);
}

void print_pheaders(Elf32_Ehdr *ehdr) {
  for (size_t i = 0; i < ehdr->e_phnum; i++) {
    print_pheader((Elf32_Phdr *)((Elf32_Addr)ehdr + ehdr->e_phoff) + i);
  }
}

void load_phdr(uint32_t cr3, Elf32_Ehdr *ehdr, Elf32_Phdr *phdr) {
  if (phdr->p_type != PT_LOAD) {
    return;
  }

  size_t mem_size = phdr->p_memsz;
  size_t file_size = phdr->p_filesz;
  paddr_t segment_start = (paddr_t)ehdr + phdr->p_offset;
  size_t needed_pages = mem_size / PAGE_SIZE + 1;
  // TODO: apply correct attributes reading from phdr->p_flags;
  // For now we just allow everything.
  uint32_t attrs = MMU_P | MMU_U | MMU_W;

  void *code_start = (void *)mmu_kpfalloc(needed_pages);
  memcpy(code_start, (void *)segment_start, mem_size);
  memset(code_start + (mem_size - file_size), 0, (mem_size - file_size));

  for (size_t i = 0; i < needed_pages; i++) {
    paddr_t paddr = (paddr_t)code_start + PAGE_SIZE * i;
    vaddr_t vaddr = phdr->p_vaddr + PAGE_SIZE * i;
    mmu_map_page(cr3, vaddr, paddr, attrs);
  }
}

void load_phdrs(uint32_t cr3, Elf32_Ehdr *ehdr, Elf32_Phdr *phdr,
                size_t phnum) {
  for (size_t i = 0; i < phnum; i++) {
    load_phdr(cr3, ehdr, phdr + i);
  }
}

/**
 * @brief Creates a new user task from an ELF file at the address.
 * @param addr Pointer to the start of the ELF file.
 * @return The task id just created.
 * @note If the function failed to create a task, it returns -1.
 * @warn The task is created "PAUSED" and must be enabled in the scheduler.
 */
size_t launch_elf(void *addr) {
  Elf32_Ehdr *ehdr = (Elf32_Ehdr *)addr;
  Elf32_Phdr *phdr = (Elf32_Phdr *)((size_t)ehdr + ehdr->e_phoff);

  bool res = verify_executable_header(ehdr);
  if (!res) {
    return -1;
  }

  size_t task_id = create_user_task(ehdr->e_entry);
  uint32_t cr3 = get_task_cr3(task_id);
  load_phdrs(cr3, ehdr, phdr, ehdr->e_phnum);
  return task_id;
}
