#include "game.h"
#include <stdarg.h>
#include <sys/file.h>
#ifdef __linux__
#include <sys/random.h>
#endif

typedef struct {
    char name[32], secret[5];
    int count, limit, started, attempts;
} Room;

typedef struct {
    pid_t pid;
    int fd;
    Room *room;
} Player;

static Room rooms[ROOMS];
static Player players[CLIENTS];

static int send_to(Player *p, const char *text) {
    size_t n = strlen(text);
    ssize_t sent;
    do sent = write(p->fd, text, n); while (sent < 0 && errno == EINTR && running);
    return sent == (ssize_t)n;
}

static void broadcast(Room *r, const char *fmt, ...) {
    char msg[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof msg, fmt, args);
    va_end(args);
    for (Player *p = players; p < players + CLIENTS; ++p) {
        if (p->room == r && p->fd >= 0 && !send_to(p, msg)) {
            close(p->fd);
            p->fd = -1;
        }
    }
}

static void leave(Player *p) {
    Room *r = p->room;
    if (!r) return;
    p->room = NULL;
    if (--r->count == 0) *r = (Room){0};
    else broadcast(r, "LEFT %ld players=%d\n", (long)p->pid, r->count);
}

static void disconnect(Player *p) {
    leave(p);
    if (p->fd >= 0) close(p->fd);
    *p = (Player){0};
}

static Player *lookup(pid_t pid) {
    for (Player *p = players; p < players + CLIENTS; ++p) {
        if (p->pid == pid) return p;
    }
    return NULL;
}

static void connect_player(pid_t pid) {
    char path[48];
    path_for(path, pid);
    int fd = open(path, O_WRONLY | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0) return;
    struct stat s;
    if (fstat(fd, &s) || !S_ISFIFO(s.st_mode) || s.st_uid != getuid()) {
        close(fd);
        return;
    }
    unlink(path);
    Player *p = lookup(0);
    if (!p) {
        write(fd, "FULL\n", 5);
        close(fd);
        return;
    }
    *p = (Player){.pid = pid, .fd = fd};
    if (!send_to(p, "CONNECTED\n")) disconnect(p);
}

static int make_secret(char secret[5]) {
    int used[10] = {0};
    for (int i = 0; i < 4;) {
#ifdef __APPLE__
        unsigned n = arc4random_uniform(10);
#else
        unsigned char n;
        if (getrandom(&n, 1, 0) != 1) return -1;
        if (n >= 250) continue;
        n %= 10;
#endif
        if (used[n] || (!i && !n)) continue;
        used[n] = 1;
        secret[i++] = '0' + n;
    }
    secret[4] = 0;
    return 0;
}

static void join(Player *p, Room *r) {
    p->room = r;
    r->count++;
    broadcast(r, "ROOM %s %d/%d\n", r->name, r->count, r->limit);
    if (r->count == r->limit) {
        r->started = 1;
        broadcast(r, "START %s\n", r->name);
    }
}

static void guess(Player *p, const char *digits) {
    Room *r = p->room;
    if (!r || !r->started) {
        send_to(p, "WAIT\n");
        return;
    }
    if (strlen(digits) != 4 || digits[0] == '0' || strspn(digits, "0123456789") != 4) {
        send_to(p, "INVALID\n");
        return;
    }
    int bulls = 0, cows = 0;
    for (int i = 0; i < 4; ++i) {
        if (strchr(digits+i+1, digits[i])) {
            send_to(p, "INVALID\n");
            return;
        }
        if (digits[i] == r->secret[i]) ++bulls;
        else if (strchr(r->secret, digits[i])) ++cows;
    }
    r->attempts++;
    broadcast(r, "TRY %ld %s bulls=%d cows=%d\n", (long)p->pid, digits, bulls, cows);
    if (bulls == 4) {
        broadcast(r, "WIN %ld number=%s attempts=%d\n", (long)p->pid, digits, r->attempts);
        for (Player *q = players; q < players + CLIENTS; ++q) {
            if (q->room == r) q->room = NULL;
        }
        *r = (Room){0};
    }
}

