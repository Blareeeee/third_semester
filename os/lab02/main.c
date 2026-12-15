#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
typedef HANDLE Thread;
#else
#include <pthread.h>
#include <time.h>
typedef pthread_t Thread;
#endif

enum { MAX_THREADS = 4096 };
typedef unsigned long long Count;
typedef struct {
    Count first, length, hits;
} Job;

// SplitMix64 по индексу координаты
static double uniform(uint64_t index) {
    uint64_t z = (index + 1) * UINT64_C(0x9e3779b97f4a7c15);
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    z ^= z >> 31;
    return (double)(z >> 11) * 0x1p-53;
}

static Count sample(Count first, Count length) {
    Count hits = 0;
    for (Count i = first; i < first + length; ++i) {
        double x = uniform(2 * i);
        double y = uniform(2 * i + 1);
        hits += (x * x + y * y <= 1.0);
    }
    return hits;
}

#ifdef _WIN32
static DWORD WINAPI worker(LPVOID arg)
#else
static void *worker(void *arg)
#endif
{
    Job *job = arg;
    job->hits = sample(job->first, job->length);
    return 0;
}

static double now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER t, freq;
    if (!QueryPerformanceFrequency(&freq) ||
        !QueryPerformanceCounter(&t)) exit(2);
    return 1000.0 * t.QuadPart / freq.QuadPart;
#else
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) exit(2);
    return 1000.0 * t.tv_sec + t.tv_nsec / 1e6;
#endif
}

static void fail(const char *op, unsigned long code) {
    fprintf(stderr, "%s failed (code %lu)\n", op, code);
    exit(2);
}

static Count parallel(Count n, unsigned p) {
    Job *jobs = calloc(p, sizeof *jobs);
    Thread *threads = calloc(p, sizeof *threads);
    if (!jobs || !threads) fail("calloc", errno);

    Count first = 0;
    for (unsigned j = 0; j < p; ++j) {
        Count length = n / p + (j < n % p);
        jobs[j] = (Job){first, length, 0};
        first += length;
    }
    // Главный поток входит в лимит
    for (unsigned j = 1; j < p; ++j) {
#ifdef _WIN32
        threads[j] = CreateThread(NULL, 0, worker, jobs + j, 0, NULL);
        if (!threads[j]) fail("CreateThread", GetLastError());
#else
        int rc = pthread_create(&threads[j], NULL, worker, jobs + j);
        if (rc) fail("pthread_create", rc);
#endif
    }
    worker(&jobs[0]);
    Count total = jobs[0].hits;
    for (unsigned j = 1; j < p; ++j) {
#ifdef _WIN32
        if (WaitForSingleObject(threads[j], INFINITE) != WAIT_OBJECT_0)
            fail("WaitForSingleObject", GetLastError());
        if (!CloseHandle(threads[j])) fail("CloseHandle", GetLastError());
#else
        int rc = pthread_join(threads[j], NULL);
        if (rc) fail("pthread_join", rc);
#endif
        total += jobs[j].hits;
    }
    free(threads);
    free(jobs);
    return total;
}

static Count number(const char *s, Count max) {
    if (!*s || s[strspn(s, "0123456789")]) return 0;
    errno = 0;
    Count v = strtoull(s, NULL, 10);
    return errno || v > max ? 0 : v;
}

int main(int argc, char **argv) {
    if (argc != 5 || strcmp(argv[3], "-t")) {
        fprintf(stderr, "Usage: %s radius samples -t threads\n", argv[0]);
        return 1;
    }
    char *end;
    errno = 0;
    double r = strtod(argv[1], &end);
    double square = 4.0 * r * r;
    if (errno || *end || !(r > 0) || !isfinite(square) || square == 0) {
        fprintf(stderr, "Invalid radius or square area\n");
        return 1;
    }
    Count n = number(argv[2], UINT64_MAX / 2);
    unsigned p = (unsigned)number(argv[4], MAX_THREADS);
    if (!n || !p || p > n) {
        fprintf(stderr, "Require samples >= threads and 1..4096 threads\n");
        return 1;
    }
    double start = now_ms();
    Count a = sample(0, n);
    double mid = now_ms();
    Count b = parallel(n, p);
    double stop = now_ms();
    printf("seq hits=%llu area=%.12g ms=%.6f\n",
           a, square * ((double)a / n), mid - start);
    printf("par threads=%u hits=%llu area=%.12g ms=%.6f\n",
           p, b, square * ((double)b / n), stop - mid);
    if (a != b) {
        fprintf(stderr, "Hit counts differ\n");
        return 2;
    }
    return 0;
}
