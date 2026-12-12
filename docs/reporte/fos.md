# fOS

fOS es un kernel monolítico multi-tarea de un solo procesador de 32 bits para la
arquitectura i386. Utiliza segmentación plana y paginación de 4 KB.

No supone ser un sistema operativo completo, ni ser diseñado de manera especial,
ni ser el mas performante en alguna métrica en particular. Es un proyecto hobby
inspirado por la materia "Arquitectura y Organización del Computador II"
(AyOC2) de la carrera "Ciencias de la Computación" en la Universidad de Buenos
Aires (UBA).

## Introducción general

Durante el curso de la materia un trabajo práctico se enfocó en el desarrollo
de un mini-kernel para la demostración de lo estudiado a lo largo del
cuatrimestre. A la fecha de entrega, mi parecer es que fue el mejor trabajo
práctico que hice de entre todos los estudios en mi vida. Por lo cual, incluso
luego de terminada la cursada, continué trabajando en él.

### Las dos patadas iniciales

En el [TP](https://github.com/AyOC-exactas/tp-sp-code-segment) original había dos puntos que "picaban" en el fondo de mi mente.

1. Todas las tareas debían ser un loop infinito, lo cual el TP menciona en el
[punto opcional 16b](https://github.com/AyOC-exactas/tp-sp-code-segment/blob/main/TPSP/tareas.md#tercera-parte-tareas-qu%C3%A9-es-eso) del módulo de tareas. Esto fue lo primero que decidí mejorar.
2. El módulo de manejo de memoria (MMU) no tenía la capacidad de re-utilizar
recursos liberados por tareas. En algún momento el kernel **necesariamente**
fallaría.

En un punto de la cursada logré implementar un MMU capaz de re-utilizar páginas
de memoria liberadas en los próximos pedidos. Orgulloso, se lo mostré a un
profesor de la práctica y él sugirió que lo presente como proyecto final.

Tomé su sugerencia.

Pero por distintas situaciones fuera del marco teórico y técnico, el tiempo de
desarrollo se estiró. Lo que primero pareció un kernel con dos o tres mejoras se
convirtió en un proyecto de seis meses en el cual cada feature que implementaba
me inspiraba a pensar en el siguiente.

Esto me llevó a desarrollar:

## Features

El kernel posee las siguientes características notables:

- Una unidad de tareas (TASKS) capaz de disparar tareas de kernel y de usuario,
finalizar tareas y limpiar los recursos utilizados.
- Una tabla de tareas (a la "process blocks" de linux) que mantiene el estado
actual de una tarea, utilización de recursos de memoria y archivos abiertos.
- Una unidad de manejo de memoria (MMU) capaz de reutilizar recursos liberados.
- Un sistema virtual de archivos (VFS) donde se implementan archivos en memoria
(RAMFS), sistema de archivos de cinta (USTAR) y diferentes dispositivos como
el teclado y la pantalla.
- El VFS permite inicializar las tareas con archivos ya abiertos que cumplen la
función de "Standard input" y "Standard output".
- Una re-implementación del controlador de teclado.
- Una re-implementación del controlador de pantalla.
- Llamadas de sistema a través de un solo vector de entrada (0x80).
- Cumple la especificación Multiboot2 para poder ser booteado por bootloaders
como GRUB.
- Spinklocks. Que no se utilizan en ningún lado por ahora.
- (WIP) Un módulo lanzador de programas que dado un ejecutable en formato ELF
es capaz de mapear en memoria el código y disparar una tarea. Sin linkeo
dinámico, el ejecutable debe encapsular todo su código.
- (WIP) Una línea de comando llamada ASHELL.

### Otras mejoras o cambios respecto al kernel de AyOC2

- Las tareas ahora utilizan toda la pantalla. Originalmente el kernel de la
catedra dividía la pantalla en 4 y utilizaba el stack para enviar los datos de
caracteres a cada sección de la pantalla. Pero claramente, si la pantalla tiene
muchos caracters, el stack puede desbordar. Por lo tanto ahora se reserva un
espacio de memoria del tamaño deseado y se pasa un puntero a los datos.
- El usuario puede seleccionar tareas de forma Round-Robin con `<Tab>`.

### Organización de archivos del proyecto

#### Grafico 1: Arbol de directorios

```bash
$ tree -L 2
.
├── build
├── docs
├── doxygen.cfg
├── initramfs
├── Makefile
├── README.md
└── src
    ├── bootloader
    ├── elf
    ├── fs
    ├── ktasks
    ├── tareas
    └── utasks
```

#### `build/`

Es el directorio "target" para la imagen final del kernel. Dentro se encontrará
el ejecutable final del kernel `fOS.elf`, la imagen booteable de disco que se
puede grabar en un drive USB `fOS.bin`, una carpeta llamada `isodir` utilizada
para construir la imagen `.bin` junto a los archivos que luego serán accesibles
como los ejecutables de las tareas.

Además se encontrará documentación generada por doxygen en `build/docs`.

#### `docs/`

Markdowns de documentación, referencias y donde se confecciona el reporte que
está leyendo en este momento.

#### `doxygen.cfg`

Configuración para la creación de documentación a través de la utilidad
doxygen. El destino será `build/docs`.

#### `initramfs/`

Archivos estáticos que serán incluidos como módulo de booteo. Específicamente
en un file system "ramdisk" con formato ustar.

#### `Makefile`

Las reglas de compilación.

#### `src/`

Código fuente del kernel. El punto de entrada (luego de bootear) es
`src/kernel.c` en la función `cmain`.

#### `src/bootloader`

El código de booteo. La idea es que si se desea soportar otros métodos de boot
se incluyan sub-directorios `Multiboot2`, `BootPropio`, `BootDeDiskette`, etc.

`src/bootloader/Multiboot2/boot.S`: el punto de entrada de todo el proyecto.
(Si se bootea con GRUB u otros del sabor Multiboot2).

`src/bootloader/Multiboot2/grub.cfg`: Configuración necesaria para bootear con
GRUB2.

`src/bootloader/Multiboot2/linker.ld`: Reglas de linkeo para Multiboot2.

#### `src/elf`

Código fuente del program launcher capaz de ejecutar archivos en formato ELF.

#### `src/fs`

Código fuente de los controladores para cada sistema de archivos en específico.

Por ahora solo se soportan: `ramfs` y `ustar`.

#### `src/ktasks`

Código fuente de tareas de kernel. En general son utilizadas para testeo y
debugging, pero también la primera tarea del kernel podría ser inicializar
una tarea de usuario de alguna forma específica.

#### `src/tareas`

> [!NOTE]
> Este directorio no cumple ningún propósito en el proyecto mas que haber sido
> referencias para ayudarme durante el desarrollo.

Tareas originales desarrolladas, por la cátedra o por mi, para el kernel de la
cátedra.

#### `src/utasks`

Tareas de usuario y su "librería estandar de C" en `src/utasks/lib`.

## Introducción teórica

Estado del arte de los módulos que componen el kernel.

### Bootloader y booteo

El kernel cumple la especificación [Multiboot2](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html) lo cual permite a bootloaders
como GRUB bootear fOS.

La especificación dice que

>An OS image must contain an additional header called Multiboot2 header, ...
>The Multiboot2 header must be contained completely within
>the first 32768 bytes of the OS image, and must be 64-bit aligned.

Y define el `Multiboot2 header` como:

>|Offset|Type|Field name   |Note    |
>|------|----|-------------|--------|
>|0     |u32 |magic        |required|
>|4     |u32 |architecture |required|
>|8     |u32 |header_length|required|
>|12    |u32 |checksum     |required|
>|16-XX |    |tags         |required|

El campo fundamental en este caso es `architecture` para el cual la
especificación define

>‘0’ means 32-bit (protected) mode of i386. ...

Estos valores se encuentran definidos en el archivo
`src/booloader/multiboot2/multiboot2.h` y su inicialización se encuentra en
`src/bootloader/multiboot2/boot.S`, en la etiqueta `multiboot_header`.

`src/bootloader/multiboot2/boot.S`:

```asm
/*  Multiboot header. */
multiboot_header:
        /*  magic */
        .long MULTIBOOT2_HEADER_MAGIC
        /*  ISA: i386 */
        .long MULTIBOOT_ARCHITECTURE_I386
        /*  Header length. */
        .long multiboot_header_end - multiboot_header
        /*  checksum */
        .long -(MULTIBOOT2_HEADER_MAGIC + MULTIBOOT_ARCHITECTURE_I386
          + (multiboot_header_end - multiboot_header))
```

En el archivo de reglas de linkeo `src/bootloader/multiboot2/linker.ld` se
inserta el header donde el bootloader pueda encontrarlo.

```LD
SECTIONS {
 . = 4K;

 _kernel_start_ = .;
 .text.boot : {
   src/bootloader/multiboot2/boot.o (.text)
 }
:
:
}

```

El primer tag definido es el **adress tag** que define, entre otras cosas,
donde comienza el segmento de texto. Y el campo `load_addr` apunta al offset de
la etiqueta `_start`.

>load_addr
>
> Contains the physical address of the beginning of the text segment. ...

`src/bootloader/multiboot2/boot.S`:

```asm
address_tag_start:
        .short MULTIBOOT_HEADER_TAG_ADDRESS
        .short MULTIBOOT_HEADER_TAG_OPTIONAL
        .long address_tag_end - address_tag_start
        /*  header_addr */
        .long multiboot_header
        /*  load_addr */
        .long _start
        /*  load_end_addr */
        .long _edata
        /*  bss_end_addr */
        .long _end
address_tag_end:
```

Con estos datos el bootloader se encarga de preparar el CPU y lo devuelve en el
[estado especificado](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#I386-machine-state).

A20 enabled. CR0.PG cleared. CR0.PE enabled.

Con esto hecho, se carga la GDT, se realiza el `ljmp` a la etiqueta
`modo_protegido`, se inicializan los registros de segmento, se inicializa el
stack de kernel y se salta a `cmain` en `src/kernel.c`.

`src/bootloader/multiboot2/boot.S`

```asm
_start:
    jmp multiboot_entry
:
:
multiboot_entry:
    /*  Temporal stack pointer for passing arguments to C function
    print_multiboot2.
    The _tmp_stack_ symbol is defined in the halt_message section. */
    movl $(tmp_stack + STACK_SIZE), %esp

    /*  Reset EFLAGS. */
    pushl $0
    popf

    /*  Push the pointer to the Multiboot information structure. */
    pushl %ebx
    /*  Push the magic value. */
    pushl %eax

    call EXT_C(print_multiboot2)
    /* load_gdt defined in kernel.c */
    call EXT_C(load_gdt)

    ljmp $CS_RING_0_SEL, $modo_protegido

.align 32
modo_protegido:
  movl $DS_RING_0_SEL, %eax
  movl %eax, %ds
  movl %eax, %es
  movl %eax, %gs
  movl %eax, %fs
  movl %eax, %ss

  /*  Initialize the kernel stack. */
  movl $STACK_START, %esp
  movl $STACK_START, %ebp

  call EXT_C(cmain)
```

En la función C inicial del kernel inicializaremos todos los módulos que
componen el fOS en el siguiente orden:

1. Teclado
2. Pantalla
3. MMU
4. TSS
5. VFS
6. Scheduler
7. Tareas
8. IDT
9. PIC
10. Modulos de booteo (solo el ramdisk por ahora).

Y saltaremos a la tarea IDLE.

```C
// Kernel starting point.
// We can assume we are in 32 bit protected mode. A20 enabled.
void cmain() {
  kb_init();
  terminal_init();
  kprintf("Kernel code: start: 0x%x, end: 0x%x\n", &_kernel_start_,
          &_kernel_end_);
  mmu_init(); // WARN: NO MMU BEFORE THIS POINT!
  tss_init();
  vfs_init();
  sched_init();
  tasks_init();
  idt_init();
  load_idt();
  pic_reset();
  pic_enable();
  set_up_pit(2048);
  init_modules();

  // File system stuff.
  // For now we have a Virtual File System layer and a driver for USTAR format
  // which we will use as a file-system in read-only mode.
  // The steps needed are:
  //  1. Initialize the VFS structures. (Which we did earlier.)
  //  2. Update the driver's fs_start variable so it knows where to look for.
  module_t *ramdisk_mod = get_module_by_type(RAMDISK);
  kprintf("Initramfs loaded at: 0x%x\n", (void *)ramdisk_mod);
  ustar_fs_init(ramdisk_mod->mod_start);

  jump_to_idle_task();
  while (true) {
  }
}
```

#### Grafico 2: Secuencia de booteo

```mermaid
---
title: Secuencia de booteo
config:
---
flowchart TD
  grub.cfg["`**grub.cfg**
  Puntero a ejecutable del OS
  Punteros a módulos de boot
  `"]
  mboot2_header["`
    **Multiboot2 header**
    Especifica arquitectura i386
  `"]
  cpu["`
  **CPU**
  A20 Enabled
  CR0.PG = 0
  CR0.PE = 1
  `"]

  subgraph GRUB
    grub.cfg
  end

  subgraph kernel.c
    cmain
  end

  subgraph boot.S
    direction TB
    mboot2_header
    multiboot_entry -- Carga --> GDT
    GDT -- Salto largo a --> modo_protegido
    modo_protegido -- Inicializa --> Segmentos
    Segmentos -- Inicializa --> Stack
  end


  GRUB -- Lee --> mboot2_header
  mboot2_header -- Configura --> cpu
  cpu -- Salta a --> multiboot_entry
  Stack -- Salta a --> cmain
```

_Referencias:_

- _[Multiboot2 manual](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html)_
- _[multiboot2.h](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#multiboot2_002eh)_
- _[boot.S](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#boot_002eS)_
- _[kernel.c](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#kernel_002ec)_

### Unidad de tareas (TASKS) y Scheduler

La unidad de tareas toma la función de creación y destrucción de tareas, de
manejar el bucle de ejecución de tareas, de enviar el input de usuario a la
tarea seleccionada, de dibujar en pantalla el output de la tarea seleccionada y
de mantener los `task_block`.

En el caso de fOS el scheduler puede ser considerado parte del modulo de
tareas por su dependencia directa con las estructuras de datos y su pequeño
alcance.

#### struct `task_block_t`

Es una estructura fundamental para el funcionamiento del kernel. Está formada
por:

- El identificador único de la tarea. Es también la posición en la tabla.
- El selector de la entrada de GDT.
- La dirección del directorio de páginas (CR3)
- El tipo de tarea. (KERNEL o USER).
- El estado del `task_block` para el Scheduler. (FREE, RUNNABLE o PAUSED).
- La dirección virtual de comienzo del código.
- La dirección física del bitmap de memoria virtual.
- La cantidad de páginas de memoria utilizadas.
- La lista de archivos abiertos.


### Unidad de manejo de memoria (MMU)

### Syscalls

### Sistema virtual de archivos (VFS)
