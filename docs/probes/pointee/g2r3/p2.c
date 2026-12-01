struct N { int k; };
int use(int *p);
int usen(struct N *p);
int usek(int *p, int n);
int *mk(void);

int callnull(int c)
{
    return use(0);
}
int callnullstruct(void)
{
    return usen(0);
}
/* NULL guard through an int local: today refused */
int ternary(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *p = c ? a : 0;
    if (!p) return a[100];
    return p[0];
}
int tern_ok(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    return (c ? a : 0) != 0 ? a[0] : 0;
}
int cmp_alias(int *a, int *b)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4
    return a == b ? a[0] : b[1];
}
int arith_null(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = a + 1;
    return p[1];
}
int addr_p(int *a)
{
    int *p = a;
    int **pp = &p;
    return **pp;
}
