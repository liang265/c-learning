考点：gets 不检查长度，覆盖返回地址跳到 fun() 拿 shell
卡在哪：远程看不到 "please input"，recvuntil 一直等
怎么想通：远程 stdout 是全缓冲，不等提示直接发 payload
