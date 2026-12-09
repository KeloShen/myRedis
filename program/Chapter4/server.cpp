#include "common.h"
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <netinet/in.h>


static void do_something();
static int32_t one_request(int conn_fd);


int main(){
    int fd = socket(AF_INET, SOCK_STREAM, 0);

    int val = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234);
    addr.sin_addr.s_addr = htonl(0);
    int rv = bind(fd, (const struct sockaddr *)&addr, sizeof(addr)); // return 0 on success, -1 on error

    if (rv){
        die("listen");
    };

    rv = listen(fd, SOMAXCONN);

    while(true){
        struct sockaddr_in client_addr = {};
        socklen_t addrlen = sizeof(client_addr);
        int conn_fd = accept(fd, (struct sockaddr *)&client_addr, &addrlen); // return a nonnegative integer for success, -1 for errors
        if (conn_fd < 0){
            continue;
        };

        // only serve one client connetion at once
        while(true){
            int32_t err = one_request(conn_fd);
            if (err){
                break;
            };
        }
        close(fd);
    };
}

static int32_t one_request(int conn_fd){
    // 4 bytes header
    char rbuf[4 + k_max_msg] = {};
    errno = 0;
    int32_t rv = read_all(conn_fd, rbuf, 4); // return 0 for success, -1 for error
    if (rv){
        msg(errno == 0 ? "EOF" : "read()error");
        return rv;
    };
    // check header 
    uint32_t len = 0;
    memcpy(&len, rbuf, 4); // assume little-endian so that len doesnt need to convert additionally
    if(len > k_max_msg){
        msg("too long");
        return -1;
    };

    // request body
    rv = read_all(conn_fd, &rbuf[4], len);
    if (rv){
        msg("read() error");
        return -1;
    };

    // do something
    printf("client says %.*s", len, &rbuf[4]);

    // reply using same protocol
    const char reply[] = "shut the fuck up";
    char wbuf[4 + sizeof(reply)] = {};
    len = (u_int32_t)strlen(reply);
    memcpy(wbuf, &len, 4);
    memcpy(&wbuf[4], reply, len);
    return write_all(conn_fd, wbuf, 4 + len);

}
