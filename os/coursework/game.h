#ifndef GAME_H
#define GAME_H

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#elif defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#define LOBBY "game.in"
enum { CLIENTS = 64, ROOMS = 16, MAX_PLAYERS = 8 };

typedef struct {
    pid_t pid;
    char line[128];
} Request;

_Static_assert(sizeof(Request) <= PIPE_BUF, "Request too long");

static void path_for(char path[48], pid_t pid) {
    snprintf(path, 48, "game.%ld.out", (long)pid);
}

static volatile sig_atomic_t running = 1;

static void stop(int sig) {
    (void)sig;
    running = 0;
}

static int signals(void) {
    struct sigaction action = {.sa_handler = stop};
    sigemptyset(&action.sa_mask);
    return sigaction(SIGINT, &action, NULL) || sigaction(SIGTERM, &action, NULL)
        || signal(SIGPIPE, SIG_IGN) == SIG_ERR;
}
#endif
