今天学了什么
nm：列出程序里所有函数的地址，配合 grep 找目标
objdump -d 看 sub $0x10,%rsp 算出 buf 大小，16+8=24
模板三行：TARGET / OFFSET / WIN

卡在哪里
mkdir ~lab 少了斜杠，在仓库里建了个叫 ~lab 的垃圾目录
WIN 前面补了零，Python 报 leading zeros

明天干什么
复习 + 继续打靶

tcache 与 fastbin 对 P 位的态度相反：tcache 不清、fastbin 清。所以 tcache 里的块永不参与合并
【2026-12-15 更正】上面这条说反了：free 进 tcache 和进 fastbin 都不清 P 位；P 位只在常规 free（进 unsorted）和 malloc_consolidate 整理时才清。
fastbin 是临时中转站：malloc(0x1000) 触发 malloc_consolidate，fastbin 被清空，块经 unsorted 落进 smallbin
prev_size 是长度不是地址：前一块块首 = 当前块首 − prev_size（0x2040 − 0x40 = 0x2000）
断点停下先看行号：b hold 对两个 hold() 都命中，我今天把观察点 2 的数据当成了观察点 1
卡点写：「我原来以为能不能合并取决于块在哪个 bin 里，其实是取决于前一块 free 时有没有清 P 位。」
