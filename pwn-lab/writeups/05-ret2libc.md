# 05-ret2libc
## 漏洞在哪
vuln函数定义了一个32字节的数组却用read读取了128字节
## 为什么能利用
程序没有win和system，我们想要拿到shell就要从libc入手，通过泄露的puts地址，减去puts的偏移，算出base，base 每次运行都不同（ASLR），
但 libc 内部每个符号到 base 的距离是固定的。 所以只要泄漏出任何一个已知符号的地址，减去它的偏移得到 base， 就能把 libc 里所有符号的真实地址算出来,然后构造ROP链
### ROP链原理：
（64位系统给函数传参数，参数不直接写在括号里，必须先放到寄存器里；rdi寄存器：传第一个参数，要执行system("/bin/sh")，就要先把"/bin/sh"的地址放到寄存器里）
1，漏洞函数vuln执行完毕，遇到ret指令。它拿走了栈顶的pop rid地址然后跳了过去；rsp指向：/bin/sh的地址;rdi里：垃圾（因为还没有放东西进去）
2，程序执行pop rdi（pop就是拿走的意思），把当前栈顶的/bin/sh地址拿了起来，塞进了rid寄存器；rsp指向：ret的地址；rdi里：/bin/sh的地址
3，pop rdi执行完了，继续执行ret，拿走ret地址,跳过去；rsp指向：system地址；rdi里：/bin/sh地址
4.刚刚跳的地方还是ret，为了让栈对齐，ret再弹一次，拿走system地址，跳到system函数；rsp指向：再向上一格（不用管了，已经执行完了）；rdi里/bin/sh地址
5，程序来到了system函数，执行"/bin/sh"
结果：弹出shell
## 构造payload
32个A→填满buf[32]8个A→盖住 saved rbp+p64(base+pop rdi的偏移）跳到pop rdi+p64(base+/bin/sh的偏移)被pop进rdi的材料+p64(0x40101a)ret的地址垫一下对齐+p64(base+system的偏移))
## 时序问题
竞态
read(0, buf, 128);read 不等发完，管道里有多少就返回多少。脚本连发两条p.sendline(payload) p.sendline(b"id")
这两条几乎同时进管道。 于是 read 那一瞬间看到的是 76 字节：

情况	read 读到什么	shell 收到什么	输出
命令没赶上	只有 73 字节	id\n	66B（有 uid）
命令赶上了	全部 76 字节	什么都没有，EOF	0B
第二种情况下，id\n 被当成溢出数据写进了栈，随后 shell 起来时 stdin 已经空了 → 立刻退出 → 0 字节输出。
修法一：
import time

p.sendline(payload)
time.sleep(0.3)          # 等它把 payload 读完、shell 起来
修法二：p.sendline(payload)
p.interactive()
interactive() 之后自己敲 id，命令是事后打进去的，不可能被提前吃掉。
## 防护为什么没起作用
程序编译时用了 -fno-stack-protector -no-pie，但 NX 是开着的。
那 NX 为什么没挡住脚本？
因为 NX 防的是「在栈上执行代码」。 而ROP一行代码都没执行——只是让程序不停地ret，跳到本来就存在的代码段里。
NX 管"能不能执行"，不管"能不能跳"。 管跳的是 CFI / CET，那个没关也绕不过去，但压根没碰到它。
这就是 ROP 存在的意义：在不执行任何新代码的前提下，拼出任意逻辑。
PIE 被 -no-pie 关掉了 → 程序自己的代码地址固定，所以 0x40101a 那条 ret 可以写死在脚本里。如果开着 PIE，它也会变，就得先泄漏程序基址。
金丝雀被 -fno-stack-protector 关掉了 → 栈上没有那个随机值，溢出时不用管它。如果开着，就必须先泄漏再原样填回（就是 04 题干的事）。
