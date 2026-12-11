/* An offset entry over an allocation a loop makes anew (a call result, an element load, a field under either) may not be read in the
 * loop before it is reassigned: it could carry an earlier instance round the back edge, and the instances share one length
 * (docs/PROVE_POINTEE_PLAN.md, "Once per region"; decision p1, stale_carried in prove_run.c). */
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
/* a pointer field of a call result or an element is renewed with it (n2 probe, `mks()->d`) */
struct S { int *d; int n; };
struct S *mks(void);
int carry_field(int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int s = 0, i; int *q;
    for (i = 0; i < n; i++) {
        struct S *p = mks();
        int *r = p->d;
        if (i > 0) { s += q[0]; s += q[j]; s += r[j]; }
        q = r;
    }
    return s;
}
struct Q { struct S *ps[4]; };
int carry_elem_field(struct Q *pp, int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int s = 0, i; int *q;
    for (i = 0; i < n; i++) {
        struct S *p = pp->ps[i & 3];
        int *r = p->d;
        if (i > 0) { s += q[0]; s += q[j]; s += r[j]; }
        q = r;
    }
    return s;
}
/* a field of a parameter loaded in a loop is the same object each time: still an entry */
int param_field_loop(struct S *ps, int n)
{
#pragma cereal requires n >= 0 && $len(ps->d) >= 2
    int s = 0, i; int *q;
    for (i = 0; i < n; i++) {
        q = ps->d;
        q += 1;
        s += q[0];
    }
    return s;
}
/* p1: written before every read in each iteration, the entry carries nothing (cstmt.c label_attrs): an entry */
const char *nmof(int i);
int written_first(int n)
{
#pragma cereal requires n >= 0
    const char *nm;
    int a, s = 0;
    for (a = 0; a < n; a++) {
        nm = nmof(a);
        nm += 1;
        s += nm[0];
    }
    return s;
}
/* written on one path only: the join is stale, the read refuses */
int cond_written(int n, int c)
{
#pragma cereal requires n >= 0
    const char *nm;
    int a, s = 0;
    for (a = 0; a < n; a++) {
        if (a == 0 || c)
            nm = nmof(a);
        s += nm[0];
    }
    return s;
}
/* made before the loop, never in it: carried, still an entry */
int before_loop(int n, int j)
{
#pragma cereal requires n >= 0 && j >= 0 && j < 1000
    int *p = mk();
    int s = 0, i;
    p += 1;
    for (i = 0; i < n; i++)
        s += p[j];
    return s;
}
/* made in an inner loop, read at the outer loop's head before any write: stale */
int nested_carry(int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int *p, *q;
    int s = 0, i, k;
    for (i = 0; i < n; i++) {
        if (i > 0) {
            q = p;
            s += q[j];
        }
        for (k = 0; k < n; k++) {
            p = mk();
            p += 0;
        }
    }
    return s;
}
/* p1 probe: an inner loop's region is entered again on every outer iteration, so a call in the outer body renews its allocation
 * between entries: an entry over it is stale at the inner head too (the call after the inner loop, and before it) */
int outer_after(int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int *p; int s = 0; int i, k;
    for (i = 0; i < n; i++) {
        for (k = 0; k < n; k++) { s += k; }
        if (i > 0) { s += p[0]; s += p[j]; }
        p = mk();
        if (i > 0) s += p[j];
    }
    return s;
}
/* p1 probe round 2: entries carried out of one loop into a later, unrelated loop may hold different instances (q the first, p the
 * last), and an allocation has one nullness, so `q && !p` looked infeasible and a[4] was proved: stale at every later loop head */
int sibling_null(int *a, int n)
{
#pragma cereal requires n >= 2 && $len(a) >= 4
    int *p; int *q; int s = 0; int i, k;
    for (i = 0; i < n; i++) {
        p = mk(); p += 0;
        if (i == 0) q = p;
    }
    for (k = 0; k < n; k++) {
        if (q && !p) s += a[4];
    }
    return s;
}
/* p1 probe round 3: a local object declared in a loop body is made anew by its declaration, and the object its pointer field holds
 * with it: an entry over that field carried round the back edge proved p[j] from q's reads */
int obj_carry(int *a, int n, int j)
{
#pragma cereal requires n == 2 && j >= 1 && j < 1000 && $len(a) >= 1000
    int s = 0, i; int *q;
    for (i = 0; i < n; i++) {
        struct S loc;       /* no initialiser: one that stores a pointer is refused (init_ptr.c) */
        int *p = loc.d;
        if (i > 0) { s += q[0]; s += q[j]; s += p[j]; }
        q = p;
    }
    return s;
}
/* p1 probe round 4: an initializer with control flow makes the lowering clone the declaration, leaving the first one dead outside
 * the loop: every declaration of the object counts */
int obj_clone(int *a, int n, int j)
{
#pragma cereal requires n == 2 && j >= 1 && j < 1000 && $len(a) >= 1000
    int s = 0, i; int *q;
    for (i = 0; i < n; i++) {
        struct S loc = { .n = i > 0 ? 999 : 0 };
        int *p = loc.d;
        if (i > 0) { s += q[0]; s += q[j]; s += p[j]; }
        q = p;
    }
    return s;
}
int outer_before(int n, int j)
{
#pragma cereal requires n >= 1 && j >= 0 && j < 1000
    int *q; int s = 0, i, k;
    for (i = 0; i < n; i++) {
        int *r = mk();
        for (k = 0; k < 2; k++) {
            if (i > 0) { s += q[0]; s += q[j]; s += r[j]; }
        }
        q = r;
    }
    return s;
}
