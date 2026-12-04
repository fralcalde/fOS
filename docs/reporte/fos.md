# fOS

fOS es un kernel multi-tarea de 32 bits para la arquitectura i386.

No supone ser un sistema operativo completo, ni ser diseñado de manera especial,
ni ser el mas performante en alguna métrica en particular. Es un proyecto hobby
inspirado por la materia "Arquitectura y Organización del Computador II"
(AyOC2) de la carrera "Ciencias de la Computación" en la Universidad de Buenos
Aires (UBA).

## Introducción general

Durante el curso de la materia un trabajo práctico se enfocó en el desarrollo
de un mini-kernel para la demostración de lo estudiado a lo largo de la
materia. A la fecha de entrega, mi parecer es que fue el trabajo práctico mas
interesante de entre todos los estudios que hice en mi vida. Por lo cual,
incluso luego de terminada la cursada, continué trabajando en él.

### Las dos patadas iniciales

En el [TP](https://github.com/AyOC-exactas/tp-sp-code-segment) original había dos puntos que "picaban" en el fondo de mi mente.

1. Las tareas todas debían ser un loop infinito lo cual el TP menciona en el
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
- Una re-implementación del controlador de teclado.
- Una re-implementación del controlador de pantalla.
- Un sistema de llamadas de systema a través de un solo vector de entrada
(0x80).
- Cumple la especificación Multiboot2 para poder ser booteado por bootloaders
como GRUB.
- Spinklocks. Que estoy 100% seguro no son utilizados en todos los lugares que
se debería. ¿O sea, hay bugs? Si.
- (WIP) Un módulo lanzador de programas que dado un ejecutable en formato ELF
es capaz de mapear en memoria el código y disparar una tarea.
- (WIP) Una línea de comando llamada ASHELL.

### Otras mejoras o cambios respecto al kernel de AyOC2

- Las tareas ahora utilizan toda la pantalla. Originalmente el kernel de la
catedra utilizaba el stack para enviar los datos de caracteres a la pantalla.
Pero claramente, si la pantalla tiene muchos caracters, el stack puede
desbordar. Por lo tanto ahora se reserva un espacio de memoria y se pasa un
puntero a los datos.

## Introducción teórica

### Organización de archivos del proyecto

Arbol: `tree -L 1`

>.
>├── build
>├── crosscompiler (opcional)
>├── docs
>├── doxygen.cfg
>├── initramfs
>├── Makefile
>├── README.md
>└── src
> ├── bootloader
> ├── elf
> ├── fs
> ├── ktasks
> └── utasks

TODO: Explicar el propósito de cada directorio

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

### PIT

### Syscalls

### Unidad de manejo de memoria (MMU)

### Unidad de tareas (TASKS)

### Scheduler

### Sistema virtual de archivos (VFS)