static void command(Request *request) {
    if (request->pid <= 0) return;
    request->line[sizeof request->line - 1] = 0;
    char op[128], name[128], limit[128], extra;
    int n = sscanf(request->line, "%127s %127s %127s %c", op, name, limit, &extra);
    if (n < 1) return;
    Player *p = lookup(request->pid);
    if (!p) {
        if (n == 1 && !strcmp(op, "hello")) connect_player(request->pid);
        return;
    }
    if (n == 1 && !strcmp(op, "quit")) {
        disconnect(p);
    } else if (n == 1 && !strcmp(op, "leave")) {
        leave(p);
        send_to(p, "LOBBY\n");
    } else if (n == 2 && !strcmp(op, "guess")) {
        guess(p, name);
    } else if (p->room) {
        send_to(p, "IN_GAME\n");
    } else if (n == 3 && !strcmp(op, "create")) {
        if (strlen(name) >= sizeof rooms[0].name || strlen(limit) != 1 ||
            limit[0] < '2' || limit[0] > '0' + MAX_PLAYERS) {
            send_to(p, "INVALID\n");
            return;
        }
        Room *slot = NULL;
        for (Room *r = rooms; r < rooms + ROOMS; ++r) {
            if (!strcmp(name, r->name)) {
                send_to(p, "EXISTS\n");
                return;
            }
            if (!r->count && !slot) slot = r;
        }
        if (!slot || make_secret(slot->secret)) {
            send_to(p, "UNAVAILABLE\n");
            return;
        }
        strcpy(slot->name, name);
        slot->limit = limit[0] - '0';
        join(p, slot);
    } else if ((n == 2 && !strcmp(op, "join")) || (n == 1 && !strcmp(op, "find"))) {
        for (Room *r = rooms; r < rooms + ROOMS; ++r) {
            if (!r->count || r->started || r->count >= r->limit) continue;
            if (n == 1 || !strcmp(name, r->name)) {
                join(p, r);
                return;
            }
        }
        send_to(p, "NOT_FOUND\n");
    } else send_to(p, "INVALID\n");
}

int main(void) {
    if (signals()) { perror("signals"); return 1; }
    int lock = open(".", O_RDONLY | O_DIRECTORY);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB)) {
        perror("server lock");
        return 1;
    }
    if (mkfifo(LOBBY, 0600) && errno != EEXIST) { perror("mkfifo"); return 1; }
    int fd = open(LOBBY, O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
    struct stat s;
    if (fd < 0 || fstat(fd, &s) || !S_ISFIFO(s.st_mode) || s.st_uid != getuid()) {
        fprintf(stderr, "Invalid lobby FIFO\n");
        return 1;
    }
    // Держим канал открытым между подключениями
    int writer = open(LOBBY, O_WRONLY | O_NONBLOCK | O_NOFOLLOW);
    if (writer < 0) { perror("open lobby"); return 1; }
    puts("READY");
    fflush(stdout);
    Request request;
    size_t used = 0;
    int failed = 0;
    while (running) {
        for (int i = 0; i < CLIENTS; ++i) {
            if (players[i].pid && players[i].fd < 0) disconnect(&players[i]);
        }
        struct pollfd fds[CLIENTS+1] = {{fd, POLLIN, 0}};
        for (int i = 0; i < CLIENTS; ++i)
            fds[i+1].fd = players[i].pid ? players[i].fd : -1;
        int n = poll(fds, CLIENTS+1, 500);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) { perror("poll"); failed = 1; break; }
        for (int i = 0; i < CLIENTS; ++i) {
            if (fds[i+1].revents & (POLLERR | POLLHUP)) disconnect(&players[i]);
        }
        if (!(fds[0].revents & POLLIN)) continue;
        ssize_t got = read(fd, (char *)&request + used, sizeof request - used);
        if (got < 0 && (errno == EAGAIN || errno == EINTR)) continue;
        if (got <= 0) { perror("read"); failed = 1; break; }
        used += got;
        if (used == sizeof request) {
            command(&request);
            used = 0;
        }
    }
    for (int i = 0; i < CLIENTS; ++i) {
        if (players[i].pid) close(players[i].fd);
    }
    close(writer);
    close(fd);
    unlink(LOBBY);
    close(lock);
    return failed;
}
