#include "contracts.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int (*Function)(int, int);

#ifdef DYNAMIC
#include <dlfcn.h>

static void *handle;
static Function functions[2];
static int current;

static int load(int id) {
    const char *path = id ? "./libsecond.so" : "./libfirst.so";
    void *next = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!next) {
        fprintf(stderr, "%s\n", dlerror());
        return -1;
    }
    dlerror();
    Function primes = (Function)dlsym(next, "prime_count");
    Function divisor = (Function)dlsym(next, "gcd");
    const char *error = dlerror();
    if (error || !primes || !divisor) {
        fprintf(stderr, "%s\n", error ? error : "Missing function");
        dlclose(next);
        return -1;
    }
    if (handle && dlclose(handle)) {
        fprintf(stderr, "%s\n", dlerror());
        dlclose(next);
        return -1;
    }
    handle = next;
    current = id;
    functions[0] = primes;
    functions[1] = divisor;
    return 0;
}
#else
static Function functions[2] = {prime_count, gcd};
#endif

static int number(char *s) {
    if (!s) return -1;
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    return errno || *end || n < 1 || n > INT_MAX ? -1 : (int)n;
}

int main(void) {
#ifdef DYNAMIC
    if (load(0)) return 1;
#endif
    char *line = NULL;
    size_t size = 0;
    const char *delim = " \t\r\n";
    while (getline(&line, &size, stdin) >= 0) {
        char *op = strtok(line, delim);
        if (!op) continue;
#ifdef DYNAMIC
        if (!strcmp(op, "0") && !strtok(NULL, delim)) {
            if (!load(1-current)) printf("Library %d\n", current + 1);
            continue;
        }
#endif
        int a = number(strtok(NULL, delim));
        int b = number(strtok(NULL, delim));
        if ((strcmp(op, "1") && strcmp(op, "2")) || a < 1 || b < 1 ||
            (*op == '1' && a > b) || strtok(NULL, delim)) {
            fprintf(stderr, "Invalid command\n");
            continue;
        }
        int result = functions[*op - '1'](a, b);
        if (result < 0) fprintf(stderr, "Calculation failed\n");
        else printf("%d\n", result);
    }
    free(line);
#ifdef DYNAMIC
    if (dlclose(handle)) {
        fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
#endif
    return ferror(stdin) ? 1 : 0;
}
