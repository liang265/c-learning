# 06-tcache

## 漏洞在哪
- 洞 1：`free(p[idx])` 之后没有把 `p[idx]` 置 `NULL`（`chal.c` 第 18 行），指针悬空（UAF）。
- 洞 2：`edit` 和 `show` 没有检查对应下标是否已经释放，允许直接读写已 free 的 chunk（泄露堆地址、改 tcache 的 fd）。

## 为什么能利用
UAF 泄露堆地址 → 改写 tcache 的 fd → malloc 两次（第一次拿回块 1，第二次分配到目标地址附近）→ 把 `win` 写进 `callback` → trigger 触发 `callback()` → 拿到 shell。

## 关键机制

### 1. 这块内存多大、长什么样
`malloc(0x20)` 实际拿到的 chunk size 是 `0x30`（用户区 0x20 + 头部 0x10，对齐后 0x30）。`malloc` 返回的是用户指针，即 chunk 首地址 + 0x10。释放进 tcache 后，用户区前 16 字节被复用：`+0x00` 是 `fd`（next 指针），`+0x08` 是 `key`。

### 2. tcache 的取出顺序
LIFO（后进先出）：free 插表头，malloc 从表头取。共 64 档，每档最多 7 个；按 chunk size 每 0x10 一档，从 0x20 到 0x410。

### 3. safe-linking 加密
- 存进去：`fd_stored = real_next ^ (fd_field_addr >> 12)`，其中 fd 字段地址 = chunk 首 + 0x10（就是用户指针所在位置）。
- 解出来：`real_next = fd_stored ^ (fd_field_addr >> 12)`。
- 脚本对应：单独释放块 0 时 `next = 0`，`show(0)` 读出的就是 `fd_field_addr >> 12`；脚本里 `heap_shift = u64(leak.ljust(8, b'\x00'))`。改 fd 时写 `p64(target ^ heap_shift)`，异或一次就能还原目标地址。

### 4. 拿到目标地址之后要注意什么
- `tcache_get` 会检查返回地址必须 **16 字节对齐**；
- 取出时还会执行 `e->key = 0`，写到 `e+8`。
- `callback = 0x404050` 虽然 16 对齐，但不能直接当目标：`e+8 = 0x404058` 正好是 `stdout` 的 COPY 重定位（stdout 指针在 .bss 里的副本），被清零后下一条 `printf("content:")` 就 SIGSEGV。
- 所以取 `target = (callback - 1) & ~0xf = 0x404040`：16 对齐且严格低于 callback，key 写到 `0x404048`（`__dso_handle`，无害）；payload 在偏移 +0x10 处写 `win`。
- 另外非 PIE 下 `win` 地址高字节是 `\x00`，只发 `p64(win)[:3]`，防字符串 `\x00` 截断。

## 利用步骤
1. `add(0x20, 0, 'aaa')`、`add(0x20, 1, 'aaa')`：准备同档（0x30）的两个块，确保后续 tcache 计数够两次 malloc。
2. `free(0)`：此时链上只有块 0，`next = NULL`，safe-linking 后 `fd = 块地址 >> 12`（准确说是 fd 字段地址 >> 12）。
3. `show(0)`：泄露 fd 原始字节，转成整数得到 `heap_shift`。
4. `free(1)`：链表变成 `1 → 0`，counts = 2。
5. `edit(1, p64(target ^ heap_shift))`：利用 UAF 改块 1 的 fd，把下一项伪造成 `target`（0x404040）。
6. `add(0x20, 2, ...)`：第一次 malloc 拿回块 1，tcache 头更新为伪造目标，counts 减 1。
7. `add(0x20, 3, payload)`：第二次 malloc 返回目标地址，把 payload 里的 `win` 写进 `callback`。
8. `trigger()`：菜单 4 执行 `callback()`，实际跳到 `win()` 调 `system("/bin/sh")`。

## 脚本关键行
- `return p.recvuntil(b'1 add\n')[:-6]`：读取 show 输出到下一次菜单前，切掉末尾 `1 add\n`（6 字节）拿到纯泄露字节。
- `heap_shift = u64(leak.ljust(8, b'\x00'))`：补齐 8 字节转整数，得到 `fd 字段地址 >> 12`。
- `edit(1, p64(target ^ heap_shift))`：按 safe-linking 公式写入加密后的伪造 fd。
- `add(0x20, 3, b'A' * (callback - target) + p64(win)[:3])`：第二次 malloc 落到目标附近并把 `win` 覆盖到 `callback`。
- `trigger()` + `p.interactive()`：触发调用并进入 shell。

## 踩坑记录
1. 现象：`python3 06.py` 跑到 `p.sendlineafter(b'size:', ...)` 卡死 → 原因：`printf("size:")` 没有换行，stdout 是行缓冲，提示一直攒在缓冲区没发出来 → 定位：手工跑 chal 正常、gdb 看进程卡在 scanf → 解决：`main()` 开头加 `setbuf(stdout, NULL);`。
2. 现象：投毒目标定为 `callback = 0x404050`（16 对齐）后，第二次 add 在 `printf("content:")` 处 SIGSEGV → 原因：`tcache_get` 写 `e->key = 0` 到 `e+8 = 0x404058`，正是 `stdout` 的 COPY 重定位，stdout 被清零 → 定位：`gdb -batch -ex run -ex bt` 看到 `__vfprintf_internal(s=0x0)` ← `chal.c:17`，`nm -n chal` 显示 `0x404058 B stdout@GLIBC_2.2.5` → 改 `target = (callback-1) & ~0xf = 0x404040` 后正常。
3. 现象：脚本里硬编码 `0x404048` / `0x401210`，改了 chal.c 重编译后打错地址 → 原因：重编译后符号地址变了（`callback 0x404048→0x404050`、`win 0x401210→0x401230`）→ 定位：`nm chal | grep -E ' (callback|win|hello)$'` → 改成 `elf.symbols['callback']` / `elf.symbols['win']` 动态取。
4. 现象：`p = process('./chal')` 报 `PwnlibException: './chal' does not exist` → 原因：脚本在 `solves/` 目录下跑，chal 在 `../chals/06-tcache/chal` → 定位：看报错路径 → 改路径。

## 防护为什么没起作用
- `-no-pie`：地址固定，方便直接找 `callback` 和 `win`，不随机化反而好写脚本。
- `-fno-stack-protector`：本题不是栈溢出，开不开都不影响堆 UAF 利用。
- 漏洞本质是堆 UAF + tcache poisoning，栈保护防不住；虽然有 safe-linking 和 key 检查，但程序给了 show/edit 的 UAF，可以直接泄露并绕过。

## 复现
```bash
cd /mnt/d/code/c/pwn-lab
printf 'id\nexit\n' | python3 solves/06.py
```
预期输出：拿到 `uid=1001(sunziyi) ...` 的 shell。
