// pseudo code

// SERVER
// fd = socket()
// bind(fd, address)
// listen(fd)
// while True:
//     conn_fd = accept(fd)
//     do_something_with(conn_fd)
//     close conn_fd

#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <netinet/in.h>
#include "common.h"

// Create a TCP server
static void do_something(int conn_fd);

int main(){

    // 1. Obtain a socket handle
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    // 2. Set socket options
    int val = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

    // 3. bind to an address

    // struct sockaddr_in {
    //     u_int16_t sin_family; // AF_INET
    //     u_int16_t sin_port; // port in big-endian
    //     struct in_addr sin_addr; // ipv4
    // };

    // struct in_addr{
    //     u_int32_t s_addr; // IPv4 in big-endian
    // };

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234);
    addr.sin_addr.s_addr = htonl(0);
    int rv = bind(fd, (const struct sockaddr *)&addr, sizeof(addr));

    if (rv){
        die("listen");
    };

    // 4. listen
    rv = listen(fd, SOMAXCONN);

    // 5. accept connections

    while (true){
        struct sockaddr_in client_addr = {};
        socklen_t addrlen = sizeof(client_addr);
        int conn_fd = accept(fd, (struct sockaddr *)&client_addr, &addrlen);
        if (conn_fd < 0){
            continue;
        };
        do_something(conn_fd);
        close(conn_fd);
    };
}

// 6. do something (read and write)
static void do_something(int conn_fd){
    // read
    char rbuf[64] = {};
    ssize_t n = read(conn_fd, rbuf, sizeof(rbuf)-1);
    if (n < 0){
        msg("read error");
        return;
    };
    printf("clent says: %s \n", rbuf);

    // write
    char wbuf[] = "world";
    write(conn_fd, wbuf, strlen(wbuf));
}




