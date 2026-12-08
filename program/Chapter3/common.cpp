#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "common.h"


void msg(const char *m){
    fprintf(stderr, "%s\n", m);
}

void die(const char *m){
    msg(m);
    exit(1);
}
