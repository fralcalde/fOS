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

#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
#include "mmu.h"
#include "pic.h"
#include "sched.h"
#include "tasks.h"
#include "terminal.h"
#include "tss.h"

extern gdt_descriptor_t GDT_DESC;

/*  Forward declarations. */
void cmain(void);
void load_gdt(void);
void load_idt(void);

// Kernel starting point.
// We can assume we are in protected mode.
void cmain() {
  kb_init();
  terminal_init();
  mmu_init();
  tss_init();
  sched_init();
  tasks_init();
  idt_init();
  load_idt();
  pic_reset();
  pic_enable();
  set_up_pit(2048);
  load_initial_task();

  // Jump to idle task
  // __asm__ volatile("ljmp %0,%1"
  //                  :
  //                  : "i"(IDLE_TASK_SEL), "i"(0x0)
  //                  : "memory", "cc");

  while (true) {
  }
}

void load_gdt() {
  __asm__ volatile("lgdt (%0)" : : "g"(GDT_DESC) : "memory", "cc");
}

void load_idt() {
  __asm__ volatile("lidt (%0)" : : "g"(IDT_DESC) : "memory", "cc");
}
