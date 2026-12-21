#include "game.h"

static int submit(int fd, const char *line) {
    Request msg = {.pid = getpid()};
    snprintf(msg.line, sizeof msg.line, "%s", line);
    ssize_t written;
    do written = write(fd, &msg, sizeof msg); while (written < 0 && errno == EINTR && running);
    return written == sizeof msg;
}

int main(void) {
    if (signals()) { perror("signals"); return 1; }
    char path[48];
    path_for(path, getpid());
    if (mkfifo(path, 0600)) { perror("mkfifo"); return 1; }
    int in = open(path, O_RDONLY | O_NONBLOCK);
    int out = open(LOBBY, O_WRONLY | O_NONBLOCK | O_NOFOLLOW);
    int error = 0;
    struct stat s;
    if (in < 0 || out < 0 || fstat(out, &s) || !S_ISFIFO(s.st_mode) ||
        s.st_uid != getuid() || !submit(out, "hello")) {
        fprintf(stderr, "Start ./server in this directory\n");
        error = 1;
        goto done;
    }
    setbuf(stdin, NULL);
    setbuf(stdout, NULL);
    printf("Player %ld | create NAME 2..8 | join NAME | find | guess 1234 | leave | quit\n",
           (long)getpid());
    int connected = 0;
    while (running) {
        struct pollfd fds[] = {{in, POLLIN, 0}, {connected ? STDIN_FILENO : -1, POLLIN, 0}};
        int n = poll(fds, 2, connected ? -1 : 5000);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { fprintf(stderr, "Server unavailable\n"); error = 1; break; }
        if (fds[0].revents & POLLIN) {
            char buf[1025];
            ssize_t len = read(in, buf, sizeof buf-1);
            if (len <= 0) break;
            buf[len] = 0;
            fputs(buf, stdout);
            connected = 1;
        } else if (fds[0].revents & (POLLHUP | POLLERR)) break;
        if (fds[1].revents & (POLLIN | POLLHUP)) {
            char line[130];
            if (!fgets(line, sizeof line, stdin)) break;
            size_t len = strcspn(line, "\r\n");
            if (len >= sizeof ((Request *)0)->line) {
                if (!strchr(line, '\n')) {
                    int c;
                    do c = getchar(); while (c != '\n' && c != EOF);
                }
                puts("Command too long");
                continue;
            }
            line[len] = 0;
            if (!strcmp(line, "quit")) break;
            if (!submit(out, line)) { perror("write"); error = 1; break; }
        }
    }
    submit(out, "quit");
done:
    if (in >= 0) close(in);
    if (out >= 0) close(out);
    unlink(path);
    return error;
}
