// uaf.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    char *p = malloc(32);
    strcpy(p, "hello redis");
    free(p);                          // 归还内存，但 p 里还存着原来的地址
    printf("after free: %s\n", p);    // ❌ 访问已释放的内存（use-after-free）

    char *q = malloc(32);             // 新申请一块，很可能拿到同一块内存
    strcpy(q, "someone else");
    printf("p=%p q=%p\n", (void*)p, (void*)q);
    printf("p now: %s\n", p);         // 读到的是 q 的数据
    return 0;
}