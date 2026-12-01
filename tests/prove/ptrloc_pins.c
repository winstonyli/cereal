/* Regression pins (translate today) and false-proof pins (refused today, must not prove) for pointer locals (docs/PROVE_POINTEE_G1A_PLAN.md). */
int alias_in_loop(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 4
    int *p = a;
    int j, s = 0;
    for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
        s += p[j];
    }
    return s;
}
/* two allocations: a partition, not built */
int two_alloc(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1
    int *p = c ? a : b;
    return p[3];
}
int reassigned_source(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1
    int *q = a;
    int *p = q;
    if (c) q = b;
    return p[3];
}
int copy_after_move(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = a;
    q += 1;
    int *p = q;
    return p[3];
}
int null_write(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
    int *p = a;
    if (c) p = 0;
    return p[100];
}
int addr_of(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = a;
    int **pp = &p;
    return **pp;
}
int param_reassign(int *a)
{
#pragma cereal requires $len(a) >= 4
    a = a + 4;
    return a[0];
}
/* the site's length is one symbol across iterations: an invariant that names the reassigned result is refused, never proved */
int *mk(void);
int stale_invariant(int n)
{
#pragma cereal requires n >= 2 && n < 4
    int *p = mk();
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && (i == 0 || $len(p) >= 1)
        p = mk();
    }
    return p[0];
}
