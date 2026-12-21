#include "shared.h"
#include <stdint.h>

int main(int argc, char **argv) {
    if (argc != 5) return 1;
    int fd = shm_open(argv[1], O_RDWR, 0);
    if (fd < 0) { perror("shm_open"); return 1; }
    Message *m = mmap(NULL, sizeof *m, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (m == MAP_FAILED) { perror("mmap"); return 1; }
    sem_t *req = sem_open(argv[2], 0);
    sem_t *ack = sem_open(argv[3], 0);
    if (req == SEM_FAILED || ack == SEM_FAILED) { perror("sem_open"); return 1; }

    FILE *file = fopen(argv[4], "w");
    char *line = NULL;
    size_t used = 0, capacity = 0;
    int ok = 0;
    if (!file) m->error = errno;
    if (sem_post(ack) || !file) goto done;
    for (;;) {
        if (receive(req, 0)) { perror("request"); break; }
        if (m->type == STOP) {
            if (fclose(file)) m->error = errno;
            file = NULL;
            ok = !sem_post(ack) && !m->error;
            break;
        }
        if (m->size > sizeof m->data || used > SIZE_MAX - m->size) {
            m->error = EOVERFLOW;
        } else if (used + m->size > capacity) {
            size_t size = used + m->size;
            capacity = size > SIZE_MAX/2 ? size : size*2;
            char *p = realloc(line, capacity);
            if (!p) m->error = ENOMEM;
            else line = p;
        }
        if (!m->error) {
            if (m->size) memcpy(line + used, m->data, m->size);
            used += m->size;
            if (m->type == LAST) {
                m->rejected = !used || (line[used-1] != '.' && line[used-1] != ';');
                if (!m->rejected && (fwrite(line, 1, used, file) != used ||
                    fputc('\n', file) == EOF || fflush(file))) m->error = errno ? errno : EIO;
                used = 0;
            }
        }
        if (sem_post(ack)) { perror("reply"); break; }
        if (m->error) break;
    }
done:
    free(line);
    if (file) fclose(file);
    if (sem_close(req)) perror("sem_close");
    if (sem_close(ack)) perror("sem_close");
    if (munmap(m, sizeof *m)) perror("munmap");
    return !ok;
}
