[BITS 64]
section .text
global cpuid_start

cpuid_start:
	mov eax, 1
	cpuid
	mov [rdi], eax
	mov [rdi + 4], ebx
	mov [rdi + 8], ecx
	mov [rdi + 12], edx
	ret
	


