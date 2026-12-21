#include "contracts.h"
#include <stdlib.h>

int prime_count(int a, int b) {
    if (a < 1 || b < a) return -1;
    size_t limit = (size_t)b;
    unsigned char *composite = calloc(limit + 1, 1);
    if (!composite) return -1;
    for (size_t p = 2; p <= limit / p; ++p) {
        if (composite[p]) continue;
        for (size_t j = p * p; j <= limit; j += p) composite[j] = 1;
    }
    int count = 0;
    for (size_t i = a < 2 ? 2 : (size_t)a; i <= limit; ++i) {
        if (!composite[i]) ++count;
    }
    free(composite);
    return count;
}

int gcd(int a, int b) {
    if (a < 1 || b < 1) return -1;
    for (int d = a < b ? a : b; d > 1; --d) {
        if (a % d == 0 && b % d == 0) return d;
    }
    return 1;
}
