.intel_syntax noprefix
.global _start
_start:
    mov rbx,0x4b4f
    push rbx
    mov rsi,rsp
    mov rax,1
    mov rdi,1
    mov rdx,2
    syscall
    mov rax,60
    mov rdi,0
    syscall
