/* A call and a read of the object in one expression: C leaves the order open, so it is refused (L1). */
struct S { int len; int cap; };
int f(struct S *s);
int call_then_read(void)
{
    struct S s;
    return f(&s) + s.len;
}
int read_then_call(void)
{
    struct S s;
    return s.len + f(&s);
}
