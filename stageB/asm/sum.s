.intel_syntax noprefix
.global _start
_start:
    xor rax,rax
    mov rbx,1
loop_start:
    add rax,rbx
    inc rbx
    cmp rbx,100
    jle loop_start
    mov rdi,rax
    mov rax,60
    syscall
