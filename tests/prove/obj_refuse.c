/* What an object may not be or do (L1): each is refused with its reason. */
struct S { int len; int cap; };
union U { int i; short j; };
struct T { int arr[4]; };
struct V { int n; };
int copy(void)
{
    struct S s, t;
    t = s;
    return 0;
}
struct S ret_struct(void)
{
    struct S s;
    return s;
}
int addr_field(void)
{
    struct S s;
    int *p = &s.len;
    return *p;
}
int addr_elem(void)
{
    int a[4];
    int *p = &a[1];
    return *p;
}
int two_d(void)
{
    int a[2][2];
    return a[0][0];
}
int union_local(void)
{
    union U u;
    return u.i;
}
int volatile_local(void)
{
    volatile int a[2];
    return a[0];
}
int by_value(struct S s)
{
    return s.len;
}
int member_array(void)
{
    struct T t;
    return t.arr[1];
}
int zero_len(void)
{
    int a[0];
    return a[0];
}
int *ret_addr(void)
{
    struct S s;
    return &s.len;
}
int *ret_addr2(void)
{
    int a[4];
    return a + 1;
}
int *ret_array(void)
{
    int a[4];
    return a;
}
struct S *ret_alias(void)
{
    struct S s;
    struct S *q = &s;
    return q;
}
void sink(struct S **pp);
int addr_of_alias(void)
{
    struct S s;
    struct S *q = &s;
    sink(&q);
    return 0;
}
