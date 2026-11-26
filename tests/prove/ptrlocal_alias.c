/* A pointer local bound once to a parameter, a path or another local is that allocation (docs/PROVE_POINTER_LOCALS_PLAN.md, P1). */
struct N { int kind; int next; };
struct C { int nn; int *nodes; struct N *recs; struct C *in; };

int alias_path(struct C *c, int i)
{
#pragma cereal requires $len(c->nodes) > i && 0 <= i
    int *e = c->nodes;
    return e[i];
}
int alias_path_short(struct C *c, int i)
{
#pragma cereal requires 0 <= i
    int *e = c->nodes;
    return e[i];
}
int alias_rec(struct C *c, int i)
{
#pragma cereal requires $len(c->recs) > i && 0 <= i
    struct N *r = c->recs;
    return r[i].kind;
}
int alias_param(int *p, int i)
{
#pragma cereal requires $len(p) > i && 0 <= i
    int *q = p;
    return q[i];
}
int alias_of_alias(int *p)
{
#pragma cereal requires $len(p) >= 1
    int *q = p;
    int *r = q;
    r[0] = 7;
    return p[0];
}
int alias_in_loop(int *p, int n)
{
#pragma cereal requires 0 <= n && $len(p) >= n
    int *q = p;
    int s = 0, i;
    for (i = 0; i < n; i++)
        s += q[i];
    return s;
}
int alias_parent_valid(struct C *c, int i)
{
#pragma cereal requires 0 <= i
    int *e = c->in->nodes;
    return e[i];
}
int alias_unused(int *p)
{
    int *q = p;
    return 1;
}
int alias_string(void)
{
    const char *s = "hi";
    return 1;
}
int direct_in_loop(int *p, int n)
{
#pragma cereal requires 0 <= n && $len(p) >= n
    int s = 0, i;
    for (i = 0; i < n; i++)
        s += p[i];
    return s;
}
int alias_in_loop_inv(int *p, int n)
{
#pragma cereal requires 0 <= n && $len(p) >= n
    int *q = p;
    int s = 0, i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && i <= n && $len(q) >= n
        s += q[i];
    }
    return s;
}
