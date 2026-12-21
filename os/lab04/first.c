#include "contracts.h"

int prime_count(int a, int b) {
    if (a < 1 || b < a) return -1;
    int count = 0;
    for (long long n = a; n <= b; ++n) {
        if (n < 2) continue;
        long long d = 2;
        while (d < n && n % d != 0) ++d;
        if (d == n) ++count;
    }
    return count;
}

int gcd(int a, int b) {
    if (a < 1 || b < 1) return -1;
    while (b) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}
