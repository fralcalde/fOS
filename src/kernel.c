/*  kernel.c - the C part of the kernel */
/*  Copyright (C) 1999, 2010  Free Software Foundation, Inc.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "defines.h"
#include "fs/ustar.h"
#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
#include "mmu.h"
#include "modules.h"
#include "pic.h"
#include "sched.h"
#include "stdio.h"
#include "tasks.h"
#include "terminal.h"
#include "tss.h"
#include "vfs.h"

extern gdt_descriptor_t GDT_DESC;
extern paddr_t _kernel_start_;
extern paddr_t _kernel_end_;

/*  Forward declarations. */
void cmain(void);
void load_gdt(void);
void load_idt(void);

// Kernel starting point.
// We can assume we are in 32 bit protected mode. A20 enabled.
void cmain() {
  kb_init();
  terminal_init();
  printf("Kernel code: start: 0x%x, end: 0x%x\n", &_kernel_start_,
         &_kernel_end_);
  // NO MMU BEFORE THIS POINT!
  mmu_init();
  tss_init();
  sched_init();
  tasks_init();
  idt_init();
  load_idt();
  pic_reset();
  pic_enable();
  set_up_pit(2048);

  // All this just so the code knows where to find the read-only file system.
  // The kernel could be improved MASSIVELY here.
  // Maybe load drivers as modules, configure them, and more.
  // What I needed was to load the initramfs and know WHERE it is in memory.
  init_modules();

  // File system stuff.
  // For now we have a Virtual File System layer and a driver for USTAR format
  // which we will use as a file-system in read-only mode.
  // The steps needed are:
  // 	1. Initialize the VFS structures.
  // 	2. Update the driver's fs_start variable so it knows where to look for.
  vfs_init();
  module_t *ramdisk_mod = get_module_by_type(RAMDISK);
  printf("Initramfs loaded at: 0x%x\n", (void *)ramdisk_mod);
  ustar_fs_init(ramdisk_mod->mod_start);

  char *data = mmu_kmalloc(512);
  int fd = open("/initramfs/lorem-ipsum", 0);
  read(fd, data, 512);
  printf("Reading file /initramfs/lorem-ipsum: \n%s\n", data);

  load_initial_task(INITIAL_TASK_SEL);

  // Jump to idle task
  __asm__ volatile("ljmp %0,%1"
                   :
                   : "i"(IDLE_TASK_SEL), "i"(0x0)
                   : "memory", "cc");

  while (true) {
  }
}

void load_gdt() {
  __asm__ volatile("lgdt (%0)" : : "g"(GDT_DESC) : "memory", "cc");
}

void load_idt() {
  __asm__ volatile("lidt (%0)" : : "g"(IDT_DESC) : "memory", "cc");
}
