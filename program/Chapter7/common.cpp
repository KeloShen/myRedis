#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <errno.h>
#include <unistd.h>
#include <assert.h>
#include <stdint.h>   // int32_t、uint32_t
#include <stddef.h>   // size_t
#include "common.h"


void msg(const char *m){
    fprintf(stderr, "%s\n", m);
}

void die(const char *m){
    msg(m);
    exit(1);
}


int32_t read_all(int fd, char* rbuf, size_t n){
    while (n > 0){
        ssize_t rv = read(fd, rbuf, n);
        if (rv <= 0){
            return -1; // error or unexpected EOF
        };
        assert((size_t)rv <= n);
        n -= (size_t)rv;
        rbuf += rv;
    };
    return 0;
}

int32_t write_all(int fd, char* wbuf, size_t n){
    while(n > 0){
        ssize_t rv = write(fd, wbuf, n);
        if (rv <= 0){
            return -1; // error
        }
        assert((size_t)rv <= n);
        n -= (size_t)rv;
        wbuf += rv;
    }
    return 0;
}