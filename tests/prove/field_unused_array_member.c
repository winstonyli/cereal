/* A struct with an array member is accepted while the member is not accessed. */
struct S { int n; char name[16]; int k; };

int f(struct S *p)
{
#pragma cereal ensures return == 3
    p->n = 1;
    p->k = 2;
    return p->n + p->k;
}
