# fOS

## Contenidos

TODO: neovim code action create table of contents

---

## Introducción general

### Descripción

fOS es un kernel monolítico multitarea de un solo procesador de 32 bits para la
arquitectura i386. Utiliza segmentación plana y paginación de 4 KB.

No supone ser un sistema operativo completo, ni ser diseñado de manera especial,
ni ser el más performante en alguna métrica en particular. Es un proyecto hobby
inspirado por la materia "Arquitectura y Organización del Computador II"
(AyOC2) de la carrera "Ciencias de la Computación" en la Universidad de Buenos
Aires (UBA).

fOS asume el camino feliz en todo su diseño. Esto significa que no tiene
validaciones de punteros y file descriptors en las syscalls, asume que el
código de las tareas será correcto y no provee protecciones ni privacidad.

### Motivaciones

Durante el curso de la materia un trabajo práctico se enfocó en el desarrollo
de un mini-kernel para la demostración de lo estudiado a lo largo del
cuatrimestre. A la fecha de entrega, mi parecer es que fue el mejor trabajo
práctico que hice en toda la carrera. Por lo cual, incluso luego de terminada
la cursada, continué trabajando en él.

En el [TP](https://github.com/AyOC-exactas/tp-sp-code-segment) original había dos puntos que "picaban" en el fondo de mi mente:

1. Todas las tareas debían ser un loop infinito, lo cual el TP menciona en el
[punto opcional 16b](https://github.com/AyOC-exactas/tp-sp-code-segment/blob/main/TPSP/tareas.md#tercera-parte-tareas-qu%C3%A9-es-eso) del módulo de tareas. Esto fue lo primero que decidí mejorar.
2. El módulo de manejo de memoria (MMU) no tenía la capacidad de reutilizar
recursos liberados por tareas. En algún momento el kernel **necesariamente**
fallaría.

Durante la cursada logré implementar una MMU capaz de reutilizar páginas de
memoria liberadas en los próximos pedidos. Orgulloso, se lo mostré a un
profesor de la práctica y él sugirió que lo presente como proyecto final.

Tomé su sugerencia.

Pero por distintas situaciones fuera del marco teórico y técnico, el tiempo de
desarrollo se estiró. Lo que primero pareció un kernel con dos o tres mejoras se
convirtió en un proyecto de seis meses en el cual cada feature que implementaba
me inspiraba a pensar en el siguiente.

### Features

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
- Una reimplementación del controlador de teclado.
- Una reimplementación del controlador de pantalla.
- Llamadas de sistema a través de un solo vector de entrada (0x80).
- Cumple la especificación Multiboot2 para poder ser booteado por bootloaders
como GRUB.
- Spinlocks. Que no se utilizan en ningún lado por ahora.
- (WIP) Un módulo lanzador de programas que dado un ejecutable en formato ELF
es capaz de mapear en memoria el código y disparar una tarea. Sin linkeo
dinámico, el ejecutable debe encapsular todo su código.
- (WIP) Una línea de comando llamada ASHELL.

### Otras mejoras o cambios respecto al kernel de AyOC2

- Las tareas ahora utilizan toda la pantalla. Originalmente el kernel de la
cátedra dividía la pantalla en 4 y utilizaba el stack para enviar los datos de
caracteres a cada sección de la pantalla. Pero claramente, si la pantalla tiene
muchos caracteres, el stack puede desbordar. Por lo tanto ahora se reserva un
espacio de memoria del tamaño deseado y se pasa un puntero a los datos.
- El usuario puede seleccionar tareas de forma Round-Robin con `<Tab>`.

### Organización de archivos del proyecto

##### Gráfico 1: Árbol de directorios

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

Tareas originales desarrolladas, por la cátedra o por mí, para el kernel de la
cátedra.

> [!NOTE]
> Este directorio no cumple ningún propósito en el proyecto más que haber sido
> referencias para ayudarme durante el desarrollo.

#### `src/utasks`

Tareas de usuario y su "librería estándar de C" en `src/utasks/lib`.

---

## Introducción teórica

En esta sección se describe el estado del arte, funcionamiento y detalles de
implementación de los módulos que componen el kernel.

##### Gráfico 2: Diagrama de alto nivel

![Diagrama de alto nivel](../../img/highlevel_diagram.svg)

### Bootloader y booteo

#### Descripción

El kernel cumple la especificación [Multiboot2](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html) lo cual permite a bootloaders
como GRUB bootear fOS. GRUB se encarga de cargar en memoria el código del
kernel y de preparar el procesador. Luego el código de booteo de fOS carga sus
propias estructuras de GDT y de paginación.

#### Decisiones de diseño

Lo importante para mí en el caso del bootloader eran dos puntos:

1. Que eventualmente mi kernel booteara en hardware real.
2. Poder introducir archivos estáticos que el kernel pudiera utilizar en su
sistema de archivos.

Para el punto 1, el problema era que el kernel de AyOC2 utilizaba la lectora de
diskette para bootear en QEMU. Y si bien eso es viable en hardware real, en la
práctica yo no tengo una lectora de diskettes.

Por lo tanto se tomó la decisión de seguir la especificación Multiboot2 para
lograr bootearlo desde un USB con GRUB. Y esto además soluciona el punto 2 ya
que se puede incluir módulos de booteo.

Agrego que la especificación posee una sección de [motivaciones](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#Motivation) con buenos puntos.
Entre ellos destaco:

> 1.6 How to make OS development easier
>
> OS images should be easy to generate. Ideally, an OS image should simply be
> an ordinary 32-bit executable file in whatever file format the operating
> system normally uses. It should be possible to nm or disassemble OS images
> just like normal executables. Specialized tools should not be required to
> create OS images in a special file format. If this means shifting some work
> from the operating system to a boot loader, that is probably appropriate,
> because all the memory consumed by the boot loader will typically be made
> available again after the boot process is created, whereas every bit of code
> in the OS image typically has to remain in memory forever. The operating
> system should not have to worry about getting into 32-bit mode initially,
> because mode switching code generally needs to be in the boot loader anyway
> in order to load operating system data above the 1MB boundary, and forcing
> the operating system to do this makes creation of OS images much more
> difficult.

Lo malo de esta decisión es que pasó la implementación de booteo, que es gran
parte de la materia, a un programa que no desarrollé yo mismo (GRUB). De todos
modos, el trabajo práctico lo aprobé. Eso demuestra que lo supe hacer en el
momento de la calificación y ahora lo que deseo es extender mi kernel para
aprender más allá del alcance de la materia.

#### Implementación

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
`src/bootloader/multiboot2/multiboot2.h` y su inicialización se encuentra en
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

El primer tag definido es el **address tag** que define, entre otras cosas,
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

Con esto hecho, se carga la GDT, se realiza el `jmp far` a la etiqueta
`modo_protegido`, se inicializan los registros de segmento, se inicializa el
stack de kernel y se salta a la función `cmain` en `src/kernel.c`.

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
10. Módulos de booteo (solo el ramdisk por ahora).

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

##### Gráfico 3: Secuencia de booteo

![Secuencia de booteo](../../img/multiboot2_sequence.svg)

#### Posibles mejoras

1. Mejoras de inicialización de módulos de booteo. La implementación actual es
place-holder.

2. Utilizar el [mapa de memoria](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#Memory-map) entregado por GRUB para cada parte del kernel.

#### _Referencias_

- _[Multiboot2 manual](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html)_
- _[multiboot2.h](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#multiboot2_002eh)_
- _[boot.S](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#boot_002eS)_
- _[kernel.c](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html#kernel_002ec)_

---

### Unidad de tareas (TASKS) y Scheduler

#### Descripción

La unidad de tareas toma la función de creación y destrucción de tareas, de
manejar el bucle de ejecución de tareas, de enviar el input de usuario a la
tarea seleccionada, de dibujar en pantalla el output de la tarea seleccionada y
de mantener la tabla de **task blocks** que contienen datos de cada tarea.

En el caso de fOS el scheduler puede ser considerado parte del módulo de
tareas por su dependencia directa con las estructuras de datos y su pequeño
alcance.

#### Decisiones de diseño

Originalmente el kernel de AyOC2 corría y mostraba cuatro tareas en simultáneo,
dividiendo la pantalla en una grilla. Todas las tareas recibían entrada de
usuario en simultáneo.

Lo que yo envisionaba es:

- Seleccionar qué tarea se muestra por pantalla.
- Sólo la tarea seleccionada recibe entrada de usuario.
- Las tareas deben poder finalizar y liberar los recursos utilizados.
- Cada tarea debe tener un archivo de entrada y salida. O sea, standard input
y standard output.
- Utilizar la primera y última línea de la pantalla para mostrar datos internos
del kernel.

Además del comportamiento, el diseño está inspirado por Linux e informado por mi
entendimiento de ese sistema operativo. A cada paso consultaba los manuales (Por
ejemplo: `man 2 open`), foros y artículos en internet, el chat de Telegram de
Linux de la facultad y eventualmente el código fuente de Linux.

Juntando todas estas ideas, se crea una estructura que representa una tarea en
el kernel (`task_block`) y se crea una tabla que contiene todas las tareas
creadas.

La estructura debe poseer la información necesaria para saber si la tarea debe
ser ejecutada, saber qué recursos está utilizando y poseer campos indispensables
por implementación como el CR3.

Luego el scheduler consultará la tabla de tareas por sus estados, de esta forma
sabiendo cuáles ejecutar.

#### Implementación

##### struct `task_block_t`

- El identificador único de la tarea. Es también la posición en la tabla de
task blocks.
- El selector de la entrada de GDT.
- La dirección del directorio de páginas (CR3).
- El tipo de tarea. (KERNEL o USER).
- El estado del `task_block` para el Scheduler. (FREE_SLOT, RUNNABLE o PAUSED).
- La dirección virtual de comienzo del código.
- La dirección física del bitmap de memoria virtual.
- La cantidad de páginas de memoria utilizadas.
- La lista de archivos abiertos.

```C
typedef struct task_block_t {
  task_id_t id;        // task_id.
  int16_t selector;    // Task gdt selector
  uint32_t cr3;        // Task page directory address
  task_type_t type;    // Task type (KERNEL | USER)
  task_state_t state;  // Should the scheduler run this task?
  vaddr_t entry;       // Virtual address of the code entry
  byte *vspace_bitmap; // Physical address of the user page frame management bitmap
  size_t used_pages;   // Amount of used pages
  int open_fds[TASKS_MAX_OPEN_FILES];
} task_block_t;
```

##### Creación de tarea de usuario

Para lanzar una tarea de usuario se utiliza la función `create_user_task` con
la dirección virtual del comienzo del código como parámetro. La función
realiza los siguientes pasos:

1. Se buscan entradas de GDT y task block libres.
2. Se inicializa una page directory donde se mapea el kernel.
3. Se inicializa el bitmap de direcciones virtuales de memoria.
4. Se inicializa el stack de usuario.
5. Se crea una entrada de TSS con el CR3 y la dirección virtual de comienzo del
código.
6. Se completa el task block con la información de la nueva tarea.
7. Se inicializan los archivos por defecto, standard input y standard output.

Y se retorna el identificador de la tarea.

Luego de crear la tarea se espera que se mapeen en memoria todas las secciones
necesarias para ejecutarla y finalmente se habilite la tarea con
`sched_enable_task`.

Se puede ver un ejemplo en [`launch_elf`](../../src/elf/elf.c) y
[`ktask_launch_shell`](../../src/ktasks/ktask_test.c).

##### Función `create_user_task`

```C
size_t create_user_task(vaddr_t entry) {
  size_t gdt_id = tasks_get_free_gdt_id();
  size_t task_id = tasks_get_free_task_id();
  task_block_t *tb = task_blocks + task_id;

  uint32_t cr3 = mmu_init_task_dir();
  mmu_map_kernel(cr3);
  paddr_t vspace_bitmap = (paddr_t)mmu_kpfalloc(1);
  mmu_map_vspace_bitmap(cr3, (paddr_t)vspace_bitmap);
  paddr_t user_stack = (paddr_t)mmu_kpfalloc(1);
  mmu_map_user_stack(cr3, user_stack);

  tss_tasks[task_id] = tss_create_user_task(cr3, entry);
  gdt[gdt_id] = tss_gdt_entry_for_task(&tss_tasks[task_id]);

  // Task block
  tb->id = task_id;
  tb->selector = gdt_id << 3;
  tb->cr3 = cr3;
  tb->type = TASK_USER;
  tb->state = TASK_PAUSED;
  tb->entry = entry;
  tb->vspace_bitmap = (byte *)vspace_bitmap;
  tb->used_pages = 5; // TODO:Check how much memory we use at task creation.

  task_init_fds(task_id);

  return task_id;
}
```

##### Bucle de ejecución

El Scheduler ordena las tareas de manera Round-Robin sin prioridades. Cada vez
que ocurre una interrupción de reloj se busca la siguiente tarea disponible en
la tabla de task blocks (O sea, su estado es `TASK_RUNNABLE`) y se ejecuta el
`jmp far` a su selector.

Por la naturaleza cíclica de la ejecución, la próxima tarea necesariamente
tiene el instruction pointer (eip) del procesador en la siguiente instrucción
de la función de interrupción de reloj (`_isr32`).

> [!NOTE]
> Excepto cuando la tarea fue recientemente creada y es la primera vez que se
> la ejecuta. En ese caso, el eip será la dirección virtual de comienzo del
> código.

Antes de volver al código de la tarea con `iret`, se ejecuta `tasks_update`.
Esta función se encarga de enviar el input de usuario al standard input de la
tarea y de actualizar la pantalla con el standard output.

Y finalmente, se ejecuta el código de la tarea hasta la próxima interrupción
de reloj.

##### Función `_isr32`

```asm
;; Rutina de atención del RELOJ
;; --------------------------------------------------------------------------
global _isr32
_isr32:
    pushad
    ; 1. Le decimos al PIC que vamos a atender la interrupción
    call pic_finish1
    call next_clock
    ; 2. Realizamos el cambio de tareas en caso de ser necesario
    call sched_next_task
    cmp ax, 0
    je .fin

    str bx
    cmp ax, bx
    je .fin

    mov word [sched_task_selector], ax
    jmp far [sched_task_offset]

    ;; Todas las tareas continuan su ejecución desde este punto
    .fin:
    ; 3. Actualizamos las estructuras compartidas ante el tick del reloj
    call tasks_tick
    ; 4. Ejecutamos el ciclo de la tarea
    call tasks_update
    popad
    iret
```

##### Función `tasks_update`

```C
void tasks_update(void) {
  tasks_gather_input();
  tasks_screen_update();
}
```

##### Función `tasks_gather_input`

```C
void tasks_gather_input(void) {
  task_block_t *sel_tb = &task_blocks[selected_task];

  if (sel_tb->state == TASK_SLOT_FREE) {
    return;
  }

  // Gather input
  char input = '\0';
  size_t keyboard_fd = vfs_keyboard_fd();
  int read_bytes = vfs_read(keyboard_fd, &input, 1);

  // Pass input
  vfs_write(sel_tb->open_fds[STDIN_FILENO], &input, read_bytes);
}
```

##### Función `tasks_screen_update`

```C
void tasks_screen_update(void) {
  // Read standard output from the selected task
  task_block_t *sel_tb = &task_blocks[selected_task];

  if (sel_tb->state != TASK_SLOT_FREE) {
    int stdout_fd = sel_tb->open_fds[STDOUT_FILENO];
    char data[32] = {'\0'};
    int bytes_read = vfs_read(stdout_fd, data, 32);
    int term_fd = vfs_terminal_fd();
    vfs_write(term_fd, data, bytes_read);
  }

  // Show other things on the screen
  :
  :
}
```

##### Gráfico 4: Ciclo de tareas

![Ciclo de tareas y Scheduler](../../img/tasks_loop.svg)

##### Destrucción de tareas

Cuando se desea destruir una tarea de usuario se ejecutan los siguientes pasos:

1. Se liberan todas las páginas de usuario utilizadas. Para eso se utiliza el
bitmap de direcciones virtuales de página y se liberan una a una.
2. (TODO) Se liberan todas las páginas utilizadas por el kernel para esta
tarea, como para standard input y standard output.
3. Se libera la página de kernel utilizada para el bitmap de direcciones
virtuales de páginas.
4. Se limpia el bit `Present` de la GDT.
5. Se marca el task block como `TASK_SLOT_FREE`.

##### Función `end_utask`

```C
size_t end_utask(task_id_t task_id) {
  size_t gdt_id;
  task_block_t *tb = &task_blocks[task_id];

  // --- Free all used memory
  // mmu_free_all(tb->vspace_bitmap);
  byte *bmp = tb->vspace_bitmap;
  // The first page is the vspace bitmap, if we unmap it, then we can't read
  // from it anymore...
  // So we start at the second page:
  size_t start = 1;
  size_t vbitpos = bitmap_search(bmp, true, start, PAGE_SIZE);
  while (vbitpos != BITMAP_BIT_NOT_FOUND) {
    vaddr_t virt = vbitpos * PAGE_SIZE + TASK_DATA_PAGES_START;
    mmu_pffree(task_id, virt);
    vbitpos = bitmap_search(bmp, true, vbitpos, PAGE_SIZE);
  }

  // TODO: Free used kernel memory (stdin, stdout).

  // We still need to free the kernel page used for the vspace bitmap:
  mmu_kpffree((paddr_t)tb->vspace_bitmap);

  // --- Freed all used memory

  // Unset this task's GDT entry 'Present' bit.
  gdt_id = tb->selector >> 3;
  gdt[gdt_id].p = 0;

  // Deschedule task
  tb->state = TASK_SLOT_FREE;

  // wait a sec..
  return 0;
}
```

##### Seleccionar tarea

Para poder seleccionar una tarea, se define una variable `selected_task` y se
ejecuta la función `tasks_input_process` en cada interrupción de teclado. Si la
tecla apretada es `<Tab>` se incrementa `selected_task` en uno y se corre el
puntero de lectura del standard output al comienzo para que durante la próxima
ejecución de `tasks_screen_update` se utilice la pantalla completa.
Finalmente, se actualiza el buffer interno de eventos del controlador de
teclado.

##### Función `tasks_input_process`

```C
// We can select tasks to see their execution by pressing <Tab>.
static unused task_id_t selected_task = 0;
:
:
/**
 * Updates shared structures when keyboard interrupts happen.
 * Updates the selected task if the pressed key is <Tab>.
 */
void tasks_input_process(uint8_t scancode) {
  uint8_t *keyboard_state = (uint8_t *)&ENVIRONMENT->keyboard;
  task_block_t *sel_tb = &task_blocks[selected_task];

  // If user presses 'Tab' select next task
  if (kb_get_kscancode(scancode) == KEY_TAB) {
    selected_task = (selected_task + 1) % MAX_TASKS;
    sel_tb = &task_blocks[selected_task];
    terminal_clear();

    if (sel_tb->state != TASK_SLOT_FREE) {
      // FIXME: Probably impacting performance when the stdout grows too much.
      // We just need to read enough to fill the screen with the last output.
      // But right now we read the WHOOOLE thing.
      size_t stdoutfd = sel_tb->open_fds[STDOUT_FILENO];
      vfs_lseek(stdoutfd, 0, SEEK_SET);
    }

    return;
  }

  // Keyboard update internal buffer
  kb_process_scancode(scancode);
}
```

##### Tareas de kernel

Para las tareas de kernel, todos los procesos son similares, pero se utilizan
menos recursos. Por ejemplo, no se utiliza un bitmap para direcciones
virtuales.

#### Posibles mejoras

1. Capacidad de bloquear ejecución de tareas con un nuevo estado `TASK_BLOCKED`
para situaciones donde debemos esperar que los recursos estén disponibles.

2. Estructura de árbol de tareas. Una tarea podría disparar muchas subtareas de
las cuales espera valores de retorno. Hoy en día no existe comunicación entre
ellas.

3. Al cambiar de tarea seleccionada se lee mucho contenido del standard output
y probablemente impacte el rendimiento. Se puede implementar una función que
calcule el offset justo para utilizar toda la pantalla, y nada más.

#### _Referencias_

- <https://en.wikipedia.org/wiki/Process_control_block>
- <https://linux-kernel-labs.github.io/refs/heads/master/lectures/processes.html>
- <https://dev.to/vadher_nikunj_47e8c86d866/taskstruct-in-the-linux-kernel-every-field-explained-5269>

---

### Unidad de manejo de memoria (MMU)

#### Descripción

La unidad de manejo de memoria se encarga de mantener las estructuras de
paginación y de controlar qué recursos de memoria están disponibles. Provee las
funciones necesarias para mapear en los directorios de páginas de cada tarea.

#### Decisiones de diseño

fOS hereda el diseño del [mapa de memoria](#gráfico-5-mapa-de-memoria) del kernel de AyOC2.
Divide la memoria en dos. La parte baja para el kernel y la parte alta para el
usuario. En cada una de esas secciones existe una región de páginas libres para
utilizar a demanda.

Pero el kernel de AyOC2 mantenía un puntero a la dirección de "la última página
libre", el cual incrementaba en cada pedido. Esto claramente falla cuando
desbordamos la variable y retornamos al comienzo. Incluso si tuviéramos el
cuidado de no escribir sobre las páginas de código, ya no recordaríamos qué
páginas están ocupadas. Por lo tanto, se decide descartar este método.

Se elige, en cambio, realizar el seguimiento de páginas libres a partir de
bitmaps. Cada bit seteado representa una página ocupada y cada bit limpio
representa una página libre.

Existen dos bitmaps, uno para las páginas libres de kernel y uno para las
páginas libres de usuario. Además existe un bitmap por tarea que cumple la
misma función pero por direcciones virtuales de páginas.

Y cada bitmap ocupa una página entera.

Por lo tanto, en todo momento existen `#Tareas + 2` páginas ocupadas por bitmaps
en el kernel. Sin incluir las tareas de kernel.

La MMU provee interfaces de pedido de memoria `mmu_pfalloc` y de liberación de
memoria `mmu_pffree`.

Para mapear páginas se espera como parámetro el identificador de la tarea y
la cantidad de páginas a mapear. La MMU garantiza que las páginas mapeadas son
contiguas en espacio virtual, pero no necesariamente en espacio físico. Y
devuelve un puntero al comienzo de la primera página.

Para liberar páginas se espera como parámetro el identificador único de la tarea
y la dirección virtual de la página. En este caso no devuelve nada.

Notar que en el caso de liberar, la MMU espera que si la tarea mapeó múltiples
páginas, las libere una por una.

> [!WARNING]
>
> Esto no se encuentra implementado actualmente. Pero debería estar en la
> mini-libc que se le provee a las tareas.

##### Gráfico 5: Mapa de memoria

![Mapa de memoria](../../img/memory_layout.svg)

#### Implementación

En la implementación los bitmaps de páginas libres ocupan una página cada uno.
O sea, 4 KB. Y en 4 KB hay 4096 bytes o 32768 bits. Por lo tanto, se proveen
32768 páginas de memoria dinámica. Eso equivale a 128 MiB (megabytes).

`4096 byte * 8 bit/byte = 32768 bit => 32768 page`

`32768 page * 4096 byte/page = 134217728 byte = 131072 kilobyte = 128 megabyte`

> [!WARNING]
>
> Notar que según el [mapa de memoria](#gráfico-5-mapa-de-memoria) las páginas
> libres de kernel comienzan en la dirección 0x100_000, entonces, el bitmap de
> kernel puede seleccionar desde 0x100_000 hasta 0x8_100_000. Lo cual es mayor
> que 0x4_000_000 (Donde comienzan las páginas libres de usuario).
>
> Por ahora, lo ignoramos.

> [!WARNING]
>
> Notar que el espacio reservado para código del kernel depende del tamaño del
> código y existen páginas reservadas que podrían ser pisadas si crece mucho.
>
> Esto también decidimos ignorarlo.

##### Función `mmu_init`

Esta es la función llamada por `kernel.c` al momento de iniciar la MMU. Se
encarga de inicializar el directorio de páginas del kernel, de habilitar la
paginación y preparar los bitmaps de páginas libres.

```C
void mmu_init() {
  paddr_t page_directory = mmu_init_kernel_dir();
  lcr3(page_directory);
  mmu_enable_paging();
  mmu_init_bitmaps();
}
```

Iniciar los bitmaps es simplemente limpiar todos los bits de las páginas de
memoria donde se alojan.

##### Función `mmu_map_page` y `mmu_unmap_page`

Son las funciones que escriben directamente a los directorios de páginas.
`mmu_map_page` mapea una dirección virtual con una física con atributos dados.
`mmu_unmap_page` limpia el mapeo de la tabla de páginas, si existía.

Estas funciones impactan fuertemente el rendimiento del sistema ya que invalidan
todo el translation lookaside buffer (TLB) cada vez que son llamadas.

##### Función `mmu_kpfalloc`

Kernel page frame allocator.

Dado un número de páginas, busca una secuencia de esa cantidad de páginas libres
contiguas en el bitmap de área kernel, las reserva y devuelve la dirección
física de la primera página.

```C
paddr_t mmu_kpfalloc(size_t pages) {
  // Search for free contiguous pages on kernel space bitmap.
  size_t bitpos =
      bitmap_search_seq((byte *)kpage_bitmap, false, pages, PAGE_SIZE);

  // Set the bits for the selected pages
  for (uint32_t i = 0; i < pages; i++) {
    bitmap_set((byte *)kpage_bitmap, bitpos + i);
  }

  return (paddr_t)(bitpos * PAGE_SIZE + KERNEL_FREE_PAGES_START);
}
```

##### Función `mmu_upfalloc`

User page frame allocator.

Dado un número de páginas, busca una secuencia de esa cantidad de páginas libres
contiguas en el bitmap de área de usuario, las reserva y devuelve la dirección
física de la primera página.

```C
paddr_t mmu_upfalloc(size_t pages) {
  // Search for free contiguous pages on user space bitmap.
  size_t bitpos =
      bitmap_search_seq((byte *)upage_bitmap, false, pages, PAGE_SIZE);

  // Set the bits for the selected pages
  for (uint32_t i = 0; i < pages; i++) {
    bitmap_set((byte *)upage_bitmap, bitpos + i);
  }

  return (paddr_t)(bitpos * PAGE_SIZE + USER_FREE_PAGES_START);
}
```

##### Función `mmu_pfalloc`

Page frame allocator.

Dada una tarea `task_id` y un número de páginas `n`, busca una secuencia de `n`
páginas libres contiguas en el bitmap de espacio virtual de la tarea `task_id`.
Luego por cada dirección virtual de página mapea la primera página libre en el
área de usuario.

```C
void *mmu_pfalloc(task_id_t task_id, size_t pages) {
  task_block_t *tb = get_task_block(task_id);
  size_t cr3 = tb->cr3;
  byte *task_bitmap = tb->vspace_bitmap;

  // Search for free contiguous pages on virtual space bitmap.
  size_t vbitpos =
      bitmap_search_seq((byte *)task_bitmap, false, pages, PAGE_SIZE);

  // For each virtual space page, search for a physical page and map it.
  for (uint32_t i = 0; i < pages; i++) {
    bitmap_set((byte *)task_bitmap, vbitpos + i);

    // Search for free page on physical user space bitmap and set it.
    paddr_t paddr = (paddr_t)mmu_upfalloc(1);

    // Compute the virtual address for selected page.
    vaddr_t vaddr = (vbitpos + i) * PAGE_SIZE + TASK_DATA_PAGES_START;

    // Map the selected pages
    mmu_map_page(cr3, vaddr, paddr, MMU_P | MMU_W | MMU_U);
  }

  tb->used_pages += pages;
  return (void *)(vbitpos * PAGE_SIZE + TASK_DATA_PAGES_START);
}
```

##### Gráfico 6: `mmu_pfalloc` en la arquitectura

![Función mmu_pfalloc](../../img/mmu_pfalloc.svg)

##### Función `mmu_pffree`

Page frame free.

Dada una tarea `task_id` y una dirección virtual de página `virt`, la libera en
el bitmap de la tarea `task_id`, la libera en el bitmap de área de usuario y la
desmapea.

```C
void mmu_pffree(task_id_t task_id, vaddr_t virt) {
  kassert(virt % PAGE_SIZE == 0, "vaddr is not a page frame address.");
  task_block_t *tb = get_task_block(task_id);
  uint32_t cr3 = tb->cr3;
  byte *task_bitmap = tb->vspace_bitmap;
  uint32_t pd_index = VIRT_PAGE_DIR(virt);
  uint32_t pt_index = VIRT_PAGE_TABLE(virt);

  pd_entry_t *pd = (pd_entry_t *)CR3_TO_PAGE_DIR(cr3);
  pd_entry_t pde = pd[pd_index];

  pt_entry_t *pt = (pt_entry_t *)MMU_ENTRY_PADDR(pde.pt);
  pt_entry_t pte = pt[pt_index];

  paddr_t phy = MMU_ENTRY_PADDR(pte.page);

  size_t bitpos = (phy - USER_FREE_PAGES_START) / PAGE_SIZE;
  size_t task_bitpos = (virt - USER_FREE_PAGES_START) / PAGE_SIZE;

  bitmap_reset((byte *)upage_bitmap, bitpos);
  bitmap_reset(task_bitmap, task_bitpos);
  mmu_unmap_page(cr3, virt);
  tb->used_pages -= 1;
}
```

#### Posibles mejoras

1. Muchas partes del kernel aún utilizan regiones de memoria mapeadas
estáticamente porque así era diseñado el kernel de AyOC2. Aquí se podría
utilizar el mapa de memoria que entrega el bootloader.

2. Evitar refrescar el TLB entero cada vez que se mapea o desmapea una página.

3. Implementar el allocator de K&R que se implementó para la mini-libc de tareas
de usuario, pero para uso interno del kernel. Permitiendo un uso más eficiente
de la memoria.

4. Utilizar spinlocks, semáforos y otras estructuras defensivas para los
accesos a las estructuras, como los bitmaps.

5. No dividir más entre páginas de kernel y de usuario. La MMU podría seguirlas
mezcladas.

6. La función del bitmap de espacio virtual puede ser cumplida por el page
directory y las page tables. Liberando al menos una página por tarea.

7. Pobre encapsulamiento. Las funciones `mmu_pfalloc` y `mmu_pffree` no deberían
tener que buscar el CR3 y el bitmap de tarea en el módulo de tareas. Sino, que
deberían recibirlo por parámetro.

#### _Referencias_

- [OSDev.org: Memory map](https://wiki.osdev.org/Memory_Map_(x86))
- [OSDev.org: Page frame allocation > Bitmap](https://wiki.osdev.org/Page_Frame_Allocation#Bitmap)

---

### Syscalls

#### Descripción

La capa de syscalls provee a las tareas de usuario funciones para interactuar
con el kernel, requerir o liberar recursos, leer o escribir archivos y disparar
tareas nuevas o finalizar su propia ejecución.

Causan un cambio de privilegio al ring 0 en el procesador, mientras que las
tareas se ejecutan en el ring 3, completamente aisladas en su espacio de
memoria.

#### Decisiones de diseño

En el kernel de AyOC2 cada syscall era asignada a un número de entrada de la
tabla de descriptores de interrupción (IDT) del procesador. Pero un simple
vistazo curioso a la lista de syscalls de un sistema operativo de uso general
como Linux (`man 2 syscalls`) dispara la siguiente pregunta: _¿Cómo es posible?
Si el procesador solo tiene 256 interrupciones posibles... ¡Y además solo 224 de
ellas están disponibles para uso externo!_

Otro vistazo curioso soluciona este dilema. Pero esta vez es al código fuente de
Linux. Hace veintidós años Linus Torvalds subió 6 millones de líneas de código a
github, entre las cuales en el archivo [`unistd.h`](https://github.com/torvalds/linux/blame/v2.6.12/include/asm-i386/unistd.h)
se encuentra la respuesta.

Así que se eligió pararse sobre los hombros de los gigantes y copiar la técnica.
Sin olvidar estudiarla para poder entenderla y utilizarla correctamente.

La solución es utilizar un solo vector de interrupción. En este caso el 0x80
(128). Además se define una tabla que asigna un número a cada syscall posible
en nuestro sistema. Por ejemplo:

|Número|Syscall|
|------|-------|
| 0    | reboot|
| 1    | mmap  |
| 2    | munmap|

Y definir un orden de asignación de los parámetros de la syscall a los registros
disponibles en el procesador. El orden es:

1. `eax` es el número de syscall.
2. `ebx` es el primer parámetro.
3. `ecx` es el segundo parámetro.
4. `edx` es el tercer parámetro.
5. `esi` es el cuarto parámetro.
6. `edi` es el quinto parámetro.
7. `ebp` es el sexto parámetro. (Sí, el base pointer. Hay un truco escondido acá).

Siguiendo este protocolo, las tareas pueden realizar system calls de hasta
seis parámetros (Aún no conozco un caso que requiera más) y el kernel los
interpreta según el contenido del registro `eax`.

#### Implementación

El kernel tiene definidas las siguientes syscalls en `src/unistd.h`.

> [!NOTE]
>
> "unistd" significa "Unix Standard". Se utilizó el mismo nombre aunque el
> kernel no necesariamente siga el estándar.

|Número|Syscall|
|------|-------|
| 0    | reboot|
| 1    | mmap  |
| 2    | munmap|
| 3    | open  |
| 4    | read  |
| 5    | write |
| 6    | close |
| 7    | stat  |
| 8    | fstat |
| 9    | execve|
| 10   | exit  |

Implementadas con macros dependientes de la cantidad de parámetros.

- `_syscall0`
- `_syscall1`
- `_syscall2`
- `_syscall3`
- `_syscall4`
- `_syscall5`
- `_syscall6`

Ejemplo `_syscall3` en `src/unistd.h`:

```C
#define _syscall3(ret_t, name, arg1_t, arg1, arg2_t, arg2, arg3_t, arg3)       \
  ret_t syscall_##name(arg1_t arg1, arg2_t arg2, arg3_t arg3) {                \
    long __res;                                                                \
    __asm__ volatile("int $0x80"                                               \
                     : "=a"(__res)                                             \
                     : "0"(__NR_##name), "b"((arg1_t)(arg1)),                  \
                       "c"((arg2_t)(arg2)), "d"((arg3_t)(arg3)));              \
    __syscall_return(ret_t, __res);                                            \
  }
```

Y en `src/unistd.c`:

```C
_syscall3(int, read, size_t, fd, void *, buf, size_t, count);
```

##### Interrupción 128 (`0x80`)

`src/isr.asm`:

```asm
; Entry for all syscalls
global _isr128
_isr128:
 pushad
 push ebp
 push edi
 push esi
 push edx
 push ecx
 push ebx
 push eax
 call syscall_handler
 add esp, 4 * 7 ; Unstack all the syscall_handler arguments
 mov [esp + offset_EAX], eax ; overwrite eax in stack
 popad
 iret
```

##### Función `syscall_handler`

`src/syscalls.c`:

```C
long syscall_handler(long sysc_nr, long arg1, long arg2, long arg3, long arg4,
                     long arg5, long arg6) {
  long __res = 0;

  switch (sysc_nr) {
  case __NR_reboot:
    kassert(false, "Syscall: reboot not supported yet. Crazy I know.");
    break;

  // syscall mmap
  // Using this version of the syscall:
  //  void *mmap(size_t length);
  // arg1: size_t length
  case __NR_mmap:
    size_t mmap_bytes = (size_t)arg1;
    size_t mmap_needed_pages = mmap_bytes / PAGE_SIZE + 1;
    __res = (long)mmu_pfalloc(current_task, mmap_needed_pages);
    break;
  :
  :
```

#### Posibles mejoras

- Validación de los parámetros recibidos. Matar la tarea si los contenidos de
las llamadas no son correctos o devolver códigos de error.

#### _Referencias_

- Intel manual Vol 1 Table 6-1. Exceptions and Interrupts
- Manual de Linux `man 2 syscalls`
- [Linux v2.6.12: unistd.h](https://github.com/torvalds/linux/blame/v2.6.12/include/asm-i386/unistd.h)
- [Manual de GCC: Simple Constraints](https://gcc.gnu.org/onlinedocs/gcc/Simple-Constraints.html)
- [Manual de GCC: Machine Constraints](https://gcc.gnu.org/onlinedocs/gcc/Machine-Constraints.html)

---

### Sistema virtual de archivos (VFS)

#### Descripción

El sistema virtual de archivos provee una abstracción de la implementación
específica de cada archivo real. Esto permite al kernel manipular todos los
archivos utilizando la misma interfaz sin preocuparse por detalles internos. Por
ejemplo, un archivo en memoria es utilizado con las mismas funciones del VFS que
un archivo en disco o un dispositivo como el teclado.

#### Decisiones de diseño

El VFS es conformado por una interfaz de funciones de manipulación de archivos,
una tabla de "_dispositivos montados_" (mountpoints) y una tabla de archivos
abiertos.

Los mountpoints son estructuras de datos que conectan el archivo a la
implementación específica de su dispositivo. Esto se logra con punteros a las
funciones específicas de los controladores de cada dispositivo. Y las funciones
de la interfaz del VFS solo distribuyen los contenidos de los pedidos.

Los archivos son identificados con una estructura llamada "file descriptor",
aunque también se utiliza ese nombre para referirse a la posición en la tabla
de archivos abiertos.

Es importante destacar que un archivo puede tener diferentes file descriptors
para la tarea y para el VFS. O sea, el módulo de tareas le asigna un file
descriptor específico de la tarea a un file descriptor devuelto por el VFS.

Por ejemplo, el file descriptor 0 de una tarea puede ser el file descriptor 5
del VFS.

##### Gráfico 7: Diagrama de VFS

![Diagrama de VFS](../../img/vfs_diagram.svg)

#### Implementación

El VFS al [iniciar](#función-vfs_init) carga el mountpoint principal en el path
`/`. Luego monta el teclado y la pantalla en las direcciones `/dev/keyboard` y
`/dev/terminal`. Además se monta en `/initramdisk` el módulo de arranque con
los archivos de la carpeta `initramfs`.

Al montar se [mapean](#función-vfs_mount) las funciones que deben ser utilizadas para todos los
archivos dentro de ese mountpoint.

Para buscar archivos se utilizan "Paths". Una seguidilla de nombres separados
por el caracter especial `/`. Solo se aceptan paths completos, o sea, que
comienzen con el separador. Por ejemplo, `/path/completo`.

Primero se [busca el mountpoint](#función-get_deepest_mounpoint) al que
pertenece el archivo y luego se pasa el resto del path a la implementación
específica del sistema de archivos.

Las operaciones implementadas son:

- [open](#función-vfs_open)
- [read](#función-vfs_read)
- [write](#función-vfs_write)
- [close](#función-vfs_close)
- [lseek](#función-vfs_lseek)
- [stat](#función-vfs_stat)
- [fstat](#función-vfs_fstat)

##### struct `mountpoint_t`

```C
typedef struct {
  char fs_type[VFS_TYPE_LENGTH];
  char device[VFS_PATH_LENGTH]; // Never used... Maybe some day :)
  char mountpoint[VFS_PATH_LENGTH];
  fs_operations_t *operations;
} mountpoint_t;
```

##### struct `fs_operations_t`

Las posibles operaciones de archivos. Esta estructura son todos los punteros
a las implementaciones específicas.

```C
typedef struct {
  int (*open)(const char *path, int flags, ...);
  int (*close)(int file_descriptor);
  size_t (*read)(int file_descriptor, void *read_buffer, size_t nbytes);
  size_t (*write)(int file_descriptor, const void *write_buffer, size_t nbytes);
  size_t (*lseek)(int file_descriptor, int offset, int whence);
  void (*stat)(const char *path, stat_t *statbuf);
  void (*fstat)(int file_descriptor, stat_t *statbuf);
} fs_operations_t;
```

##### struct `file_descriptor_t`

```C
typedef struct file_descriptor_t {
  vfs_fd_status status;           ///< Is this slot FREE or USED?
  int fs_file_id;                 ///< id in the specific impl of the FS.
  uint32_t flags;                 ///< File mode flags.
  mountpoint_t *mountpoint;       ///< The mountpoint it belongs to.
  char filename[VFS_PATH_LENGTH]; ///< The complete PATH of the file.
  size_t buf_read_pos;            ///< Position of the read pointer in the file.
  size_t buf_write_pos; ///< Position of the write pointer in the file.
  size_t file_size;     ///< File size.
} file_descriptor_t;
```

##### Función `vfs_init`

```C
void vfs_init() {
  mountpoints = mmu_kmalloc(MAX_MOUNTPOINTS * sizeof(mountpoint_t));
  memset(mountpoints, 0, MAX_MOUNTPOINTS * sizeof(mountpoint_t));

  // Initialize devices
  vfs_mount("ignored", MP_KEYB_PATH, MP_KEYB_FSTYPE);
  vfs_mount("ignored", MP_TERMINAL_PATH, MP_TERMINAL_FSTYPE);
  // Initialize the main file system.
  vfs_mount("ignored", "/", "ramfs");
  // Initialize the ramdisk.
  vfs_mount("ignored", MP_INITRAMDISK_PATH, MP_INITRAMDISK_FSTYPE);
  // Initialize all vfs file_descriptors.
  memset(vfs_open_files, 0, MAX_OPENED_FILES * sizeof(file_descriptor_t));
  :
  :
}
```

##### Función `vfs_mount`

Dado un tipo de sistema de archivos `fs_type` y un path `target`, crea un
mountpoint en la tabla de mountpoints y mapea las funciones de la interfaz a las
funciones del controlador de ese sistema particular.

Devuelve el índice del nuevo mountpoint en la tabla.

```C
int vfs_mount(char *device, char *target, char *fs_type) {
:
:
  if (strcmp(fs_type, "ramfs") == 0) {
    mountpoints[i].operations->open = &ramfs_open;
    mountpoints[i].operations->read = &ramfs_read;
    mountpoints[i].operations->write = &ramfs_write;
    mountpoints[i].operations->close = &ramfs_close;
    mountpoints[i].operations->lseek = &ramfs_lseek;
    mountpoints[i].operations->stat = &ramfs_stat;
    mountpoints[i].operations->fstat = &ramfs_fstat;
  }

  if (strcmp(fs_type, "ustar") == 0) {
    mountpoints[i].operations->open = &ustar_open;
    mountpoints[i].operations->read = &ustar_read;
    mountpoints[i].operations->write = &ustar_write;
    mountpoints[i].operations->close = &ustar_close;
    mountpoints[i].operations->lseek = NULL;
    mountpoints[i].operations->stat = &ustar_stat;
    mountpoints[i].operations->fstat = &ustar_fstat;
  }

:
:
```

##### Función `get_deepest_mounpoint`

Dado un path, devuelve un puntero al mounpoint "mas profundo" en la rama
definida por el path.

```C
mountpoint_t *get_mountpoint(const char *path) {
  kassert(path[0] == SEPARATOR, "VFS: No relative paths yet!");

  mountpoint_t *deepest_mountpoint = NULL;
  size_t longest = 0;

  for (size_t i = 0; i < MAX_MOUNTPOINTS; i++) {
    mountpoint_t *m = (mountpoints + i);
    size_t length = strlen(m->mountpoint);
    char *includes = strstr(path, m->mountpoint);

    if ((includes != NULL) && (length > longest)) {
      deepest_mountpoint = m;
      longest = length;
    }
  }

  return deepest_mountpoint;
}
```

##### Función `vfs_open`

Dado un `path` y `flags`, busca el mountpoint al que pertenece ese path, y llama
su función `open` con ese `path` y `flags`. Si el controlador devuelve un
archivo, lo agrega a la [tabla de archivos abiertos](#struct-file_descriptor_t)
del VFS y devuelve su identificador (file descriptor).

```C
int vfs_open(const char *path, int flags, ...) {
  mountpoint_t *mountpoint = get_mountpoint(path);
  size_t vfs_id = 0;

  kassert(mountpoint != NULL, "VFS: no mountpoint found");
  kassert(mountpoint->operations != NULL,
          "VFS: mountpoint with null 'operations' member");
  kassert(mountpoint->operations->open != NULL,
          "VFS: mountpoint with NULL function pointer for 'open'");

  char *rel_path = get_specific_fs_path(mountpoint, path);

  int fs_specific_id = mountpoint->operations->open(rel_path, flags);
  kassert(fs_specific_id != ERROR, "VFS: FS driver returned error");

  // Search for available vfs file descriptor:
  while (vfs_open_files[vfs_id].status == USED && vfs_id < MAX_OPENED_FILES) {
    vfs_id++;
  }

  kassert(vfs_id < MAX_OPENED_FILES, "VFS: Too many opened files.");

  vfs_open_files[vfs_id] = (file_descriptor_t){
      .status = USED,
      .flags = flags,
      .fs_file_id = fs_specific_id,
      .mountpoint = mountpoint,
      .buf_read_pos = 0,
      .buf_write_pos = 0,
      .file_size = 0,
  };

  strcpy(vfs_open_files[vfs_id].filename, path);

  return vfs_id;
}
```

##### Función `vfs_read`

Dado un file descriptor `vfs_fd_id`, un puntero a un buffer `buf`, y una cantidad
de bytes `nbytes`, llama la función `read` con el file descriptor específico
del controlador de archivos y con el mismo `buf` y `nbytes`. Luego actualiza
los punteros de lectura en la
[tabla de archivos abiertos](#struct-file_descriptor_t) con la respuesta.

La función específica `read` probablemente copie los contenidos del archivo a el
buffer `buf`, desde el puntero de lectura hasta `nbytes` o final del archivo.
Pero no necesariamente. Se debe consultar la implementación específica.

```C
int vfs_read(size_t vfs_fd_id, void *buf, size_t nbytes) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];
  int bytes_read = 0;

  if (vfs_fd->status == FREE) {
    return ERROR;
  }

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  bytes_read = mp->operations->read(fs_specific_id, buf, nbytes);

  if (vfs_fd->buf_read_pos + nbytes < vfs_fd->file_size) {
    vfs_fd->buf_read_pos += nbytes;
  } else {
    vfs_fd->buf_read_pos = vfs_fd->file_size;
  }

  return bytes_read;
}
```

##### Función `vfs_write`

Dado un file descriptor `vfs_fd_id`, un puntero a un buffer `buf` y una cantidad
de bytes `nbytes`, llama la función `write` con el file descriptor específico
del controlador de archivos y con el mismo `buf` y `nbytes`. Luego actualiza
los punteros de escritura en la
[tabla de archivos abiertos](#struct-file_descriptor_t) con la respuesta.

Igual que en la función [`vfs_read`](#función-vfs_read), la implementación
específica se debe consultar al controlador.

```C
int vfs_write(size_t vfs_fd_id, void *buf, size_t nbytes) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];
  int bytes_written = 0;

  if (vfs_fd->status == FREE) {
    return ERROR;
  }

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  bytes_written = mp->operations->write(fs_specific_id, buf, nbytes);

  vfs_fd->buf_write_pos += bytes_written;
  if (vfs_fd->buf_write_pos > vfs_fd->file_size) {
    vfs_fd->file_size = vfs_fd->buf_write_pos;
  }

  return bytes_written;
}
```

##### Función `vfs_close`

Dado un file descriptor `vfs_fd_id`, llama la función `close` específica del
mountpoint con su file descriptor interno y luego libera la posición en la
[tabla de archivos abiertos](#struct-file_descriptor_t).

```C
int vfs_close(size_t vfs_fd_id) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];

  if (vfs_fd->status == FREE) {
    return 0;
  }

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  int fs_close_res = mp->operations->close(fs_specific_id);

  if (fs_close_res == 0) {
    vfs_fd->status = FREE;
  }

  return fs_close_res;
}
```

##### Función `vfs_lseek`

Dado un file descriptor `vfs_fd_id`, una cantidad `offset` y un punto de partida
`whence`, llama la función `lseek` específica del mountpoint. La cual mueve los
punteros de escritura y lectura por `offset` bytes según `whence` defina.

```C
/** \def SEEK_SET
 * \brief The file offset is set to the given offset.
 *
 * \def SEEK_CUR
 * \brief The file offset is set to the current location plus the given offset.
 *
 * \def SEEK_END
 * \brief The file offset is set to the size of the file plus the given offset.
 */
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
```

```C
int vfs_lseek(size_t vfs_fd_id, int offset, int whence) {
  file_descriptor_t *vfs_fd = &vfs_open_files[vfs_fd_id];
  int res_offset = 0;

  mountpoint_t *mp = vfs_fd->mountpoint;
  int fs_specific_id = vfs_fd->fs_file_id;
  res_offset = mp->operations->lseek(fs_specific_id, offset, whence);

  return res_offset;
}
```

##### Función `vfs_stat`

Dado un `path` y un puntero a un buffer `statbuf`, llama la función `stat`
específica del mountpoint. Se escribe en `statbuf` una estructura que describe
el archivo.

```C
void vfs_stat(const char *path, stat_t *statbuf) {
  mountpoint_t *m = get_mountpoint(path);
  m->operations->stat(path, statbuf);
}
```

Actualmente, la estructura es el file descriptor.

```C
typedef struct file_descriptor_t stat_t;
```

##### Función `vfs_fstat`

Dado un file descriptor `vfs_fd_id` y un puntero a un buffer `statbuf`, realiza
la misma operación que `vfs_stat`.

```C
void vfs_fstat(size_t vfs_fd_id, stat_t *statbuf) {
  file_descriptor_t *fd = &vfs_open_files[vfs_fd_id];
  int specific_fd = fd->fs_file_id;
  fd->mountpoint->operations->fstat(specific_fd, statbuf);
}
```

#### Posibles mejoras

- Las funciónes de la interfaz estan incompletas en múltiples casos.
- Una implementación estilo `inodes` como en Linux.
- Unit testing para validación del código.
- Considerar implementar pipes como archivos, para tener comunicación entre
tareas.

#### _Referencias_

- [Github: Osdev-Notes](https://github.com/dreamportdev/Osdev-Notes/tree/master/08_VirtualFileSystem)
- `man 2 open`, `man 2 read`, `man 2 write`, `man 2 close`, `man 2 stat`,
`man 2 fstat`

---

### Userland mini-libc

#### Descripción

La mini-libc cumple el rol de _librería estandard de C_. Contiene múltiples
funciones que facilitan la interacción con el kernel. Así el programador de las
tareas no debe preocuparse por nuestra implementación específica de las
syscalls.

#### Decisiones de diseño

Decidí crear una librería de C cuando finalmente comprendí el funcionamiento de
malloc/free en otros sistemas operativos de uso general modernos. Lo interesante
es que si bien una interfaz estilo malloc/free es lo primero que quise
desarrollar, lo pude lograr recién a lo último del proyecto.

Se decidió utilizar la implementación de Kernighan y Ritchie en el libro _The C
programming language. Second Edition_, capítulo 8.7 _Example - A storage
allocator_.

Se decidió agregar una implementación de `printf` en `stdio.c` y se la modificó
para utilizar standard output o no.

Se decidió incluir múltiples funciones de cadenas de caracteres en `string.c`.

Además se agregó funciones de aritmética en `arith64.c` implementadas por GNU.

#### Implementación

Es necesario que el código de las tareas tenga una etiqueta de entrada `_start`
y una llamada a la syscall de finalización de tareas `syscall_exit`. Este será
el punto de entrada del código.

```C
void _start() {
  int res = main(0, NULL);
  syscall_exit();
}

int main(int argc, char *argv[]) {
  do_something();
  return 0;
}
```

Las tareas y la librería son compiladas y luego linkeadas en la regla
`src/utasks/%.elf` que crea los archivos ELF.

`Makefile`:

```Makefile
# Tasks
UTASK_ELF=src/utasks/utask_test.elf src/utasks/ashell.elf
# Mini-libc
UTASK_LIB=src/unistd.o src/errno.o src/arith64.o src/utasks/lib/string.o \
          src/utasks/lib/stdio.o src/utasks/lib/malloc.o

:
:

src/utasks/lib/%.o: src/utasks/lib/%.c
 $(CC) $(UTASKFLAGS) -c $< -o $@

src/utasks/%.o: src/utasks/%.c
 $(CC) $(UTASKFLAGS) -c $< -o $@

src/utasks/%.elf: src/utasks/%.o
 $(LD) $(LDTASKFLAGS) -g $(UTASK_LIB) $< -o $@

task_lib: $(UTASK_LIB)
 @printf "$(GREEN)----- TASK LIBRARY COMPILED SUCCESFULLY -----$(RESET_FG)\n\n"

task_elfs: $(UTASK_ELF)
 @printf "$(GREEN)----- TASK ELFS COMPILED SUCCESFULLY -----$(RESET_FG)\n\n"

utasks: task_lib task_elfs
 @echo 'User tasks - Compile into statically linked ELF32s...'

:
:
```

#### Posibles mejoras

- Proveer un código de entrada de tarea que se encargue de encerrar la función
`main` entre la etiqueta `_start` y la syscall `syscall_exit`. Luego linkear
cada tarea con ese código.
- Proveer los argumentos que espera la función `main`.
- Recibir el código de finalización de las tareas en `syscall_exit`.

#### _Referencias_

- The C programming language. Second Edition. Por Brian W. Kernighan y Dennis M.
Ritchie.
- [wiki.osdev.org: printf](https://wiki.osdev.org/User:A22347/Printf)
- [Github: LinuxV2.6.12/lib/string.c](https://github.com/torvalds/linux/blob/v2.6.12/lib/string.c)

---

### ELF launcher

#### Descripción

Un módulo capaz de disparar tareas a partir de archivos en formato ELF. Mapea
el código y llama las funciones necesarias de los módulos TASKS y MMU.

#### Decisiones de diseño

Se decidió solo implementar la capacidad de ejecutar ELFs que contienen la
totalidad del código necesario para la tarea. Eso significa que se ignora la
posibilidad de dynamic linking y otras capacidades del formato.

#### Implementación

El formato ELF incluye estructuras de datos llamadas **ELF headers** y **Program
headers**. En el código del kernel, `Elf32_Ehdr` y `Elf32_Phdr` respectivamente.
Ademas contiene Section headers que son ignorados por superar el alcance de las
decisiones de diseño.

El ELF header describe el archivo en su totalidad. Para qué arquitectura fue
creado, cuantos program headers contiene, donde comienzan y la dirección virtual
del comienzo del código, entre otras cosas.

Y cada Program header describe la sección específica. Si es de código (`.text`)
o de datos (`.data` o `.bss`). Donde se encuentra en el archivo, en que
direcciones virtuales debe ser mapeado y cuanto mide en bytes, entre otras
cosas.

Conociendo estas estructuras, podemos crear la tarea, mapear su código en
memoria y luego activarla en el scheduler.

La función `launch_elf` verifica que el ejecutable es para este kernel, crea la
nueva tarea en el módulo TASKS y luego mapea en memoria cada sección de código
definida por program headers de tipo `PT_LOAD`.

##### Función `launch_elf`

Dada una dirección de memoria donde comienza un archivo ELF, verifica que sea
ejecutable, crea una tarea de usuario y mapea el código en memoria.

Devuelve el `task_id` de la nueva tarea. O sea, el indice en la tabla de task
blocks.

> [!NOTE]
>
> La tarea es creada en estado `TASK_PAUSED`. Debe ser habilitada en el
> scheduler con la función `sched_enable_task`.

```C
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
```

##### Función `load_phdr`

Dado el `cr3` de una tarea, un puntero a un ELF header `ehdr` y un puntero a un
program header `phdr`, mapea en la memoria virtual de la tarea dada por `cr3`
los contenidos del `phdr`.

```C
void load_phdr(uint32_t cr3, Elf32_Ehdr *ehdr, Elf32_Phdr *phdr) {
  if (phdr->p_type != PT_LOAD) {
    return;
  }

  size_t segment_size = 0;
  paddr_t segment_start = 0;
  size_t needed_pages = 0;
  uint32_t attrs = MMU_P | MMU_U;

  segment_size = phdr->p_memsz;
  needed_pages = segment_size / PAGE_SIZE + 1;
  segment_start = (paddr_t)ehdr + phdr->p_offset;

  if (PF_W && phdr->p_flags) {
    attrs |= MMU_W;
  }

  void *code_start = (void *)mmu_kpfalloc(needed_pages);
  memcpy(code_start, (void *)segment_start, segment_size);

  for (size_t i = 0; i < needed_pages; i++) {
    paddr_t paddr = (paddr_t)code_start + PAGE_SIZE * i;
    vaddr_t vaddr = phdr->p_vaddr + PAGE_SIZE * i;
    mmu_map_page(cr3, vaddr, paddr, attrs);
  }
}
```

#### Posibles mejoras

- Implementar un dynamic linker para expandir las capacidades del módulo ELF.

#### _Referencias_

- [OSDev Notes: Loading Elf](https://github.com/dreamportdev/Osdev-Notes/tree/master/09_Loading_Elf)
- [Elf format cheatsheet](https://gist.github.com/x0nu11byt3/bcb35c3de461e5fb66173071a2379779)
- [Wikipedia: Executable and Linkable Format](https://en.wikipedia.org/wiki/Executable_and_Linkable_Format)

---

### ASHELL

#### Descripción

#### Decisiones de diseño

#### Implementación

#### Posibles mejoras

#### _Referencias_

---

## Setup experimental

La plataforma específica que se emula es i386, con `qemu-system-i386`.

Las herramientas de desarrollo son:

- [Neovim](https://neovim.io/). Mi editor de texto favorito. Con [LazyVim](https://www.lazyvim.org/).
- Un language server tipo `clangd`.
- [GNU Compiler Collection](https://gcc.gnu.org/) `gcc`.
- [The Netwide Assembler](https://www.nasm.us/) `nasm`.
- [GNU Linker](https://sourceware.org/binutils/docs-2.44/ld.pdf) `ld`.
- [GNU Make](https://www.gnu.org/software/make/manual/make.html) `make`.
- [GNU GRUB](https://www.gnu.org/software/grub/) como bootloader.
`grub-mkrescue` para crear la imagen booteable.
- [GDB: The GNU Project Debugger](http://www.gnu.org/software/gdb/) `gdb`.
- [GDB Dashboard](https://github.com/cyrus-and/gdb-dashboard).
- El script `src/orga2.py` que provee utilidades dentro de GDB.
- [GNU Binutils](https://www.gnu.org/software/binutils/): `readelf` para
controlar el linkage de los ejecutables ELF. No está en ningún script pero se
usó frecuentemente.
- [GNU Tar](https://www.gnu.org/software/tar/) `tar` para generar el archivo formato
USTAR que se carga en el kernel como boot module.

### El `Makefile`

El `Makefile` tiene dos reglas principales:

- `make fOS.bin` que compila el kernel, las tareas y lo junta con el archivo
estático formato TAR en una imagen de disco capaz de bootear.
- `make qemu` que depende de la regla `fOS.bin` y luego ejecuta el emulador
`qemu-system-i386` con la imagen del kernel.

Invocar `make` selecciona las reglas `clean qemu` por defecto.

### GDB

El GNU Debugger fue una herramienta fundamental durante el desarrollo para
estudiar la ejecución del kernel. La imagen del kernel es separada de los
símbolos de debug con `objcopy`, pero luego son cargados en GDB con el flag
`-ex symbol-file $(TARGET_DIR)/$(TARGET_SYM)`.

En `Makefile`:

```M̀akefile
TARGET_DIR=build
TARGET=fOS.elf
TARGET_BIN=fOS.bin
TARGET_SYM=fOS.sym
:
:
qemu: clean fOS.bin
 :
 :
 $(OBJCOPY) --only-keep-debug $(TARGET_DIR)/$(TARGET) $(TARGET_DIR)/$(TARGET_SYM)
 $(OBJCOPY) --strip-debug $(TARGET_DIR)/$(TARGET)
 :
 :
 gdb $(TARGET_DIR)/$(TARGET) -ex "source src/orga2.py" \
  -ex "target remote localhost:1234" \
  -ex "set disassembly-flavor intel" \
  -ex "symbol-file $(TARGET_DIR)/$(TARGET_SYM)"


```

### `src/orga2.py`

Implementado por la cátedra. Agrega en GDB los comandos:

| Comando | Descripción |
| ------- | ----------- |
| info tss | Show TSS currently loaded in the Task Register |
| info tss \[idx\] | Show the i-th TSS |
| info gdt | Show descriptors present |
| info gdt all | Show all descriptors |
| info gdt \[idx\] | Show the i-th descriptor |
| info idt | Show descriptors present |
| info idt all | Show all descriptors |
| info idt \[idx\] | Show the i-th descriptor |

### Debugear una tarea de usuario

Para lograr debugear una tarea de usuario cómodamente (o sea, no leyendo
assembler), se pueden cargar los símbolos debug de su ejecutable con los
siguientes comandos en gdb.

Por ejemplo, para debugear `ASHELL`:

```GDB
add-symbol-file build/initramfs/ashell.elf
breakpoint main
continue
```

![Debugging ASHELL](../../img/debugging_ashell.png)

---

## Resultados

Los resultados son...

---

## ¿Cómo compilar y probarlo?

### Requerimientos

Para probarlo en una distribución Debian el usuario necesita las siguientes
herramientas.

- git
- make
- gcc
- nasm
- grub-common
- xorriso
- qemu-system
- gdb
- objcopy

```bash
apt install git make gcc nasm grub-common xorriso qemu-system gdb
```

### Paso a paso

1. Clonar el repositorio y entrar al directorio `fOS`
2. Correr las reglas del Makefile con `make`.
3. Una vez abierto `qemu`, probar navegar las tareas con `<Tab>`.

```bash
git clone https://github.com/fralcalde/fOS.git
cd fOS
make
```

### TODO: ¿Cómo probarlo en hardware real?

TODO: falta el comando dd que hay que correr.

1. Si la imagen de disco no fue creada, hacerlo siguiendo los [pasos anteriores](#paso-a-paso).
2. Copiar la imagen a un dispositivo de almacenamiento USB con `dd`.
3. Introducir el USB en la computadora deseada.
4. Seleccionar el USB como preferencia de booteo en la computadora deseada.
5. Bootear.

> [!NOTE]
> Se puede generar la imagen de disco sin correr `qemu` con la regla de
> Makefile `fOS.bin`.
>
> ```Bash
> make fOS.bin
> ```

---
