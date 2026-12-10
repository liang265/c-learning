.intel_syntax noprefix
.global _start
.section .data
path: .asciz "/etc/hostname"
.section .text
_start:
    lea rdi,[rip+path]
    mov rax,2
    mov rsi,0
    mov rdx,0
    syscall
    mov rax,60
    mov rdi,0
    syscall
