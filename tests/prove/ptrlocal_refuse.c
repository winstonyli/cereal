/* What a pointer local may not be (docs/PROVE_POINTER_LOCALS_PLAN.md, P1): each is refused with the reason or, where a later plan built it (call_deref, call_nested, self_call: docs/PROVE_CALLRES_PLAN.md), translates; the proof does not guess.  G1a (docs/PROVE_POINTEE_G1A_PLAN.md) lifted the offset, increment and reassignment shapes: they now translate and are checked, and two allocations still refuse. */
struct N { int d; };
int *gp;
int *pick(int *a);
int *pair(int *a, int *b);

int reassigned(int *a, int *b)
{
    int *q = a;
    q = b;
    return q[0];
}
int cursor(int *p)
{
    int *q = p;
    q++;
    return q[0];
}
int addr_taken(int *p)
{
    int *q = p;
    int **r = &q;
    return q[0];
}
int var_offset(int *p, int i)
{
    int *q = p + i;
    return q[0];
}
int const_offset(int *p)
{
    int *q = p + 1;
    return q[0];
}
int no_init(int *p)
{
    int *q;
    q = p;
    return q[0];
}
int null_init(void)
{
    int *q = 0;
    return 1;
}
int null_init_used(void)
{
    int *q = 0;
    return q[0];
}
int global_init(void)
{
    int *q = gp;
    return q[0];
}
int phi(int c, int *a, int *b)
{
    int *q = c ? a : b;
    return q[0];
}
int self_ref(void)
{
    int *p = p;
    return p[0];
}
int cast_view(int *p)
{
    char *q = (char *)p;
    return q[0];
}
int call_deref(int *a)
{
    return pick(a)[0];
}
int call_nested(int *a)
{
    int *q = pair(pick(a), a);
    return q[0];
}
int goto_skip(int *a, int c)
{
    if (c)
        goto L;
    {
        int *q = a;
        return q[0];
    }
L:
    return 0;
}
int case_skip(int *a, int k)
{
    switch (k) {
    case 0:;
        int *q = a;
        return q[0];
    case 1:
        return q[5];
    }
    return 0;
}
int addr_store(int *p, int *b)
{
    int *q = p;
    int **r = &q;
    *r = b;
    return q[0];
}
void sink(int **pp);
int addr_arg(int *p)
{
    int *q = p;
    sink(&q);
    return q[0];
}
int *getself(int *p);
int self_call(int *a)
{
    int *p = getself(p);
    return 5;
}
long getlong(void);
int int_to_ptr(void)
{
    int *q = (int *)getlong();
    return q[0];
}
