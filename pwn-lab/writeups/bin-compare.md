# 三种 bin 对比表

| 项 | tcache | fastbin | unsorted bin |
|---|---|---|---|
| 进入条件（size / free 路径） | free 时该 size 档 count < 7，且 size 在 0x20–0x410 之间（按 0x10 共 64 档）；放得下就不进其他 bin | tcache 该档已满且 chunk size ≤ `global_max_fast`（默认 0x80） | tcache 满、size > 0x80 的块释放时先进 unsorted（先尝试与相邻空闲块合并；紧邻 top 则并入 top） |
| 链结构（单链/双链、表头在哪） | 单链（LIFO），表头在 `tcache_perthread_struct.entries[]`（每线程堆开头）；用户区 +0x00 存 fd，+0x08 存 key（查 double-free） | 单链（LIFO），表头在 `main_arena.fastbinsY[]`（按 size 分 ~10 档，默认只用 ≤0x80 的）；用户区 +0x00 存 fd，无 key | 双向循环链（有哨兵头，在 `main_arena.bins[]` 里）；用户区 +0x00 存 fd、+0x08 存 bk |
| fd 是否 safe-linking 加密 | 是：`stored = next ^ (fd 字段地址 >> 12)`（glibc ≥ 2.32） | 是：同公式加密（glibc ≥ 2.32） | 否：fd/bk 是原始指针，指向 arena 链表 |
| 会不会清下一块的 P 位 | 不清（下一块 P 位保持 1） | 不清（等 `malloc_consolidate` 整理时才清） | 清（free 进 unsorted 时清下一块 PREV_INUSE 并写 prev_size；紧邻 top 则并入 top 不进 unsorted） |
| 取出顺序 | LIFO：free 插表头，malloc 从表头取 | LIFO：free 插表头，malloc 从表头取 | FIFO：free 插表头，malloc 从尾部取；取出时若大小不匹配，分拣进 smallbin / largebin |
| 容量 / 档数 | 64 档（0x20–0x410 每 0x10 一档），每档最多 7 个 | 数组 10 档（0x20–0xb0），默认 `global_max_fast=0x80` 只用前 0x20–0x80 档 | 只有 1 个链表，无档位/容量限制 |
