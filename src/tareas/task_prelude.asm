
; ==============================================================================
; TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
; ==============================================================================

extern task

BITS 32
_start:
	call task
	int 89
