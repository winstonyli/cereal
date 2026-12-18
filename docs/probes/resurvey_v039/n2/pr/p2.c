#include <stdlib.h>
struct S { int *a; int n; };
int f(struct S *s) {
    int *old = s->a;
    s->a = calloc(1, sizeof(int));
    if (!s->a) return 0;
    s->a[0] = 5;
    return old[0];
}
int h(struct S *s) {
    int *old = s->a;
    int *nw = calloc(1, sizeof(int));
    if (!nw) return 0;
    s->a = nw;
    return old[0] + s->a[0];
}
