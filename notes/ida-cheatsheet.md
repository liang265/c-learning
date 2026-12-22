# IDA 常用操作 10 条

> 只记这半个月逆向实战里实际用到的操作。每条 = 干什么用 + 我哪天在哪一步用到。

1. **先解压再载入，确认文件类型**
   用 `file 文件名` 或看后缀分清 ELF（无后缀）和 PE（`.exe`）。IDA 要打开解压出来的**可执行文件**，不是 zip。
   - 用到：12-21 把 `easyre.zip` 直接拖进 IDA，hex 开头 `50 4B 03 04`（PK），函数列表为空——zip 是压缩包，不是程序。

2. **Functions 窗口双击 `main`**
   左侧 Functions 列表双击函数名跳到函数开头。
   - 用到：12-21 `easyre`、12-22 `reverse_2`，第一步都是找 `main`。

3. **双击函数名 / 被调函数，跳进实现**
   伪代码里看到 `return main_0(...)` 这种外壳时，双击 `main_0` 看真正逻辑。
   - 用到：12-22 `reverse_1`，`main` 只是 `return main_0(argc, argv, envp);`，逻辑全在 `main_0`。

4. **F5：出伪代码（Pseudocode-A）**
   把汇编变成类 C 的伪代码，先读伪代码理解逻辑；需要精确时点 `IDA View-A` 看汇编。
   - 用到：每一道题。

5. **双击全局变量，看初始值/原串**
   伪代码里的 `flag`、`Str2` 这类全局变量，双击跳到定义处看原始字符串。
   - 用到：12-22 `reverse_2` 的 `flag`（原串 `{hacking_for_fun}`）、`reverse_1` 的 `Str2`（原串后按 `'o'→'0'` 改）。

6. **找字符串/输入位置：Search → Text...（Alt+T）或 Ctrl+F**
   伪代码里找 `"input the flag"`、`"wrong flag"` 等字符串，定位判断逻辑；Ctrl+F 要先点进 Pseudocode 文字区。
   - 用到：12-20 找 `callback`；12-22 找输入提示/判断。

7. **X：查看交叉引用（谁引用了它）**
   选中函数/全局变量按 X，列出谁读它、谁写它；双击条目跳过去。
   - 用到：12-20 `callback` → 唯一的读引用 `main+207 mov rax, cs:callback`（`callback = hello` 是 `.data` 静态初始化，没有写引用）。

8. **N / 右键 Rename：重命名变量**
   给 `v3` 这类自动名改成语义名，伪代码里所有引用一起变。
   - 用到：12-20 把 `v3` 改成 `idx_copy`，看懂 `p[idx_copy] = malloc(size)`。

9. **右键 Set type：改数据类型**
   伪代码把局部变量判错时，右键变量 → Set type，改声明（如 `int op[3]` → `int op`）。
   - 用到：12-20 `op` 改成 `int op` 后，`scanf("%d", &op)` 显示正确；红字 `OVERLAPPED BYREF` 是“被取地址 + 与旧定义重叠”的提示，不是错误。

10. **按 ASCII 读数字常量**
    伪代码/汇编里的数字按 ASCII 对应到字符，才能读懂字符比较。常用：`'0'=48`、`'1'=49`、`'o'=111`、`'i'=105`、`'r'=114`。
    - 用到：12-22 `reverse_2` 的 `if (flag[i]==105 || flag[i]==114) flag[i]=49;`（`i`/`r`→`1`）；`reverse_1` 的 `if (Str2[j]==111) Str2[j]=48;`（`o`→`0`）。

## 附：踩过的坑

- 拖进 IDA 的是 zip：hex `50 4B 03 04`、函数列表空、弹窗“Cannot identify entry point”。→ 先解压。
- IDA 里 `main` 可能只是 thunk，逻辑在 `main_0`。
- Set type 右键要点到变量本身，点到 `_isoc99_scanf` 会弹出函数类型 `int64 (*)(const char *, ...)`（说明点错了）。
