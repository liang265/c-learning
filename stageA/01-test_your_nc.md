# 01 test_your_nc

## 考点
**程序本身已经给了 shell，不需要构造 payload。** 连上去、拿 flag、走人。

## 卡在哪
在 shell 里敲 `exit()`，得到：

```
$ exit()
/bin/sh: 1: Syntax error: Bad function name
```

**`exit` 是 shell 的命令，不带括号。** 括号是 Python / C 的语法。

## 怎么想通
**看提示符决定用哪套语言：**

| 提示符 | 在和谁说话 | 语法 |
|---|---|---|
| `sunziyi@localhost:~$` | bash | `exit`、`ls -la` |
| `>>>` | Python | `exit()`、`len(x)` |
| `(gdb)` | gdb | `quit`、`break` |

**退出用 `exit` 或 `Ctrl+D`。**

## 远程连接的四件套
```python
p = remote(HOST, 9999, ssl=True, sni=HOST)
```

| 参数 | 意思 |
|---|---|
| `HOST` | 靶机域名（每次启动都不一样） |
| `9999` | 端口 |
| `ssl=True` | **这题套了 TLS 加密**，不加会卡住 |
| `sni=` | 证书里的主机名，服务器靠它挑证书 |

本地 `process('./chal')` 和远程 `remote(...)` **后面的代码完全通用**，只是换一行。

## payload
```python
from pwn import *
HOST = "平台给的地址"
p = remote(HOST, 9999, ssl=True, sni=HOST)
p.interactive()
```

## 为什么这题不用算偏移
| | 这题 | 01–05 自建题 |
|---|---|---|
| 正常路径上有 flag 吗 | **有** | 没有 |
| 脚本做了什么 | 只连接 | 破坏程序 |

**比喻：房门没锁，直接推门；自建题是要橇锁。**

## 一句话记法
> **先看有没有捷径，再想怎么打。** 有现成 shell 就别写 payload。
