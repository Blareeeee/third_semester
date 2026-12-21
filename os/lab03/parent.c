#include "shared.h"

static int exchange(Message *m, sem_t *request, sem_t *reply, pid_t pid) {
    if (sem_post(request) || receive(reply, pid)) return -1;
    if (m->error) {
        errno = m->error;
        return -1;
    }
    return 0;
}

int main(void) {
    char *line = NULL;
    size_t cap = 0, number = 0;
    ssize_t n = getline(&line, &cap, stdin);
    if (n > 0 && line[n-1] == '\n') line[--n] = 0;
    if (n <= 0) {
        fprintf(stderr, "Missing file name\n");
        free(line);
        return 1;
    }

    char mem[64], in[80], out[80];
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts)) {
        perror("clock");
        free(line);
        return 1;
    }
    snprintf(mem, sizeof mem, "/os3_%ld_%ld", (long)getpid(), ts.tv_nsec);
    snprintf(in, sizeof in, "%s_in", mem);
    snprintf(out, sizeof out, "%s_out", mem);
    sem_t *req = SEM_FAILED, *ack = SEM_FAILED;
    Message *m = MAP_FAILED;
    pid_t pid = -1;
    int status, ok = 0;
    int fd = shm_open(mem, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0 || ftruncate(fd, sizeof *m)) goto done;
    m = mmap(NULL, sizeof *m, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (m == MAP_FAILED) goto done;
    req = sem_open(in, O_CREAT | O_EXCL, 0600, 0);
    if (req == SEM_FAILED) goto done;
    ack = sem_open(out, O_CREAT | O_EXCL, 0600, 0);
    if (ack == SEM_FAILED) goto done;
    pid = fork();
    if (pid < 0) goto done;
    if (!pid) {
        execl("./child", "child", mem, in, out, line, (char *)NULL);
        perror("exec");
        _exit(127);
    }
    if (receive(ack, pid)) goto done;
    if (m->error) {
        errno = m->error;
        goto done;
    }
    // Оба процесса уже открыли объекты
    if (shm_unlink(mem)) goto done;
    mem[0] = 0;
    if (sem_unlink(in)) goto done;
    in[0] = 0;
    if (sem_unlink(out)) goto done;
    out[0] = 0;

    while ((n = getline(&line, &cap, stdin)) >= 0) {
        number++;
        if (n && line[n-1] == '\n') --n;
        size_t pos = 0;
        do {
            size_t left = (size_t)n - pos;
            m->size = left < sizeof m->data ? left : sizeof m->data;
            memcpy(m->data, line + pos, m->size);
            pos += m->size;
            m->type = pos == (size_t)n ? LAST : MORE;
            if (exchange(m, req, ack, pid)) goto done;
        } while (pos < (size_t)n);
        if (m->rejected) {
            if (printf("Ошибка в строке %zu: ожидалась '.' или ';': ", number) < 0 ||
                fwrite(line, 1, n, stdout) != (size_t)n ||
                putchar('\n') == EOF || fflush(stdout)) goto done;
        }
    }
    if (!feof(stdin)) goto done;
    m->type = STOP;
    if (exchange(m, req, ack, pid)) goto done;
    ok = 1;

done:
    if (!ok) perror("parent");
    if (pid > 0) {
        if (!ok) kill(pid, SIGTERM);
        pid_t w;
        do w = waitpid(pid, &status, 0); while (w < 0 && errno == EINTR);
        if (w < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) ok = 0;
    }
    if (req != SEM_FAILED) {
        if (*in && sem_unlink(in)) perror("sem_unlink");
        if (sem_close(req)) perror("sem_close");
    }
    if (ack != SEM_FAILED) {
        if (*out && sem_unlink(out)) perror("sem_unlink");
        if (sem_close(ack)) perror("sem_close");
    }
    if (m != MAP_FAILED && munmap(m, sizeof *m)) perror("munmap");
    if (fd >= 0) {
        if (*mem && shm_unlink(mem)) perror("shm_unlink");
        if (close(fd)) perror("close");
    }
    free(line);
    return !ok;
}
