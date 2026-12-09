考点：mmap 申请 RWX 内存 + memcpy 注入 + 函数指针调用
卡在哪：（写你真实的卡点，比如 mmap 六个参数看不懂）
怎么想通：把地址当函数调用 ((void(*)(void))mem)()
