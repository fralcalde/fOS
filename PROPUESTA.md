# fOS. Continuación del micro-kernel de AyOC

## Abstract

Expandir el micro-kernel desarrollado durante el curso de la materia
AyOC.
Los temas que encontré interesantes fueron:

- Capacidad de finalización de tareas y de-scheduling.
- Una syscall única de entrada para todos los pedidos al kernel. Como la
interrupción 0x80 en linux.
- Una interfaz para que las tareas puedan pedir recursos de memoria (mmap /
munmap).
- Un "task block" a la Linux que registre detalles importantes de las tareas
como memoria utilizada.
- Habilidad de seleccionar una tarea para visualizar en pantalla y enviar input
de usuario via teclado.
- Un shell que pueda disparar tareas a demanda de usuario.
- Spinlocks

### Otras mejoras y cambios

- La interrupción `syscall_draw` ahora recibe un puntero a la posición de
memoria que posee los datos de video a dibujar. Por lo tanto las tareas ahora
pueden usar toda la pantalla (78 x 50. La primera y última línea son reservadas
para información de ejecución del kernel).
La versión anterior fallaba dado que 78 *50* 2 bytes supera 4KB y superaba el
tamaño del stack.
Ahora las tareas pueden reservar 2 páginas con malloc y pasar un puntero a la
data.
- Cambio de layout de memoria. Movida la página on-demand. Agregada una sección
de código para la tarea `ASHELL` en kernel. Agregadas páginas reservadas para
bitmaps de pfalloc.
- Completa reimplementación del driver de teclado.
- Completa reimplementación del driver de terminal con soporte de bajada de
línea y scrolling.
- Formatted printing con printf (No lo implemento yo pero lo agrego al kernel).

## Referencias

- [Page frame allocator > bitmap](https://wiki.osdev.org/Page_Frame_Allocation#Bitmap).
- [Real malloc used in linux](http://www.malloc.de/en/) para ver el verdadero desafío.
- [Write a shell in C](https://brennan.io/2015/01/16/write-a-shell-in-c/)
- [Keyboard driver de referencia](https://github.com/dreamportdev/Osdev-Notes/blob/master/02_Architecture/11_Keyboard_Driver_Implementation.md)
- [Formatted printing](https://wiki.osdev.org/User:A22347/Printf)
- [Terminal support in text-mode](https://wiki.osdev.org/Bare_Bones#Writing_a_kernel_in_C)

## Repositorio

[fOS](https://github.com/fralcalde/fOS)

## Integrantes

- Francisco Alcalde (LU 802/16)
