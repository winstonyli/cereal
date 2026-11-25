/* A nested struct field sums its offsets. */
struct In { short a; int b; };
struct S { int x; struct In in; int z; };

int f(struct S *p)
{
#pragma cereal ensures return == 0
    return p->in.b - p->in.b + p->z - p->z;
}

int g(struct S *p)
{
#pragma cereal ensures return == 7
    p->in.a = 3;
    p->in.b = 4;
    return p->in.a + p->in.b;
}

int h(struct S *p)
{
#pragma cereal ensures return == 0
    p->in.a = 3;
    p->z = 9;
    return p->in.a - 3;
}
