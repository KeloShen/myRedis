// fnptr.c
#include <stdio.h>

void on_data(int fd) { printf("on_data: fd = %d\n", fd); }
void on_close(int fd) { printf("on_close: fd = %d\n", fd); }

int main(void) {
    void (*cb)(int);                       // 声明一个函数指针变量
    printf("on_data 的地址:  %p\n", (void *)on_data);
    printf("on_close 的地址: %p\n", (void *)on_close);

    cb = on_data;                          // 让 cb 指向 on_data
    cb(4);
    cb = on_close;                         // 换成指向 on_close
    cb(4);
    return 0;
}