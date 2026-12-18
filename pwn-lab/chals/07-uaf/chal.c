#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void win(void)
{system("/bin/sh");}
void hello(void){printf("hello\n");}
void (*callback)(void)=hello;
int main()
{
setbuf(stdout,NULL);
int op,idx,size;
void *p[10];
char buf[256];
while(1){printf("1 add\n2 free\n3 edit\n4 trigger\n5 quit\n6 show\n");
scanf("%d",&op);
if(op==1){printf("idx:");scanf("%d",&idx);p[idx]=malloc(0x20);printf("content:");scanf("%s",buf);strcpy(p[idx],buf);}
if(op==2){printf("idx:");scanf("%d",&idx);free(p[idx]);}
if(op==3){printf("idx:");scanf("%d",&idx);printf("content:");scanf("%s",buf);
strcpy(p[idx],buf);}
if(op==4){callback();}
if(op==5){break;}
if(op==6){printf("idx:");scanf("%d",&idx);printf("%s",(char*)p[idx]);}
}
return 0;
}
