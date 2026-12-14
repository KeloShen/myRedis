#include "common.h"
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <netinet/in.h>
#include <cstdint>
#include <fcntl.h>
#include <vector>
#include <poll.h>
#include <assert.h>


// Pseudo Code

// while running:
// want_read = [...] # socket fds
// want_write = [...] # socket fds
// can_read, can_write = wait_for_readiness(want_read, want_write) # blocks!
// for fd in can_read:
// data = read_nb(fd) # non-blocking, only consume from the buffer
// handle_data(fd, data) # application logic without IO
// for fd in can_write:
// data = pending_data(fd) # produced by the application
// n = write_nb(fd, data) # non-blocking, only append to the buffer
// data_written(fd, n) # n <= len(data), limited by the available space

static void fd_set_nb(int fd);
static struct Conn* handle_accept(int fd);
static void handle_read(Conn* conn);
static void handle_write(Conn* conn);
static void buf_append(std::vector<uint8_t> &buf, const u_int8_t* data, size_t len);
static void buf_consume(std::vector<uint8_t> &buf, size_t n);
static bool try_one_request(Conn* conn);



struct Conn{
    int fd = -1;

    bool want_read = false;
    bool want_write = false;
    bool want_close = false;

    std::vector<u_int8_t> incoming;
    std::vector<u_int8_t> outgoing;
};

int main(){
    // 1. Create listening socket
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234);
    addr.sin_addr.s_addr = htonl(0);
    int rv = bind(fd, (const struct sockaddr *)&addr, sizeof(addr)); // return 0 on success, -1 on error

    if (rv){
        die("listen");
    };

    rv = listen(fd, SOMAXCONN);

    // set listening fd to non-blocking
    fd_set_nb(fd);

    // 2. Construct Conn struct and fd list for poll()

    std::vector<Conn *> fd2conn;
    std::vector<struct pollfd> poll_args;

    // struct pollfd {
    //     int   fd;         /* file descriptor */
    //     short events;     /* requested events */
    //     short revents;    /* returned events */
    // };

    while(true){
        // prepare the arguments for poll()
        poll_args.clear();

        // put the listening socket in the first position
        struct pollfd listening_pfd = {fd, POLLIN, 0};
        poll_args.push_back(listening_pfd);

        // rest are connection sockets
        for (Conn* conn : fd2conn){
            if(!conn){
                continue;
            }
            struct pollfd pfd = {conn->fd, POLLERR, 0};
            // poll() flags from application's intent

            // care about this socket's read and error situations
            if (conn->want_read){
                pfd.events |= POLLIN;
            }
            // care about this socket's write and error situations
            if (conn->want_write){
                pfd.events |= POLLOUT;
            }
            poll_args.push_back(pfd);
        }

        // 3. Call the poll()
        // wait for readiness
        int rv = poll(poll_args.data(), (nfds_t)poll_args.size(), -1);
        // poll is the only blocking syscall, it may be interrupted and return -1. It can be accepted.
        if(rv < 0 && errno == EINTR){
            continue;
        }
        if(rv < 0){
            die("poll");
        }

        // 4. Accept new connection sockets
        if (poll_args[0].revents){
            if (Conn *conn = handle_accept(fd)){
                // put it into map
                if(fd2conn.size() <= (size_t)conn->fd){
                    fd2conn.resize(conn->fd + 1);
                }
                fd2conn[conn->fd] = conn;
            }
        }
        // 5. Invoke application callbacks
        for(size_t i = 1; i < poll_args.size(); ++i){
            uint32_t ready = poll_args[i].revents;
            Conn* conn = fd2conn[poll_args[i].fd];

            if(ready & POLLIN){
                handle_read(conn);
            }
            if(ready & POLLOUT){
                handle_write(conn);
            }

            // 6. Terminate connections
            if(ready & POLLERR || conn->want_close){
                (void)close(conn->fd);
                fd2conn[conn->fd] = NULL;
                delete conn;
            }
        }

    }

    return 0;
}

static void fd_set_nb(int fd) {
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
}

static Conn* handle_accept(int fd){
    // accept
    struct sockaddr_in client_addr = {};
    socklen_t socklen = sizeof(client_addr);
    int connfd = accept(fd, (struct sockaddr *)&client_addr, &socklen);
    if (connfd < 0){
        return NULL;
    }
    // set the new connection fd to nonblocking mode
    fd_set_nb(connfd);
    // create a new struct Conn
    Conn* conn = new Conn();
    conn->fd = connfd;
    conn->want_read = true; //read its first request
    return conn;
}

static void handle_read(Conn* conn){
    // 1. Do non-blocking read
    u_int8_t buf[64*1024];
    ssize_t rv = read(conn->fd, buf, sizeof(buf));
    if (rv <= 0){ // handle IO error(rv < 0) or EOF(rv == 0)
        conn->want_close = true;
        return;
    }

    // 2. Add new data into 'Conn::incoming' buffer
    buf_append(conn->incoming, buf, (size_t)rv);

    // 3. Try to parse the accumulated buffer
    // 4. Process the parsed message
    // 5. Remove the message from 'Conn::incoming'

    // Pipeline test
    while(try_one_request(conn)){};

    if(conn->outgoing.size() > 0){
        conn->want_write = true;
        conn->want_read = false;
        // The socket is likely ready to write in a request-response protocol,
        // try to write it without waiting for the next iteration.
        return handle_write(conn); // optimization
    }
}

static void handle_write(Conn* conn){
    assert (conn->outgoing.size() > 0);
    ssize_t rv = write(conn->fd, conn->outgoing.data(), conn->outgoing.size());
    if (rv < 0 && errno == EAGAIN){
        return ;// actually not ready
    }
    if (rv < 0){
        conn->want_close = true;
        return ;
    }

    buf_consume(conn->outgoing,(size_t)rv);

    if (conn->outgoing.size() == 0){
        conn->want_write = false;
        conn->want_read = true;
    }

}

static void buf_append(std::vector<uint8_t> &buf, const u_int8_t* data, size_t len){
    buf.insert(buf.end(), data, data+len);
}

static void buf_consume(std::vector<uint8_t> &buf, size_t n ){
    buf.erase(buf.begin(), buf.begin()+n);
}

// process 1 request if there is enough data
static bool try_one_request(Conn* conn){
    // 4. Try to parse the accumulated buffer   
    // Protocol: message header
    if(conn->incoming.size() < 4){
        return false; // want to continue reading
    }
    u_int32_t len = 0;
    memcpy(&len, conn->incoming.data(), 4);
    if (len > k_max_msg){ // protocol error
        conn->want_close = true;
        return false; // want close
    }
    // Protocol: message body
    if (4 + len > conn->incoming.size()){
        return false; // want read
    }

    // 4. Process the parsed message
    const u_int8_t *request = &conn->incoming[4];
    // ...
    // generate response (echo)
    buf_append(conn->outgoing, (const u_int8_t*)&len, 4);
    buf_append(conn->outgoing, request, len);

    // 5. Remove the message from 'Conn::incoming'
    buf_consume(conn->incoming, 4+len);
    return true;
}