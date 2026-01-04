/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Rutinas del controlador de interrupciones.
*/
#include "pic.h"

#define PIC1_PORT 0x20
#define PIC2_PORT 0xA0

static __inline __attribute__((always_inline)) void outb(uint32_t port,
                                                         uint8_t data) {
  __asm __volatile("outb %0,%w1" : : "a"(data), "d"(port));
}

void set_up_pit(uint16_t freq) {
  // El PIT (Programmable Interrupt Timer) corre a 1193182Hz.
  // Cada iteracion del clock decrementa un contador interno, cuando
  // éste llega a cero se emite la interrupción. El valor inicial es 0x0 que
  // indica 65536, es decir 18.206 Hz
  //
  // Como lo hicimos en assembler: freq = 2048
  // mov ax, 2048
  // out 0x40, al
  // rol ax, 8
  // out 0x40, al

  outb(0x40, freq);
  freq = freq >> 8;
  outb(0x40, freq);
}

void pic_finish1(void) { outb(PIC1_PORT, 0x20); }
void pic_finish2(void) {
  outb(PIC1_PORT, 0x20);
  outb(PIC2_PORT, 0x20);
}

// COMPLETAR: implementar pic_reset()
void pic_reset() {
  // PIC1 Init
  outb(PIC1_PORT, 0x11); // ICW1: IRQs activas por flanco, Modo cascada, ICW4 Si
  outb(PIC1_PORT + 1,
       0x20); // ICW2: INT base para el PIC1 en INT 32
  outb(PIC1_PORT + 1,
       0x4); // ICW3: PIC1 Master, tiene un Slave conectado a IRQ2
  outb(PIC1_PORT + 1,
       0x1); // ICW4: Modo No Buffered, Fin de Interrupcion Normal
  outb(PIC1_PORT + 1, 0xFF); // OCW1: Set o Clearel IMR

  // PIC2 init
  outb(PIC2_PORT,
       0x11); // ICW1: IRQs activas por flanco, Modo cascada, ICW4 Si.
  outb(PIC2_PORT + 1,
       0x28); // ICW2: INT base para el PIC2 en INT 40
  outb(PIC2_PORT + 1,
       0x2); // ICW3: PIC2 Slave, IRQ2 es la linea que envia al Master
  outb(PIC2_PORT + 1,
       0x1); // ICW4: Modo No Buffered, Fin de Interrupcion Normal
  outb(PIC2_PORT + 1, 0xFF); // OCW1: Set o Clear el IMR
}

void pic_enable() {
  outb(PIC1_PORT + 1, 0x00);
  outb(PIC2_PORT + 1, 0x00);
}

void pic_disable() {
  outb(PIC1_PORT + 1, 0xFF);
  outb(PIC2_PORT + 1, 0xFF);
}
