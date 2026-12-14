#include "common.h"
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <netinet/in.h>
#include <assert.h>
#include <cstdint>
#include <vector>
#include <string>

static int32_t query(int fd, char const *text);
static int32_t send_req(int fd, const char * text, size_t n);
static int32_t read_res(int fd);

int main(){
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0){
        die("client socket");
    };

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = ntohs(1234);
    addr.sin_addr.s_addr = ntohl(INADDR_LOOPBACK);
    int rv = connect(fd, (const sockaddr*)&addr, sizeof(addr));
    if (rv){
        die("connect");
    };

    // pipeline test
    std::vector<std::string> query_list ={
        "hello1","hello2","hello3",
        // std::string(k_max_msg, 'z'),
        "hello5"
    };
    for (const std::string &s : query_list){
        if(send_req(fd, s.data(), s.size())){
            goto L_DONE;
        }
    }

    for (size_t i = 0; i < query_list.size(); ++i){
        int32_t err = read_res(fd);
        if(err){
            goto L_DONE;
        }
    }


    // int32_t err = query(fd, "hello1");
    // if (err){
    //     goto L_DONE;
    // };
    // err = query(fd, "hello2");
    // if (err){
    //     goto L_DONE;
    // };

    L_DONE:
        close(fd);
        return 0;

}


static int32_t query(int fd, char const *text){
    u_int32_t len = (u_int32_t)strlen(text);
    if (len > k_max_msg){
        msg("query overload");
        return -1;
    }

    // send request
    char wbuf[4 + k_max_msg];
    memcpy(wbuf, &len, 4);
    memcpy(&wbuf[4], text, len);
    int32_t rv = write_all(fd, wbuf, 4 + len);
    if(rv){
        msg("write error");
        return -1;
    };

    // read
    char rbuf[4 + k_max_msg + 1];
    errno = 0;
    rv = read_all(fd, rbuf, 4);
    if (rv){
        msg(errno == 0 ? "EOF" : "read() error");
        return -1;
    };

    // check header
    memcpy(&len, rbuf, 4);
    if(len > k_max_msg){
        msg("too long");
        return -1;
    };

    // body
    rv = read_all(fd, &rbuf[4], len);
    if (rv){
        msg("read() error");
        return -1;
    };

    // do something
    printf("server says %.*s\n", len, &rbuf[4]);
    return 0;
}

static int32_t read_res(int fd) {
    std::vector<char> rbuf(4);      
    errno = 0;
    int32_t err = read_all(fd, rbuf.data(), 4);
    if (err) {
        msg(errno == 0 ? "EOF" : "read() error");
        return err;
    }
    uint32_t len = 0;
    memcpy(&len, rbuf.data(), 4);
    if (len > k_max_msg) {
        msg("too long");
        return -1;
    }
    rbuf.resize(4 + len);               
    err = read_all(fd, rbuf.data() + 4, len);
    if (err) {
        msg("read() error");
        return err;
    }

    printf("len:%u data:%.*s\n", len, (int)(len < 100 ? len : 100), rbuf.data() + 4);
    return 0;
}

static int32_t send_req(int fd, const char *text, size_t len) {
    if (len > k_max_msg) {
        return -1;
    }
    std::vector<char> wbuf(4 + len);      
    uint32_t len32 = (uint32_t)len;
    memcpy(wbuf.data(), &len32, 4);
    memcpy(wbuf.data() + 4, text, len);
    return write_all(fd, wbuf.data(), wbuf.size());
}

