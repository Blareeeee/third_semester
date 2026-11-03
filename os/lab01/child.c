#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
 
static int write_all(int fd, const char *p, size_t n) {
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        p += w;
        n -= (size_t)w;
    }
    return 0;
}
 
static void say(int fd, const char *s) { write_all(fd, s, strlen(s)); }
 
static void fail(const char *msg) {
    int e = errno;
    say(STDERR_FILENO, "child: ");
    say(STDERR_FILENO, msg);
    say(STDERR_FILENO, ": ");
    say(STDERR_FILENO, strerror(e));
    say(STDERR_FILENO, "\n");
    _exit(1);
}
 
static char *line = NULL;
static size_t line_len = 0, line_cap = 0;
static size_t lineno = 0;
static int err_fd = -1;
 
static void push(char c) {
    if (line_len == line_cap) {
        size_t cap = line_cap ? line_cap * 2 : 256;
        char *p = realloc(line, cap);
        if (!p) fail("realloc");
        line = p;
        line_cap = cap;
    }
    line[line_len++] = c;
}
 
static void process(void) {
    lineno++;
    int valid = line_len > 0 && (line[line_len - 1] == '.' || line[line_len - 1] == ';');
    if (valid) {
        push('\n');
        if (write_all(STDOUT_FILENO, line, line_len) < 0) fail("write(file)");
    } else {
        char num[24];
        int i = 23;
        size_t v = lineno;
        num[i] = '\0';
        do { num[--i] = (char)('0' + v % 10); v /= 10; } while (v > 0);
        if (write_all(err_fd, "Ошибка в строке ", strlen("Ошибка в строке ")) < 0 ||
            write_all(err_fd, num + i, strlen(num + i)) < 0 ||
            write_all(err_fd, ": строка должна оканчиваться на '.' или ';': \"",
                      strlen(": строка должна оканчиваться на '.' или ';': \"")) < 0 ||
            write_all(err_fd, line, line_len) < 0 ||
            write_all(err_fd, "\"\n", 2) < 0)
            fail("write(pipe2)");
    }
    line_len = 0;
}
 
int main(int argc, char **argv) {
    if (argc < 2) { say(STDERR_FILENO, "child: не передан fd pipe2\n"); return 1; }
    err_fd = 0;
    for (const char *p = argv[1]; *p >= '0' && *p <= '9'; ++p) err_fd = err_fd * 10 + (*p - '0');
    if (err_fd <= 2) { say(STDERR_FILENO, "child: некорректный fd pipe2\n"); return 1; }
 
    char buf[4096];
    for (;;) {
        ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
        if (n < 0) {
            if (errno == EINTR) continue;
            fail("read(pipe1)");
        }
        if (n == 0) break;
        for (ssize_t i = 0; i < n; ++i) {
            if (buf[i] == '\n') process();
            else push(buf[i]);
        }
    }
    if (line_len > 0) process();
 
    free(line);
    close(err_fd);
    return 0;
}