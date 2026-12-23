#ifndef COMMON_H
#define COMMON_H
#include <stdint.h>   // int32_t、uint32_t
#include <stddef.h>   // size_t
void msg(const char *m);
void die(const char *m);
int32_t read_all(int fd, char* rbuf, size_t n);
int32_t write_all(int fd, char* wbuf, size_t n);
const size_t k_max_msg = 32 << 20;

enum {
    RES_OK = 0,     // 成功
    RES_ERR = 1,    // 出错（比如不认识的命令）
    RES_NX = 2,     // key 不存在
};
#endif