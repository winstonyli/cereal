#pragma cereal requires $len(a) >= 1
int rd(int *a);
struct S { int x; };
#pragma cereal requires $len(a) >= 1
int rv(void *a);
int wide(long *p)
{
#pragma cereal requires $len(p) >= 1
    return rd((int *)p);
}
int voidptr(struct S *p)
{
    return rv(p);
}
