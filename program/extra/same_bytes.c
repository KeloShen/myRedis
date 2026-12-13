// same_bytes.c
#include <stdio.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    uint8_t buf[5];
    memcpy(buf, "hello", 5);                 // 把字符串拷进 uint8_t 数组

    for (int i = 0; i < 5; i++) {
        printf("%02x ", buf[i]);             // 当数字看
    }
    printf("\n%.*s\n", 5, (const char *)buf); // 当文字看
    return 0;
}