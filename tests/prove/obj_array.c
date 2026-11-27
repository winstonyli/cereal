/* An array local is an allocation of constant length: a constant index in range owes nothing, a variable one owes its bound (L1). */
struct P { int x; int y; };
int masked(int k)
{
    int a[8];
    a[k & 7] = 1;
    return a[k & 7];
}
int unbounded(int k)
{
    int a[8];
    a[k] = 1;
    return 0;
}
int constant(void)
{
#pragma cereal ensures return == 5
    int a[8];
    a[2] = 5;
    return a[2];
}
int decay(void)
{
    int a[4];
    *a = 1;
    return *(a + 1);
}
int too_far(void)
{
    int a[4];
    return a[4];
}
int structs(int i)
{
    struct P ps[4];
    ps[i & 3].x = 1;
    return ps[i & 3].x;
}
int structs_oob(int i)
{
    struct P ps[4];
    ps[i].x = 1;
    return 0;
}
