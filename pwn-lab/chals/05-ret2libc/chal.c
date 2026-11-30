#include <stdio.h>
#include <unistd.h>
void vuln(void)
{char buf[32];
read(0,buf,128);
}
int main(void)
{
setvbuf(stdout,NULL,_IONBF,0);
printf("%p\n",(void*)puts);
vuln();
return 0;

}
