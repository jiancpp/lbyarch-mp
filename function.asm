section .text
bits 64
default rel

global asmhello

asmhello:
	add rdx, r8				; rdx - 2nd param, r8 - 3rd param
	mov [rcx], rdx			; rcx - 1st param

	ret