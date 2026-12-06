from pwn import*
p=remote("94fd9a3e142c7383dd6defe3.tcp-ctf2.dasctf.com", 
9999,
ssl=True,
sni="94fd9a3e142c7383dd6defe3.tcp-ctf2.dasctf.com")
p.interactive()
