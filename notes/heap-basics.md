# 阶段 C · 堆基础（heap-basics）

> 2026-12-11 ~ 12-15 阶段 C 硬产出。内容：chunk 结构、三个 bin 的结构图、`free`/`malloc` 的去向、12-14 变式复测的实测数据、踩过的坑。
> **说明**：本文件由 AI 按课堂记录代笔整理（2026-12-15），**不是闭卷产出**——需要自己不看文件复述一遍。

## 1. chunk 结构

64 位下一个 chunk（`malloc_chunk`）：

```
+0x00  prev_size (8)   前一块空闲时存前一块的长度（不是地址！）
+0x08  size      (8)   本块大小 | 低 3 位标志：PREV_INUSE / IS_MMAPPED / NON_MAIN_ARENA
+0x10  用户数据从这里开始 ← malloc 返回的指针
+0x10  fd (8)          空闲时：链表里下一个块（tcache / fastbin 用）
+0x18  bk (8)          空闲时：链表里上一个块（unsorted / small / large 用）
```

- `malloc(size)` 返回 **块首 + 0x10**（用户指针）；gdb 的 `bins` 打印用户指针，`heap` 打印块首（差 `0x10`）。
- 实际块大小：`align16(申请字节 + 8)`，最小 `0x20`。例：`malloc(0x20)` → `0x30`；`malloc(0x80)` → `0x90`；`malloc(0x100)` → `0x110`。
- 用户可用 = `size − 8`（`prev_size` 借用前一块的数据区，不是 `size − 16`）。
- `size` 低 3 位：bit0 = `PREV_INUSE`（P 位，1 = 前一块在用，0 = 前一块空闲）；bit1 = `IS_MMAPPED`；bit2 = `NON_MAIN_ARENA`。真实大小恒为 16 的倍数（看到 `0x21` 就是 size 0x20、P=1）。
- `prev_size` 是**长度**：前一块块首 = 当前块首 − `prev_size`。

## 2. 三张图

### 2.1 tcache（线程缓存）

```
tcache_perthread_struct   ← 堆第一块（chunk 大小 0x290，本身也占一块）
│
├─ counts[64]   每档已缓存的块数，上限 7（mp_.tcache_count）
│
└─ entries[64]  每档链头指针
      │
      └─→ [chunk A] → [chunk B] → [chunk C] → NULL
           （单链表，通过 fd 链接；LIFO，后进先出）
```

- 下标：`idx = (size − 0x20) / 0x10`；共 64 档（size `0x20` ~ `0x410`）。
- 每档最多 **7** 个；第 8 个按大小走别的路。
- 内存里的 `fd` 是 **safe-linking 加密**的：`真实指针 = fd 值 XOR (fd 字段地址 >> 12)`（解出来 `0x555555559` 这种残缺值就是 NULL）。
- 块里还有 `key` 字段，用来查 double free：`free(): double free detected in tcache 2`。
- **free 进 tcache 不清后向邻居的 P 位**（不做合并准备）→ tcache 里的块永不参与合并。

### 2.2 fastbin

```
main_arena
│
├─ fastbins[10]   下标 0..9，对应 size 0x20,0x30,...,0xb0（每档 16 字节）
│                  fastbin_index(size) = (size >> 4) − 2
│                  global_max_fast 默认 0x80 → 只有 0x20..0x80 这 7 档会被用到
│
└─→ [chunk X] → [chunk Y] → NULL
      （单链表，通过 fd 链接；LIFO）
```

- `free` 进 fastbin **也不清**后向邻居的 P 位 → 相邻块不会自动合并（紧邻 top 也不合并）；只有 `malloc_consolidate`（大申请如 `malloc(0x1000)` 触发）才把 fastbin 清空、合并、倒进 unsorted → 再分拣到 smallbin/largebin。
- 整理时才会去动 P 位 / prev_size：块被取出放 unsorted 时，把后一块的 P 位清 0、写上 prev_size。

### 2.3 unsorted bin

```
main_arena
│
└─ bins[0]（unsorted bin 的头部/哨兵，地址 main_arena+96，在 libc 里如 0x7ffff7e03b20）
      ↓
   [unsorted bin head] ←→ [chunk A] ←→ [chunk B] ←→ ... ←→ 回到 head
        （双向循环链表，fd/bk；单块时 fd = bk = 头自己）
```

- free 时**头插**（挂在 `bins[0]` 后面第一个）；`malloc` 从**尾部（bk 侧）取**最早进来的那个 → 取出顺序是 FIFO。
- 这是**中转站**：大小正好合适就取走；不合适就被分拣到 smallbin / largebin。
- 紧邻 top 的块 free 时不进 unsorted，直接并进 top。

### 2.4 top chunk / smallbin / largebin（补）

- top chunk：堆顶最后那块，地址最大；可被切分。
- smallbin：size < 0x400（64 位）的小块，双向循环链；largebin：其余，双向循环链、内部按大小排序。
- 大块（>0x80）free：`nextchunk == top` → 并进 top；否则按 P 位向前/向后合并后进 unsorted。

## 3. 一次 free(p) 之后 chunk 去了哪

