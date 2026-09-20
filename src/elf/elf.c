#include "elf.h"
#include "../stdio.h"
#include "../string.h"

bool verify_executable_header(Elf32_Ehdr *header) {
  bool res = false;
  res = strcmp(ELF32_MAGIC, (const char *)header->e_ident);
  return res;
}
