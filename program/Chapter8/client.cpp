#include "common.h"
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <netinet/in.h>
#include <cstdint>
#include <vector>
#include <string>

static int32_t send_req(int fd, const std::vector<std::string> &cmd);
static int32_t read_res(int fd);

// Usage:
//   ./client set name Tom     send one command
//   ./client                  pipeline test: send several commands, then read all responses
int main(int argc, char **argv){
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0){
        die("client socket");
    }

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int rv = connect(fd, (const sockaddr*)&addr, sizeof(addr));
    if (rv){
        die("connect");
    }

    // each command is a list of strings
    std::vector<std::vector<std::string>> cmd_list;
    if (argc > 1){
        // argv[0] is the program name, the command starts from argv[1]
        cmd_list.push_back(std::vector<std::string>(argv + 1, argv + argc));
    } else {
        cmd_list = {
            {"get", "name"},
            {"set", "name", "Tom"},
            {"get", "name"},
            {"set", "name", "Bob"},
            {"get", "name"},
            {"del", "name"},
            {"get", "name"},
        };
    }

    int ret = 0;
    // send all requests first
    for (const std::vector<std::string> &cmd : cmd_list){
        if (send_req(fd, cmd)){
            msg("send_req() error");
            ret = 1;
            break;
        }
    }
    // then read the responses in the same order
    for (size_t i = 0; ret == 0 && i < cmd_list.size(); ++i){
        if (read_res(fd)){
            ret = 1;
        }
    }

    close(fd);
    return ret;
}

static void append_u32(std::vector<char> &buf, uint32_t n){
    const char *p = (const char *)&n;
    buf.insert(buf.end(), p, p + 4);
}

// request:
// +-----+------+------+------+------+------+-----+
// | len | nstr | len1 | str1 | len2 | str2 | ... |
// +-----+------+------+------+------+------+-----+
//   4B     4B     4B    len1    4B    len2
// `len` is the size of everything after itself
static int32_t send_req(int fd, const std::vector<std::string> &cmd){
    size_t len = 4;                 // nstr
    for (const std::string &s : cmd){
        len += 4 + s.size();        // len_i + str_i
    }
    if (len > k_max_msg){
        return -1;
    }

    std::vector<char> wbuf;
    append_u32(wbuf, (uint32_t)len);
    append_u32(wbuf, (uint32_t)cmd.size());
    for (const std::string &s : cmd){
        append_u32(wbuf, (uint32_t)s.size());
        wbuf.insert(wbuf.end(), s.begin(), s.end());
    }
    return write_all(fd, wbuf.data(), wbuf.size());
}

// response:
// +-----+--------+------+
// | len | status | data |
// +-----+--------+------+
//   4B      4B    len - 4
static int32_t read_res(int fd){
    // header
    char header[4];
    errno = 0;
    int32_t err = read_all(fd, header, 4);
    if (err){
        msg(errno == 0 ? "EOF" : "read() error");
        return err;
    }
    uint32_t len = 0;
    memcpy(&len, header, 4);
    if (len < 4 || len > 4 + k_max_msg){    // at least the status code
        msg("bad response length");
        return -1;
    }

    // body
    std::vector<char> body(len);
    err = read_all(fd, body.data(), len);
    if (err){
        msg("read() error");
        return err;
    }
    uint32_t status = 0;
    memcpy(&status, body.data(), 4);

    // print at most 100 bytes of the data
    size_t data_len = len - 4;
    printf("status:%u len:%zu data:%.*s\n", status, data_len,
           (int)(data_len < 100 ? data_len : 100), body.data() + 4);
    return 0;
}
