/* A call and a read of the object in one expression: C leaves the order open, so the read is poisoned (x1 T2; refused before). */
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
