#define _GNU_SOURCE
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
 
#define NAME_MAX_LEN 4096
 
static int p2_read = -1; // pipe2 чтение ошибок от child
 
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
 
// Сообщение в stderr
static void report(const char *msg) {
    int e = errno;
    say(STDERR_FILENO, msg);
    say(STDERR_FILENO, ": ");
    say(STDERR_FILENO, strerror(e));
    say(STDERR_FILENO, "\n");
}
 
static void die(const char *msg) {
    report(msg);
    exit(1);
}
 
// Забрать порцию ошибок из pipe2 и вывести в stdout
static void drain_errors(void) {
    char b[4096];
    ssize_t n = read(p2_read, b, sizeof b);
    if (n > 0) {
        if (write_all(STDOUT_FILENO, b, (size_t)n) < 0) report("write(stdout)");
    } else if (n == 0) {
        close(p2_read);
        p2_read = -1;
    } else if (errno != EINTR) {
        report("read(pipe2)");
        close(p2_read);
        p2_read = -1;
    }
}
 
// Запись в неблокирующий pipe1
static int send_to_child(int fd, const char *p, size_t n) {
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w > 0) {
            p += w;
            n -= (size_t)w;
        } else if (w < 0 && errno == EINTR) {
            continue;
        } else if (w < 0 && errno == EAGAIN) {
            struct pollfd pf[2] = {{fd, POLLOUT, 0}, {p2_read, POLLIN, 0}};
            if (poll(pf, 2, -1) < 0 && errno != EINTR) return -1;
            if (p2_read >= 0 && (pf[1].revents & (POLLIN | POLLHUP))) drain_errors();
        } else {
            return -1;
        }
    }
    return 0;
}
 
int main(void) {
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) die("signal");
 
    // 1. Первая строка — имя файла
    char name[NAME_MAX_LEN];
    size_t len = 0;
    for (;;) {
        char c;
        ssize_t r = read(STDIN_FILENO, &c, 1);
        if (r < 0) {
            if (errno == EINTR) continue;
            die("read(stdin)");
        }
        if (r == 0 || c == '\n') break;
        if (len + 1 >= sizeof name) {
            say(STDERR_FILENO, "Ошибка: слишком длинное имя файла\n");
            return 1;
        }
        name[len++] = c;
    }
    name[len] = '\0';
    if (len == 0) {
        say(STDERR_FILENO, "Ошибка: не задано имя файла\n");
        return 1;
    }
 
    int file = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (file < 0) die("open(file)");
 
    // 2. Каналы
    int pipe1[2], pipe2[2];
    if (pipe(pipe1) < 0) die("pipe(pipe1)");
    if (pipe(pipe2) < 0) die("pipe(pipe2)");
 
    // 3. Дочерний процесс
    pid_t pid = fork();
    if (pid < 0) die("fork");
    if (pid == 0) {
        if (dup2(pipe1[0], STDIN_FILENO) < 0) { report("dup2(stdin)"); _exit(1); }
        if (dup2(file, STDOUT_FILENO) < 0) { report("dup2(stdout)"); _exit(1); }
        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(file);
        // номер fd для pipe2 передаём аргументом
        char fdstr[16];
        int v = pipe2[1], i = 15;
        fdstr[i] = '\0';
        do { fdstr[--i] = (char)('0' + v % 10); v /= 10; } while (v > 0);
        execl("./child", "child", fdstr + i, (char *)NULL);
        report("execl(./child)");
        _exit(127);
    }
 
    // 4. Родитель
    close(pipe1[0]);
    close(pipe2[1]);
    close(file);
    p2_read = pipe2[0];
    int p1_write = pipe1[1];
    int fl = fcntl(p1_write, F_GETFL);
    if (fl < 0 || fcntl(p1_write, F_SETFL, fl | O_NONBLOCK) < 0) report("fcntl(pipe1)");
 
    int stdin_open = 1;
    char buf[4096];
    while (p2_read >= 0) {
        struct pollfd pf[2] = {{stdin_open ? STDIN_FILENO : -1, POLLIN, 0}, {p2_read, POLLIN, 0}};
        if (poll(pf, 2, -1) < 0) {
            if (errno == EINTR) continue;
            report("poll");
            break;
        }
        if (stdin_open && (pf[0].revents & (POLLIN | POLLHUP | POLLERR))) {
            ssize_t n = read(STDIN_FILENO, buf, sizeof buf);
            if (n > 0) {
                if (send_to_child(p1_write, buf, (size_t)n) < 0) {
                    report("write(pipe1)");
                    stdin_open = 0;
                }
            } else if (n == 0) {
                stdin_open = 0;
            } else if (errno != EINTR) {
                report("read(stdin)");
                stdin_open = 0;
            }
            if (!stdin_open) close(p1_write); // EOF для child
        }
        if (p2_read >= 0 && (pf[1].revents & (POLLIN | POLLHUP | POLLERR))) drain_errors();
    }
    if (stdin_open) close(p1_write);
 
    // 5. Ждём child и проверяем, как он завершился
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) { report("waitpid"); return 1; }
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
        say(STDERR_FILENO, "Ошибка: child завершился с ненулевым кодом\n");
        return 1;
    }
    if (WIFSIGNALED(status)) {
        say(STDERR_FILENO, "Ошибка: child убит сигналом\n");
        return 1;
    }
    return 0;
}