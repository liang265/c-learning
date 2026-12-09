.intel_syntax noprefix
.global _start

_start:
    xor  rdx, rdx               # envp = NULL
    push rdx                    # 字符串结尾的 0
    mov  rbx, 0x68732f6e69622f  # "/bin//sh"
    push rbx
    mov  rdi, rsp               # rdi → "/bin//sh"

    xor  rsi, rsi               # argv = NULL
    mov  rax, 59                # SYS_execve
    syscall
