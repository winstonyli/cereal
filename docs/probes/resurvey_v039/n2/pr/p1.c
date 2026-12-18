#include <stdlib.h>
struct S { int *a; int n; };
int f(struct S *s) {
    int *old = s->a;
    s->a = s->a + 0;
    int *nw = malloc(4 * sizeof(int));
    if (!nw) return 0;
    s->a = nw;
    return old[3];
}
int g(struct S *s) {
    int *old = s->a;
    s->a = calloc(1, sizeof(int));
    return old[3];
}
