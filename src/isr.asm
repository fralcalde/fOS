; ** por compatibilidad se omiten tildes **
; ==============================================================================
; System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
; ==============================================================================
;
; Definicion de rutinas de atencion de interrupciones

%include "src/print.mac"
%define CS_RING_0_SEL    (1 << 3)

%define SHARED_TICK_COUNT 0x1D000
BITS 32

; TIENEN QUE ESTAR JUNTOS!!!
sched_task_offset:     dd 0xFFFFFFFF
sched_task_selector:   dw 0xFFFF

;; PIC
extern pic_finish1

;; Sched
extern sched_next_task
extern sched_task_ended
extern kernel_exception
extern page_fault_handler

;; Tasks
extern tasks_tick
extern tasks_screen_update
extern tasks_syscall_draw
extern kb_process_scancode
extern tasks_input_process
extern syscall_topo
extern syscall_waitchar
extern syscall_getchar

;; MMU
extern mmu_malloco
extern mmu_free

;; Syscall handler
extern syscall_handler

;; Definición de MACROS
;; -------------------------------------------------------------------------- ;;

%macro ISRc 1
    push DWORD %1
    ; Stack State:
    ; [ INTERRUPT #] esp
    ; [ ERROR CODE ] esp + 0x04
    ; [ EIP        ] esp + 0x08
    ; [ CS         ] esp + 0x0c
    ; [ EFLAGS     ] esp + 0x10
    ; [ ESP        ] esp + 0x14 (if DPL(cs) == 3)
    ; [ SS         ] esp + 0x18 (if DPL(cs) == 3)

    ; GREGS
    pushad
    ; Check for privilege change before anything else.
    mov edx, [esp + (8*4 + 3*4)]

    ; SREGS
    xor eax, eax
    mov ax, ss
    push eax
    mov ax, gs
    push eax
    mov ax, fs
    push eax
    mov ax, es
    push eax
    mov ax, ds
    push eax
    mov ax, cs
    push eax

    ; CREGS
    mov eax, cr4
    push eax
    mov eax, cr3
    push eax
    mov eax, cr2
    push eax
    mov eax, cr0
    push eax

    cmp edx, CS_RING_0_SEL
    je .ring0_exception

    ; COMPLETAR (opcional):
    ;   Si caemos acá es porque una tarea causó una excepción
    ;   En lugar de frenar el sistema podríamos matar la tarea (o reiniciarla)
    ;   ¿Cómo harían eso?
    call kernel_exception
    add esp, 10*4
    popad

    xchg bx, bx
    jmp $


.ring0_exception:
    call kernel_exception
    add esp, 10*4
    popad

    xchg bx, bx
    jmp $

%endmacro

; ISR that pushes an exception code.
%macro ISRE 1
global _isr%1

_isr%1:
  ISRc %1
%endmacro

; ISR That doesn't push an exception code.
%macro ISRNE 1
global _isr%1

_isr%1:
  push DWORD 0x0
  ISRc %1
%endmacro

;; Rutina de atención de las EXCEPCIONES
;; -------------------------------------------------------------------------- ;;
ISRNE 0
ISRNE 1
ISRNE 2
ISRNE 3
ISRNE 4
ISRNE 5
ISRNE 6
ISRNE 7
ISRE 8
ISRNE 9
ISRE 10
ISRE 11
ISRE 12
ISRE 13

ISRNE 15
ISRNE 16
ISRE 17
ISRNE 18
ISRNE 19
ISRNE 20

;; Rutina de atención de Page Fault
;; -------------------------------------------------------------------------- ;;
global _isr14
_isr14:
	; Estamos en un page fault.
	pushad
	mov eax, cr2
	push eax
	call page_fault_handler
	add esp, 4 ; Desapilar lo que usamos.
	cmp eax, 0x0
	jne .fin

    .ring0_exception:
	; Si llegamos hasta aca es que cometimos un page fault fuera del area compartida.
    call kernel_exception
    jmp $

    .fin:
	popad
	add esp, 4 ; error code
	iret

;; Rutina de atención del RELOJ
;; -------------------------------------------------------------------------- ;;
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

    .fin:
    ; 3. Actualizamos las estructuras compartidas ante el tick del reloj
    call tasks_tick
    ; 4. Actualizamos la "interfaz" del sistema en pantalla
    call tasks_screen_update
    popad
    iret

;; Rutina de atención del TECLADO
;; -------------------------------------------------------------------------- ;;
global _isr33
_isr33:
    pushad
    ; 1. Le decimos al PIC que vamos a atender la interrupción
    call pic_finish1
    ; 2. Leemos la tecla desde el teclado y la procesamos
    in al, 0x60
    push eax
    call kb_process_scancode
    add esp, 4
    popad
    iret


;; Rutinas de atención de las SYSCALLS
;; -------------------------------------------------------------------------- ;;

; PushAD Order
%define offset_EAX 28
%define offset_ECX 24
%define offset_EDX 20
%define offset_EBX 16
%define offset_ESP 12
%define offset_EBP 8
%define offset_ESI 4
%define offset_EDI 0

global _isr88
; Syscall para que una tarea dibuje en su pantalla
_isr88:
  pushad
  push eax
  call tasks_syscall_draw
  add esp, 4
  popad
  iret

global _isr89
; Syscall para de-scheduling de tareas
_isr89:
	call sched_task_ended
	mov word [sched_task_selector], ax
	jmp far [sched_task_offset]
	iret

global _isr90
; Syscall malloco para alojar memoria
_isr90:	
	pushad
	push eax ; size_t bytes
	call mmu_malloco ; eax = void* mmu_malloco(size_t bytes)
	add esp, 4
	mov [esp + offset_EAX], eax ; pisar eax antiguo en la pila
	popad
	iret

global _isr91
; Syscall freeloco para desalojar memoria
_isr91:
	pushad
	push eax ; void *virt
	call mmu_free; void mmu_free(void *virt)
	add esp, 4
	popad
	iret

global _isr92
; Syscall topo returns running task_blocks
_isr92:
	pushad
	push eax ; task_block *tbs
	call syscall_topo ; void syscall_topo(task_block *tbs)
	add esp, 4
	popad
	iret

global _isr93
; Syscall getchar returns a char from keyboard input.
_isr93:
	pushad
	call syscall_waitchar ; void syscall_waitchar()

	; syscall waitchar pauses this task with state TASK_WAIT_STDIN.
	; Jump far to another task until user presses a key.
	call sched_next_task
	mov word [sched_task_selector], ax
	jmp far [sched_task_offset]

	; When a user presses a key, the task will be marked TASK_RUNNABLE.
	; The scheduler will eventually select this task again and this will be the
	; return point.
	call syscall_getchar ; eax = char syscall_getchar()
	mov [esp + offset_EAX], eax ; pisar eax antiguo en la pila
	popad
	iret

global _isr98
_isr98:
  mov eax, 0x62
  iret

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

;; Funciones Auxiliares
;; -------------------------------------------------------------------------- ;;
isrNumber:           dd 0x00000000
isrClock:            db '|/-\'
next_clock:
        pushad
        inc DWORD [isrNumber]
        mov ebx, [isrNumber]
        cmp ebx, 0x4
        jl .ok
                mov DWORD [isrNumber], 0x0
                mov ebx, 0
        .ok:
                add ebx, isrClock
                print_text_pm ebx, 1, 0x0f, 49, 79
                popad
        ret
