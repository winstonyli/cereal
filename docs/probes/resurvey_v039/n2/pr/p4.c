#include <stdlib.h>
struct C { int *k; unsigned cap; };
int grow(struct C *c, unsigned ncap) {
    int *ok = c->k;
    unsigned ocap = c->cap;
    unsigned i;
    if (ncap == 0) return 0;
    c->k = calloc(ncap, sizeof(int));
    if (!c->k) return 0;
    c->cap = ncap;
    for (i = 0; i < ocap; i++)
        c->k[i % ncap] = ok[i % ncap];
    return 1;
}
