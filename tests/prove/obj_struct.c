/* A struct local is an allocation of one element (docs/PROVE_LOCAL_OBJECTS_PLAN.md, L1): its fields are field arrays, a constant in-range access owes nothing. */
struct S { int len; int cap; };
int store_read(void)
{
#pragma cereal ensures return == 3
    struct S s;
    s.len = 3;
    return s.len;
}
int two_fields(void)
{
#pragma cereal ensures return == 3
    struct S s;
    s.len = 2;
    s.cap = 1;
    return s.len + s.cap;
}
int read_first(void)
{
#pragma cereal ensures return == 0
    struct S s;
    return s.len;
}
