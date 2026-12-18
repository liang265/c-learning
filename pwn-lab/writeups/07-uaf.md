# 07-uaf

## 漏洞在哪
- 洞 1：UAF（释放后未清空指针）：`free(p[idx])` 之后没有把 `p[idx]` 置 `NULL`（`chal.c` 第 17 行），后续仍可对已释放块调用 `edit`/`show`。
- 洞 2：释放状态不检查：`free` 不做「是否已释放」检查；`edit`（第 18–19 行）和 `show`（第 22 行）也不检查下标是否已释放，允许直接读写已 free 的 chunk。配合先填满 tcache 7 个名额，可进 fastbin 用 `7→8→7` 绕过 fasttop 检查实现 double free。

## 为什么能利用
UAF 泄露 `heap_shift` → 填满 tcache 后在 fastbin 造 double free 重叠块 → 重叠块再进 tcache 并经 UAF 改 `fd`（tcache poisoning）→ 分配到 `callback` 附近写入 `win` → `trigger()` 拿 shell。

## 关键机制

### 1. 这块内存多大、长什么样
`malloc(0x20)` 实际 chunk size 是 `0x30`（`prev_size` 8B + `size` 8B + 用户区 0x20B，16 字节对齐）；`malloc` 返回用户指针 = chunk 首地址 + 0x10。
free 进 tcache 后用户区前 16 字节被复用为 `fd`（前 8 字节，加密的下一个块指针）和 `key`（后 8 字节，tcache double-free 检测用）；free 进 fastbin 只复用前 8 字节 `fd`（单链，没有 key）。

### 2. 为什么先 free 7 个再 double free
tcache 每档默认最多 7 个；这一档满了之后再 free 就进 fastbin；fastbin 只检查链表头（`fasttop`）是否等于当前释放块；`free(7); free(8); free(7)` 第二次 free(7) 时链表头是 8，所以能过；`free(7); free(7)` 第二次时头还是 7，直接被拦（tcache 未满时还会先触发 key 检测）。

### 3. safe-linking
- 存进去：`stored_fd = next ^ (fd 字段地址 >> 12)`，fd 字段地址 = 用户指针 = chunk 首 + 0x10。
- `heap_shift` 从块 0 泄露：free(0..6) 后 0 号块在 tcache 链尾，`next = NULL`，读出的就是 `fd 字段地址 >> 12`，用 `show(0)` 读出。
- 同一个 `heap_shift` 能解锁别的块，是因为这 7 个 0x30 的块都在同一页（4KB）里，`fd 字段地址 >> 12` 相同。

### 4. 最后一步写到哪
- `target` 选 `(callback - 1) & ~0xf = 0x404040`（`callback=0x404050`，往前退 0x10 到 16 字节对齐地址）。
- 原因：`tcache_get` 取出时写 `e->key = 0` 到 `e+8`；若直接选 `callback`，`target+8 = 0x404058` 是 `stdout` 的 COPY 重定位，被清零后下一次 `printf` 就 SIGSEGV。退 0x10 后 `target+8 = 0x404048`（`__dso_handle`，无害），且 `target+0x10 == callback`。
- payload 用 16 个 A 填满前 0x10 到 `callback`，再用 `p64(win)[:3]` 写低 3 字节（非 PIE 下 `win=0x401216` 高位全是 0；`strcpy` 遇 `\x00` 截断，正好由结尾的 `\x00` 补第 4 字节）。

## 利用步骤
1. `add(0..8)`：准备 9 个块，0..6 用来填 tcache，7、8 用来 fastbin dup。
2. `free(0..6)`：填满 tcache 7 个名额，迫使后续释放进 fastbin。
3. `show(0)` 泄露：块 0 在 tcache 链尾，读出加密的 NULL 即 `heap_shift`（存的是 `fd 字段地址 >> 12`）。
4. `free(7); free(8); free(7)`：进 fastbin 造 `7→8→7`，绕过 fasttop 检查。
5. 连续 7 次 `add`：把 tcache 清空（拿回 0..6 那 7 块）。
6. 连续 3 次 `add`：从 fastbin 依次取 7、8、7，得到重叠块 `p[7]` 和 `p[9]` 指向同一块。
7. `free(7); free(2)`：此时 tcache 空，释放后 tcache 链为 `p[2]（原 chunk 4）→ p[7]（原 chunk 7）`，count=2。
8. `edit(2, p64(target ^ heap_shift))` 改 `p[2]` 的 fd → `add(2)` 弹出 `p[2]`，tcache 头变为 `target` → `add(3, b'A'*16 + p64(win)[:3])` 让 malloc 返回 `target` 并写入 payload 覆盖 `callback` → `trigger()` 拿 shell。

