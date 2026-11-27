/* Typedefs, const, goto and a call beside a conditional value (L1). */
typedef struct { int len; } W;
typedef int Arr[4];
int typedefs(void)
{
    W w;
    Arr a;
    w.len = 1;
    a[3] = 2;
    return w.len + a[3];
}
int consts(void)
{
    const int a[3] = {1, 2, 3};
    return a[1];
}
int goto_alias(int c)
{
    int a[4];
    int *q = a;
    if (c)
        goto L;
    q[0] = 1;
L:
    return 0;
}
int g(int *p);
int cond_call(int c)
{
    int a[4];
    int x = c ? 1 : 2;
    a[0] = g(a);
    return x + a[0];
}
