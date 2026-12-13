// see_flags.c
#include <stdio.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

static void show(int fd) {
    char path[64], line[128];
    snprintf(path, sizeof(path), "/proc/self/fdinfo/%d", fd);
    FILE *f = fopen(path, "r");
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == 'f' && line[1] == 'l') printf("  %s", line);   // 只打印 flags 那一行
    }
    fclose(f);
}

int main(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    printf("设置前：\n");
    show(fd);
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    printf("设置后：\n");
    show(fd);
    printf("O_NONBLOCK = %o（八进制）\n", O_NONBLOCK);
    close(fd);
    return 0;
}