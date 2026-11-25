/* An unused local whose initializer the prover does not model is skipped; one that holds a call is still evaluated. */
int f(int);
struct S { int x; };
int unused_ptr(int n)
{
#pragma cereal ensures return == 1
    const char *s = "hi";
    return 1;
}
int unused_float(int n)
{
#pragma cereal ensures return == 1
    float d = 1.0f;
    return 1;
}
int unused_struct(struct S *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    struct S t = *p;
    return 1;
}
int unused_call(int n)
{
#pragma cereal requires n > 0
#pragma cereal ensures return == 1
    int u = f(n);
    return 1;
}
