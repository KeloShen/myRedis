#include <stdio.h>
#include <stdint.h>
#include <arpa/inet.h>

int main(void) {
    uint16_t x = 0x0304;
    unsigned char *p = (unsigned char *)&x;   // 把 x 当成一串字节来看
    
    printf("x = 0x%04x\n", x);
    printf("第一个字节 p[0] = %02x\n", p[0]);
    printf("第二个字节 p[1] = %02x\n", p[1]);
    // x = htons(x);
    // printf("x = 0x%04x\n", x);
    // printf("第一个字节 p[0] = %02x\n", p[0]);
    // printf("第二个字节 p[1] = %02x\n", p[1]);
    return 0;
}