考点：32 位 ret2text + 参数校验 + exit 刷缓冲
卡在哪：跳过去崩了，因为函数检查两个参数；参数对了还崩，因为 putchar 的输出还在缓冲区
怎么想通：32 位参数跟在返回地址后面；返回值填 exit，让它正常退出、把话说完整
系统调用：int 0x80 + eax 放功能号（11=execve），ebx 路径、ecx argv、edx envp
两段式：先用 gets 把 /bin/sh 写进 .bss，再回 main 读第二段，因为一段 payload 装不下「写字符串 + 申请表」
坏字符：gets 场景不能有 0x0a，strcpy 场景不能有 0x00。选 gadget 前先看字节
缓冲：gets 背后是 stdio，会一次吞 4KB。分次发数据必须 sleep，否则后发的被前一个进程吃掉
