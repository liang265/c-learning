#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include "shellcode.h"
int main(void)
{
void *mem=mmap(NULL,4096,PROT_READ|PROT_WRITE|PROT_EXEC,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
memcpy(mem,orw2_bin,orw2_bin_len);
((void(*)(void))mem)();
return 0;
}
