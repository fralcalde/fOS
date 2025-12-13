; ** por compatibilidad se omiten tildes **
; ==============================================================================
; TALLER System Programming - Arquitectura y Organizacion de Computadoras - FCEN
; ==============================================================================

%include "print.mac"

global start


; COMPLETAR - Agreguen declaraciones extern según vayan necesitando
extern GDT_DESC
extern IDT_DESC
extern idt_init
extern screen_draw_layout
extern pic_reset
extern pic_enable
extern mmu_init_kernel_dir
extern mmu_init_bitmaps
extern tss_init
extern tasks_screen_draw
extern sched_init
extern tasks_init
extern test

; COMPLETAR - Definan correctamente estas constantes cuando las necesiten
%define GDT_IDX_CODE_0 1 
%define GDT_IDX_DATA_0 3
%define GDT_IDX_INITIAL_TASK 11
%define INITIAL_TASK_SEL (GDT_IDX_INITIAL_TASK << 3)
%define GDT_IDX_IDLE_TASK 12
%define IDLE_TASK_SEL (GDT_IDX_IDLE_TASK << 3)

%define CS_RING_0_SEL (GDT_IDX_CODE_0 << 3)
%define DS_RING_0_SEL (GDT_IDX_DATA_0 << 3)

%define STACK_START 0x25000

BITS 16
;; Saltear seccion de datos
jmp start

;;
;; Seccion de datos.
;; -------------------------------------------------------------------------- ;;
start_rm_msg db     'Iniciando kernel en Modo Real'
start_rm_len equ    $ - start_rm_msg

start_pm_msg db     'Iniciando kernel en Modo Protegido'
start_pm_len equ    $ - start_pm_msg

;;
;; Seccion de código.
;; -------------------------------------------------------------------------- ;;

;; Punto de entrada del kernel.
BITS 16
start:
    ; COMPLETAR - Deshabilitar interrupciones
		cli


    ; Cambiar modo de video a 80 X 50
    mov ax, 0003h
    int 10h ; set mode 03h
    xor bx, bx
    mov ax, 1112h
    int 10h ; load 8x8 font

    ; COMPLETAR - Imprimir mensaje de bienvenida - MODO REAL
    ; (revisar las funciones definidas en print.mac y los mensajes se encuentran en la
    ; sección de datos)
		print_text_rm start_rm_msg, start_rm_len, 0x0F, 0x0, 0x0

    ; COMPLETAR - Habilitar A20
    ; (revisar las funciones definidas en a20.asm)
		call A20_enable

    ; COMPLETAR - Cargar la GDT
		lgdt [GDT_DESC]

    ; COMPLETAR - Setear el bit PE del registro CR0
		mov eax, cr0
		or eax, 0x1 ; Set CR0.PE = 1
		mov cr0, eax

    ; COMPLETAR - Saltar a modo protegido (far jump)
    ; (recuerden que un far jmp se especifica como jmp CS_selector:address)
    ; Pueden usar la constante CS_RING_0_SEL definida en este archivo
		jmp CS_RING_0_SEL:modo_protegido

BITS 32
modo_protegido:
    ; COMPLETAR - A partir de aca, todo el codigo se va a ejectutar en modo protegido
    ; Establecer selectores de segmentos DS, ES, GS, FS y SS en el segmento de datos de nivel 0
    ; Pueden usar la constante DS_RING_0_SEL definida en este archivo
		mov ax, DS_RING_0_SEL
		mov ds, ax 
		mov es, ax 
		mov gs, ax 
		mov fs, ax 
		mov ss, ax 

    ; COMPLETAR - Establecer el tope y la base de la pila
		mov esp, STACK_START
		mov ebp, STACK_START

    ; COMPLETAR - Imprimir mensaje de bienvenida - MODO PROTEGIDO
		print_text_pm start_pm_msg, start_pm_len, 0x0F, 0x2, 0x0

    ; COMPLETAR - Inicializar pantalla
		call screen_draw_layout

    ; Inicializar el directorio de paginas
		call mmu_init_kernel_dir


    ; Cargar directorio de paginas
		; shl eax, 12
		mov cr3, eax

    ; Habilitar paginacion
		mov eax, cr0
		or eax, 0x80000001 ; Set CR0.PG = 1; CR0.PE = 1
		mov cr0, eax

		; Inicializar mmu bitmaps
		call mmu_init_bitmaps

    ; Inicializar tss
		call tss_init

    ; Inicializar el scheduler
		call sched_init

    ; Inicializar las tareas
		call tasks_init

    ; COMPLETAR - Inicializar y cargar la IDT
		call idt_init
		lidt [IDT_DESC]

    ; COMPLETAR - Reiniciar y habilitar el controlador de interrupciones
		call pic_reset
		call pic_enable

		; El PIT (Programmable Interrupt Timer) corre a 1193182Hz.
    ; Cada iteracion del clock decrementa un contador interno, cuando
    ; éste llega a cero se emite la interrupción. El valor inicial es 0x0 que
    ; indica 65536, es decir 18.206 Hz
    mov ax, 2048
    out 0x40, al
    rol ax, 8
    out 0x40, al

    ; Cargar tarea inicial
		call tasks_screen_draw
		mov ax, INITIAL_TASK_SEL
		ltr ax

    ; COMPLETAR - Habilitar interrupciones
    ; NOTA: Pueden chequear que las interrupciones funcionen forzando a que se
    ;       dispare alguna excepción (lo más sencillo es usar la instrucción
    ;       `int3`)
    ;int3
		; Interrupciones se activan al cambiar a la primera tarea
		;sti

    ; Probar Sys_call
		;int 88
		;int 98

    ; Probar generar una excepción

    ; Inicializar el directorio de paginas de la tarea de prueba
		;call test

    ; Cargar directorio de paginas de la tarea
		;mov cr3, eax

		; Prueba de forzar un page-fault
		; mov eax, 0x1
		; mov [0x7000000], eax ; Pruebo escribir en area on-demand
		; mov eax, 0x2
		; mov [0x7000004], eax; Pruebo escribir en area on-demand
    ; Restaurar directorio de paginas del kernel
		;mov eax, 0x25000
		;mov cr3, eax

    ; Saltar a la primera tarea: Idle
		jmp IDLE_TASK_SEL:0x0

    ; Ciclar infinitamente 
    mov eax, 0xFFFF
    mov ebx, 0xFFFF
    mov ecx, 0xFFFF
    mov edx, 0xFFFF
    jmp $

;; -------------------------------------------------------------------------- ;;

%include "a20.asm"
