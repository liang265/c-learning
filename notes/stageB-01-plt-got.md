# 阶段 B 第 2 天：PLT / GOT

## 三个定义
- PLT = 过程链接表，在 .text 段，权限 R+E
- GOT = 全局偏移表，在 .data 段，权限 RW
- jmp *地址 = 跳到「那个地址里存的地址」（多一次解引用）

## 两次跳转
① backdoor 里 call system@plt（0x400590）
② .plt 里 jmp *0x601020          ← 读 GOT[system]
③ GOT[system] 里装的是：
   - 第一次调用 → 0x400596（PLT 第二行），走解析流程
   - 之后每次   → libc 里 system 的真实地址
   这叫懒绑定

## RELRO 三档
| 值 | GOT 权限 | 能覆写 |
| No RELRO | 可写 | 能 |
| Partial RELRO | 可写 | 能 |
| Full RELRO | 只读 | 不能 |

## 推论
改 GOT[system] → 所有 call system@plt 都变成跳到任意地址，
参数仍是原程序写好的。这是 GOT 覆写，前提是有任意地址写原语。
