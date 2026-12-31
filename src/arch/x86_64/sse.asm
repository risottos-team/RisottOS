[BITS 64]
section .text

global sse_enable

sse_enable:
	mov rax, cr0
	or rax, 1 << 1
	or rax, 1 << 5
	and rax, ~(1 << 2)
	and rax, ~(1 << 3)
	mov cr0, rax
	mov rax, cr4
	or rax, 1 << 9
	or rax, 1 << 10
	mov cr4, rax
	fninit
	ldmxcsr [rel mxcsr_value]
	ret


	


section .data
align 4
mxcsr_value: dd 0x1F80
