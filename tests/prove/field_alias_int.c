/* Distinct allocations: a store through an int * does not change p->x (the report states the assumption). */
struct S { int x; int y; };

int f(struct S *p, int *q)
{
#pragma cereal requires $len(q) >= 1
#pragma cereal ensures return == 0
    int a = p->x;
    q[0] = 5;
    return a - p->x;
}
