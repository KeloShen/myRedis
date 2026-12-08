// pseudo code

// CLIENT
// fd = socket()
// connect(fd, address)
// do_something_with(fd)
// close(fd)

#include "common.h"
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>


#define INDOOR_LOOPBACK 127.0.0.1

int fd = socket(AF_INET, SOCK_STREAM, 0);
if (fd < 0){
    die("socket");
};

struct sockaddr_in addr = {};
addr.sin_family = AF_INET;
addr.port = ntohs(1234);
addr.sin_addr.s_addr = ntohl(INDOOR_LOOPBACK);
int rv = connect(fd,(const sockaddr *)&addr, sizeof(addr));
if (rv){
    die("connect");
};

char msg[] = "hello";
write(fd, msg, strlen(msg));

char rbuf[64] = {};
ssize_t n = read(fd, rbuf, sizeof(rbuf)-1);
if (n < 0){
    die("read");
};
printf("server says %s \n", rbuf);

close(fd);



