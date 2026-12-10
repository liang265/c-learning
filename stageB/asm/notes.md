考点：open/read/write 三件套；去空字节（xor/mov al/push imm8）；位置无关 = 不能 rip 相对寻址
卡在哪：第一次 runner2 什么都不输出，因为 lea rdi,[rip+path] 搬走后失效
怎么想通：shellcode 会搬家，所以路径必须压在自己栈上；数据段留在原地等于没搬
新工具：objcopy 抽 .text、xxd 看字节、fold -w2 按字节切、strace 看系统调用
闭卷重写，5 错改到 1 错」
