/* A path as a call argument: a path beside its own ancestor refuses (the callee assumed them distinct); a callee spec naming a path refuses. */
struct C { int nn; int *vals; struct C *self; };
struct A { struct C *a; };
#pragma cereal requires $len(c) >= 1
int f2(struct C *c, int *v);
#pragma cereal requires $len(v) >= 1
int f3(int *v, struct C *c);
#pragma cereal requires $len(a) >= n
int sum(int *a, int n);
#pragma cereal requires $len(p->vals) >= 3
int named(struct C *p);

int arg_with_parent(struct C *c)
{
#pragma cereal requires $len(c->vals) >= 1
    return f2(c, c->vals);
}
int arg_with_parent2(struct C *c)
{
#pragma cereal requires $len(c->vals) >= 1
    return f3(c->vals, c);
}
int arg_with_ancestor(struct A *p)
{
#pragma cereal requires $len(p->a) >= 1
    return f3(p->a->vals, p->a);
}
int in_call(struct C *c, int n)
{
#pragma cereal requires $len(c->vals) >= n
    return sum(c->vals, n);
}
int in_call_unproved(struct C *c, int n)
{
    return sum(c->vals, n);
}
int in_call_sibling(struct C *c, int n)
{
#pragma cereal requires $len(c->vals) >= n
    return sum(c->vals, sum(c->vals, n));
}
int callee_spec_refused(struct C *c)
{
    return named(c);
}
int element_arg(struct C *c)
{
    return named(c + 1);
}
