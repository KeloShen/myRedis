#ifndef COMMON_H
#define COMMON_H

void msg(const char *m);
void die(const char *m);
static int32_t read_all(int fd, char* rbuf, size_t n);
static int32_t write_all(int fd, char* wbuf, size_t n);
const size_t k_max_msg = 4096;

#endif