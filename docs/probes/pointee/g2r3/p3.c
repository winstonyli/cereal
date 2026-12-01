int dead(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    if (!p) return a[100];
    return p[0];
}
int dead2(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!a) return a[100];
    return a[0];
}
/* ptr cmp of same allocation compares offsets only */
int cmp_same(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    return p == 0 ? a[100] : p[0];
}
