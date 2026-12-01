/* An offset entry may not hold an allocation its node makes anew in a loop (a call result, an element load): the entry could carry an
 * earlier instance round the back edge, and the instances share one length (docs/PROVE_POINTEE_PLAN.md, "Once per region"). */
int *mk(void);
int carry2(int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int *p; int *q; int s = 0; int i;
    for (i = 0; i < n; i++) {
        if (i > 0) { s += q[0]; s += q[j]; }
        p = mk();
        if (i > 0) s += p[j];
        q = p;
    }
    return s;
}
struct P { int *ptrs[4]; };
int carry_elem(struct P *pp, int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int *p; int *q; int s = 0; int i;
    for (i = 0; i < n; i++) {
        if (i > 0) s += q[j];
        p = pp->ptrs[i & 3];
        if (i > 0) s += p[j];
        q = p;
    }
    return s;
}
/* outside any loop the call runs once: still an entry */
int once(int j)
{
#pragma cereal requires j >= 0 && j < 1000
    int *p = mk();
    int s = 0;
    p += 1;
    s += p[j];
    return s;
}
/* a call result bound once in the loop body (not an entry) still translates */
int bound_in_loop(int n)
{
#pragma cereal requires n >= 0
    int s = 0, i;
    for (i = 0; i < n; i++) {
        int *p = mk();
        s += p[0];
    }
    return s;
}
