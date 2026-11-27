/* A call havocs every field array, so a value stored before it is not known after; an alias of the object is the object (L1). */
struct S { int len; int cap; };
void fill(struct S *s);
int after_call(void)
{
#pragma cereal ensures return == 3
    struct S s;
    s.len = 3;
    fill(&s);
    return s.len;
}
int alias(void)
{
#pragma cereal ensures return == 4
    struct S s;
    struct S *q = &s;
    q->len = 4;
    return s.len;
}
void fillv(int *p, int n);
int array_call(void)
{
    int a[8];
    fillv(a, 8);
    return 0;
}
#pragma cereal requires $len(p) >= 8
int need8(int *p);
int long_enough(void)
{
    int a[8];
    return need8(a);
}
int too_short(void)
{
    int a[4];
    return need8(a);
}
