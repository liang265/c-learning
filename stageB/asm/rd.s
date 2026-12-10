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
    mov rdi,rax
    mov rax,0
    sub rsp,0x100
    mov rsi,rsp
    mov rdx,0x100
    syscall
    mov rdx,rax
    mov rax,1
    mov rdi,1
    syscall
    mov rax,60
    mov rdi,0
    syscall
    
