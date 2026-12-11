1. chunk 三段：prev_size / size / data；malloc 返回 块首+0x10
2. size = align16(申请字节+8)，最小 0x20；低 3 位是标志位，0x21 的 1 是 PREV_INUSE
3. tcache：64 个抽屉，每档最多 7 个，LIFO；counts/entries 记在 0x290 那块管理表里
4. fd 是加密的：真实指针 = 内存值 XOR (fd地址>>12)
5. fastbin 是临时中转站，一次较大的 malloc 就会把它清空倒进 smallbin
