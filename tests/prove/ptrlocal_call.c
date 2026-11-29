/* A pointer local initialised from a call is an alias of that call's result, one allocation per call node (docs/PROVE_CALLRES_PLAN.md; first built as P1 in docs/PROVE_POINTER_LOCALS_PLAN.md). */
#include <stdlib.h>
struct N { int k; int j; };
struct C { int nn; int *nodes; };
struct N *lookup(struct C *c);
int *getbuf(struct C *c);
void touch(struct N *n);
void poke(struct C *c);

int call_field(struct C *c)
{
    struct N *d = lookup(c);
    return d->k;
}
int call_buf(struct C *c, int i)
{
#pragma cereal requires 0 <= i
    int *b = getbuf(c);
    return b[i];
}
int call_havoc(struct C *c)
{
#pragma cereal requires $len(c->nodes) >= 1
    int *b = getbuf(c);
    c->nodes[0] = 5;
    poke(c);
    return c->nodes[0];
}
int call_second(struct C *c)
{
    struct N *d = lookup(c);
    touch(d);
    return 1;
}
int call_in_loop(struct C *c, int n)
{
#pragma cereal requires 0 <= n
    int s = 0, i;
    for (i = 0; i < n; i++) {
        struct N *d = lookup(c);
        s += d->k;
    }
    return s;
}
int call_malloc(void)
{
    struct N *n = malloc(sizeof *n);
    return n->k;
}
int call_alias(struct C *c)
{
    int *b = getbuf(c);
    int *q = b;
    return q[0];
}