## 脚本关键行
```python
leak = show(0)                              # UAF 读链尾 fd，得到加密的 NULL
heap_shift = u64(leak.ljust(8, b'\x00'))    # 补 8 字节 → fd 字段地址 >> 12
for i in range(7): free(i)                  # 填满 tcache
free(7); free(8); free(7)                   # fastbin dup，绕过 fasttop 检查
for i in range(7): add(i, b'x')             # 清空 tcache
add(7, b'x'); add(8, b'x'); add(9, b'x')    # 拿重叠块 7 和 9（同一块）
target = (callback - 1) & ~0xf              # 往前对齐，避开 e->key=0 写到 stdout
edit(2, p64(target ^ heap_shift))           # UAF 改 p[2] 的 fd → tcache poisoning
add(2, b'x'); add(3, b'A'*16 + p64(win)[:3])  # 第二次 malloc 落到 target 并覆盖 callback
trigger()                                   # callback() → win() → system("/bin/sh")
```

## 踩坑记录
1. 现象：`python3 07.py` 输出 ELF 信息后就卡住（没有 hex 打印），手敲 `id` 没反应 → 原因：20:00 改了 `chal.c`（补 `content:` 等）但 `chal` 还是 19:50 编译的旧二进制，脚本 `sendlineafter(b'content:')` 永远等不到 → 定位：`ls -l chal chal.c` 对比时间戳 → 重新 `gcc -g -no-pie -fno-stack-protector -o chal chal.c`。
2. 现象：重编译后脚本里的硬编码地址失效 → 原因：重编译后符号地址会变（06 时 `callback 0x404048→0x404050`、`win 0x401210→0x401230`）→ 定位：`nm chal | grep -E ' (callback|win|hello)$'` → 脚本改用 `elf.symbols['callback']` / `elf.symbols['win']` 动态取。
3. 现象：把 target 直接设成 `callback`（0x404050，16 对齐）时，`printf("content:")` 处 SIGSEGV → 原因：`tcache_get` 取块时写 `e->key=0` 到 `e+8=0x404058`，正好是 `stdout` 的 COPY 重定位，被清零后 printf 崩 → 定位：`gdb -batch -ex run -ex bt` 看到 `__vfprintf_internal(s=0x0)`，`nm -n chal` 查 0x404058 是 `stdout` → 改 `target=(callback-1)&~0xf=0x404040`。
4. 现象：`p64(win)` 只能写进前 3 字节 → 原因：`scanf("%s")` + `strcpy` 遇 `\x00` 截断（非 PIE 下 `win` 地址高位是 0）→ 解决：只发 `p64(win)[:3]`，由 `strcpy` 结尾的 `\x00` 补第 4 字节。

## 防护为什么没起作用
- `-no-pie`：关闭 PIE（位置无关可执行文件），代码段与全局变量 `callback` / `win` 地址固定，不用泄露 PIE 基址。
- `-fno-stack-protector`：关闭栈金丝雀（Canary）。本题打的是堆上的 UAF / fastbin dup / tcache poisoning 改全局函数指针，不是栈溢出，与栈保护无关。
- 漏洞本质是 UAF + fastbin dup + tcache poisoning；safe-linking 靠 `show` 泄露绕过；glibc 的 tcache key 检查靠「先填满 tcache 把释放引到 fastbin」绕过。

## 复现
```bash
cd /mnt/d/code/c/pwn-lab/solves
python3 07.py
# 出现 [*] Switching to interactive mode 后输入 id
```
预期输出：`uid=1001(sunziyi) gid=1002(sunziyi) groups=1002(sunziyi),27(sudo)` 的 shell。
