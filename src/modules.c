#include "modules.h"
#include "kassert.h"
#include "mmu.h"
#include "string.h"

module_t modules[MAX_MODULES];
size_t nmodules = 0;

/* pre-register_module stores the module in the module tracking structures
 * so they can later be properly mapped into memory.
 * This PRE step is done because on boot we don't have a working MMU.
 * @type: Module type. See module_type_t.
 * @mod_start: Physical address where the module was loaded by the bootloader.
 * @mod_end: Physical address where the module ends. Provided by the
 *           bootloader.
 */
void pre_register_module(module_type_t type, paddr_t mod_start,
                         paddr_t mod_end) {
  kassert(nmodules < MAX_MODULES, "Modules: Too many modules loaded.");
  modules[nmodules].type = type;
  modules[nmodules].mod_start = mod_start;
  modules[nmodules].mod_end = mod_end;

  nmodules++;
}

void init_modules(void) {
  for (size_t i = 0; i < nmodules; i++) {
    size_t mod_size = modules[i].mod_end - modules[i].mod_start;
    paddr_t old_mod_start = modules[i].mod_start;

    modules[i].mod_start = (paddr_t)mmu_kmalloc(mod_size);
    modules[i].mod_end = modules[i].mod_start + mod_size;

    memcpy((void *)modules[i].mod_start, (void *)old_mod_start, mod_size);
  }
}

/* get_module_by_type searches the defined modules and returns a pointer to the
 * first module that matches the type passed as parameter.
 * @type: Module type to search for. I.E: "RAMDISK".
 * @returns: Pointer to module_t.
 */
module_t *get_module_by_type(module_type_t type) {
  module_t *mod = NULL;

  for (size_t i = 0; i < MAX_MODULES; i++) {
    if (modules[i].type == type) {
      mod = &modules[i];
      return mod;
    }
  }

  return mod;
}
