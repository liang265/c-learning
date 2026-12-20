#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void win(void) { system("/bin/sh"); }
void hello(void) { printf("hello\n"); }
void (*callback)(void) = hello;

int main(void)
{
    setbuf(stdout, NULL);
    int op = 0, idx = 0, size = 0;
    int sz[10] = {0};
    void *p[10] = {0};
    char buf[0x1000];

    while (1) {
        printf("1 add\n2 free\n3 edit\n4 show\n5 trigger\n6 quit\n");
        scanf("%d", &op);
        if (op == 1) {
            printf("idx:"); scanf("%d", &idx);
            printf("size:"); scanf("%x", &size);
            getchar();                      /* 吃掉 scanf 留下的 '\n' */
            p[idx] = malloc(size);
            sz[idx] = size;
            printf("content:");
            read(0, buf, size + 1);         /* 洞：比申请的 size 多读 1 字节 */
            memcpy(p[idx], buf, size + 1);
        } else if (op == 2) {
            printf("idx:"); scanf("%d", &idx);
            free(p[idx]);
        } else if (op == 3) {
            printf("idx:"); scanf("%d", &idx);
            getchar();                      /* 同样，read 前吃掉 '\n' */
            printf("content:");
            read(0, buf, sz[idx] + 1);      /* 用该块自己的 size，多读 1 字节 */
            memcpy(p[idx], buf, sz[idx] + 1);
        } else if (op == 4) {
            printf("idx:"); scanf("%d", &idx);
            printf("%s", (char *)p[idx]);
        } else if (op == 5) {
            callback();
        } else if (op == 6) {
            break;
        }
    }
    return 0;
}
