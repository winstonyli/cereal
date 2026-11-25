/* A path through a path: p->a->f owes 0 < len(p->a); a spec names a depth-1 path only. */
struct B { int f; int *b; };
struct A { struct B *a; int k; };
int chain_ok(struct A *p)
{
#pragma cereal requires $len(p->a) >= 1
    return p->a->f;
}
int chain_index(struct A *p, int i)
{
#pragma cereal requires $len(p->a) >= 1 && 0 <= i
    return p->a->b[i];
}
int chain_spec(struct A *p)
{
#pragma cereal requires $len(p->a->b) >= 1
    return p->a->b[0];
}
