#ifndef __MODULES_H__
#define __MODULES_H__

#include "types.h"

// The first number that came to mind.
// No idea how many is reasonable now. I just needed a static space for
// tracking them.
#define MAX_MODULES 32

typedef enum {
  FREE_SLOT,
  RAMDISK,
} module_type_t;

typedef struct {
  module_type_t type;
  paddr_t mod_start;
  paddr_t mod_end;
} module_t;

void pre_register_module(module_type_t type, paddr_t mod_start,
                         paddr_t mod_end);
void init_modules();
module_t *get_module_by_type(module_type_t type);

#endif // ! __MODULES_H__
