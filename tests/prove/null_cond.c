/* A pointer used as a condition (docs/PROVE_NULL_PLAN.md, N2).  A pointer parameter, a call result and a pointer field may all be null in
 * the model; a local object and a struct-pointer parameter are not (banner entry 1).  No length follows from a guard. */
struct S { int *buf; int x; };
struct N { int k; struct N *next; };
struct N *lookup(struct S *s);
int other(int r);

/* a guard gives no length: p[0] stays unproved */
int guard(int *p)
{
    if (!p) return 0;
    return p[0];
}
/* with a length the read is proved; the null branch stays reachable in the model, so its a[100] is not proved */
int guard_len(int *p, int *a)
{
#pragma cereal requires $len(p) >= 1 && $len(a) >= 4
    if (!p) return a[100];
    return p[0];
}
int and_guard(int *p) { return p && p[0]; }
int cast_bool(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((_Bool)p) return a[0];
    return a[1];
}
/* a struct-pointer parameter points to at least one element: the null branch is dead */
int struct_param(struct N *n, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!n) return a[100];
    return n->k;
}
/* a local object is not null */
int local_object(int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    b[0] = 0;
    if (b) return a[0];
    return a[100];
}
/* a call result may be null; one variable per call site */
int call_result(struct S *s) { struct N *p = lookup(s); if (p) return 1; return 0; }
int call_not(struct S *s) { return !lookup(s); }
/* a ?: value and a call in the function, a nullness read in another statement: translated (no integer array makes the unseq guard fire) */
int cond_and_call(struct N *l, int c)
{
    int r = c ? 1 : 2;
    if (l->next) other(r);
    return r;
}
