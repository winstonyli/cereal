/* A ?:, && or || value beside a call, over memory, is refused: its operands are lowered to separate blocks, where no operand order can be checked. */
struct S { int x; int y; };
#pragma cereal ensures return == 0
int g(struct S *s);
int z(int *a);
int f(int *a);
#pragma cereal requires v == 7
int h(int v, int w);
int cond_struct(struct S *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 10
    s->x = 5;
    return (s->x ? 10 : 20) + g(s);
}
int cond_arm(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 7
    a[0] = 7;
    return a[0] + (c ? z(a) : 0);
}
int cond_and(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 7;
    return h(a[0], c && f(a));
}
int zi(int);
int no_memory(int c)
{
#pragma cereal ensures return == 0
    int r = c ? zi(1) : zi(2);
    return r * 0;
}
