# fOS

fOS es un kernel multi-tarea de 32 bits para la arquitectura i386.

No supone ser un sistema operativo completo, ni ser diseñado de manera especial,
ni ser el mas performante en alguna métrica en particular. Es un proyecto hobby
inspirado por la materia "Arquitectura y Organización del Computador II"
(AyOC2) de la carrera "Ciencias de la Computación" en la Universidad de Buenos
Aires (UBA).

## Introducción general

Durante el curso de la materia un trabajo práctico se enfocó en el desarrollo
de un mini-kernel para la demostración de lo estudiado a lo largo del
cuatrimestre. A la fecha de entrega, mi parecer es que fue el trabajo práctico
mas interesante de entre todos los estudios que hice en mi vida. Por lo cual,
incluso luego de terminada la cursada, continué trabajando en él.

### Las dos patadas iniciales

En el [TP](https://github.com/AyOC-exactas/tp-sp-code-segment) original había dos puntos que "picaban" en el fondo de mi mente.

1. Todas las tareas debían ser un loop infinito lo cual el TP menciona en el
[punto opcional 16b](https://github.com/AyOC-exactas/tp-sp-code-segment/blob/main/TPSP/tareas.md#tercera-parte-tareas-qu%C3%A9-es-eso) del módulo de tareas. Y esto fue lo primero que decidí mejorar.
2. El módulo de manejo de memoria (MMU) no tenía la capacidad de re-utilizar
recursos liberados por tareas. En algún momento el kernel **necesariamente**
fallaría.

En un punto de la cursada logré implementar un MMU capaz de liberar páginas de
memoria y volver a utilizarlas para los próximos pedidos. Orgulloso, se lo
mostré a un profesor de la práctica y el sugirió que lo presente como proyecto
final.

Tomé su sugerencia, ya que seguir aprendiendo desarrollo de kernel me inspiraba.

Pero distintas situaciones por fuera del marco teórico y técnico demoraron la
capacidad de entregarlo y ser calificado. Lo que primero pareció un kernel con
dos o tres mejoras se convirtió en un proyecto de nueve meses en el cual cada
feature que implementaba me inspiraba a pensar en el siguiente.

Esto me llevó a desarrollar:

## Features

El kernel posee las siguientes características notables:

- Una unidad de tareas (TASKS) capaz de disparar tareas de kernel y de usuario,
finalizar tareas y limpiar los recursos utilizados.
- Una unidad de manejo de memoria (MMU) capaz de reutilizar recursos liberados.
- Una tabla de tareas (a la "process blocks" de linux) que mantiene el estado
actual de una tarea, utilización de recursos de memoria y archivos abiertos.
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
- Spinklocks. Que estoy 100% seguro no son utilizados en todos los lugares que
se debería. ¿O sea, hay bugs? No lo se, pero tampoco lo dudo.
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

## Introducción teórica

### Organización de archivos del proyecto

Arbol:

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

### Bootloader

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

>‘0’ means 32-bit (protected) mode of i386. ‘4’ means 32-bit MIPS.

Estos valores se encuentran definidos en el archivo
`src/booloader/multiboot2/multiboot2.h` y su inicialización se encuentra en
`src/bootloader/multiboot2/boot.S`.

#### Secuencia de booteo

```mermaid
---
config:
  htmlLabels: false
---
flowchart TB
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
  Segmentos
  A20 Enabled
  CR0.PG = 0
  CR0.PE = 1
  `"]

  subgraph GRUB
    grub.cfg
  end

  subgraph boot.S
    direction TB
    mboot2_header
    multiboot_entry -- Configura --> stack
    stack -- Carga --> GDT
    GDT -- Salto largo a --> modo_protegido
  end

  subgraph kernel.c
    cmain
  end

  GRUB -- Lee --> mboot2_header
  mboot2_header -- Configura --> cpu
  cpu -- Salta a --> multiboot_entry
  modo_protegido -- Salta a --> cmain
```

_Referencias:_

- _[Link a gnu.org](https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html)_

### PIT

### Syscalls

### Unidad de manejo de memoria (MMU)

### Unidad de tareas (TASKS)

### Scheduler

### Sistema virtual de archivos (VFS)
