#ifndef SHARED_H
#define SHARED_H

#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { MORE, LAST, STOP };

typedef struct {
    size_t size;
    int type, error, rejected;
    char data[4096];
} Message;

static int receive(sem_t *sem, pid_t peer) {
    for (;;) {
        struct timespec until;
        if (clock_gettime(CLOCK_REALTIME, &until)) return -1;
        until.tv_sec++;
        if (sem_timedwait(sem, &until) == 0) return 0;
        if (errno == EINTR) continue;
        if (errno != ETIMEDOUT) return -1;
        if (peer == 0) {
            if (getppid() != 1) continue;
        } else {
            siginfo_t info = {0};
            if (waitid(P_PID, peer, &info, WEXITED | WNOHANG | WNOWAIT)) return -1;
            if (!info.si_pid) continue;
        }
        if (!sem_trywait(sem)) return 0;
        errno = EPIPE;
        return -1;
    }
}
#endif