```
free(p)
  │
  ├─ tcache 这一档没满（count < 7，且 size ≤ 0x410）？
  │      └─ 是 → 进 tcache（头插）。完。不清 P 位。
  │
  ├─ 否 → size ≤ global_max_fast (0x80)？
  │      └─ 是 → 进 fastbin（头插）。完。不清 P 位。
  │
  └─ 否（size > 0x80）
         ├─ nextchunk == top？
         │      └─ 是 → 与 top 合并成新的 top。
         └─ 否 → 看相邻块：
                  · 向后：next 的再后一块的 P 位 = 0 → next 空闲 → 合并 next 并 unlink
                  · 向前：p 自己的 P 位 = 0 → 前一块空闲 → 合并前一块并 unlink
                  → 合并后的块挂到 unsorted 头部
```

- 「向后看」判断依据是**后一块的后一块**的 `PREV_INUSE` 位；「向前看」是 **p 自己的 P 位**——同一枚 P 位的两个方向。
- 常规 free（进 unsorted 那条路）会把后向邻居的 P 位清 0 并写 prev_size。

## 4. malloc 查找顺序

```
tcache（精确 size 档，≤7 个）
  → fastbin（精确 size，≤0x80）
    → smallbin（精确 size）
      → unsorted（扫描、边分拣到 small/large；正好合适就取走）
        → largebin
          → top（够大就切）
            → 向系统要（sbrk / mmap）
```

- unsorted 是**第 4 站**，不是第 2 站。
- 切块：余块大小 = 原 size − 取走的 size，余块回 unsorted。例：`0x110` 里切 `0x90` → 余 `0x80`（`0x110 − 0x90 = 0x80`，不是 `0x20`）。
- 实拍（12-14）：`malloc(0x100)` 后 `{r} → 0x...9900`，`tcache 0x110 [6]`（7→6），unsorted 没动 → tcache 优先；改 `malloc(0x80)` 后 `{r} → 0x...9a10`，unsorted 剩 `0x...9a90`（= `0x9a00 + 0x90`）→ 切块发生。

## 5. 12-14 变式复测实测记录（`~/lab/stageC/retest1.c`）

| 实验 | 预测 | 实测 |
|---|---|---|
| 8 × `malloc(0x20)` 全 free（size `0x30`） | unsorted（错） | tcache 0x30 [7]；`fastbins 0x30: 0x...93e0`；unsorted 空 |
| 8 × `malloc(0x100)` 全 free（size `0x110`） | unsorted 有（错） | tcache 0x110 [7]；unsorted 空（第 8 个紧邻 top → 并入 top） |
| 9 × `malloc(0x100)` 全 free | — | tcache 0x110 [7]；unsorted 仍空（第 9 个把刚进 unsorted 的第 8 个也吞进 top） |
| 9 个，只 free 前 8 个（第 9 个守卫） | unsorted 有、0x7f（对） | `unsortedbin all: 0x...9a00 → 0x7ffff7e03b20 (main_arena+96) ← 0x...9a00` |
| 上一步后 `malloc(0x100)` | — | 从 tcache 取（7→6），unsorted 不动 |
| `malloc(0x80)` | — | `{r} → 0x...9a10`，unsorted 剩 `0x...9a90` = `0x9a00 + 0x90` |

历史对照（12-13，`abr1.c` / `abr2.c`）：A/B 相邻各 `malloc(0x30)`（size 0x40），`free(A); free(B); malloc(0x1000)`：
- `abr1`（tcache 0x40 档剩 1 空位）：A 进 tcache、B 进 fastbin；整理后 smallbin 0x40 只有 B（不合并），R 的 P=0、prev_size=0x40。
- `abr2`（tcache 0x40 档一开始就满 7）：A、B 都进 fastbin；整理后 smallbin 0x80 = A 的块首（A+B 合并）。

## 6. 踩过的坑（都真实发生过）

1. `b free(p[7])` → `Function "free(p[7])" not defined.`：gdb 断点参数只能是函数名或 `文件:行号`，不能是表达式。
2. `ignore 1 7` 报错——还没设 1 号断点。
3. 断点停在**该行执行之前**：想观察 `free(p)` 的结果要断在**下一行**（如 `return 0;`），否则看到旧状态（`{r} ← 0`）。
4. `0x110 − 0x90` 算成 `0x20`；正确是 `0x80`。
5. `malloc` 查找顺序只答出「tcache → unsorted」，漏了 fastbin、smallbin。
6. safe-linking：`真实指针 = fd 值 XOR (fd 字段地址 >> 12)`；用 `0x55500000c7f9 ^ (0x5555555592d0 >> 12)` 验出 `0x5555555592a0`。
7. **（12-15 更正）fastbin free 也不清 P 位**——只有常规 free（进 unsorted）和 `malloc_consolidate` 整理时才会清；早先记成「fastbin 清 P 位」是错的。
8. tcache 路径不清 P 位 → tcache 里的块永不参与合并。

## 7. 下一步

- 闭卷：三张图 + 「一次 free 之后 chunk 去了哪」（12-14/12-15 已通过；图要改三处：fastbins 数组是 `[10]` 不是 `[4]`；删掉「fastbin 紧邻 top 也合并」；tcache 补 safe-linking + key）。
- 学期内不写堆利用代码；寒假 W1 才动手。
