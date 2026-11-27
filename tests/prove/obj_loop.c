/* An object declared in a loop body is the same allocation each iteration (L1). */
struct S { int len; int cap; };
int loop(int n)
{
#pragma cereal requires 0 <= n && n < 100
    int i, t = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        struct S s;
        s.len = i;
        s.cap = 2;
        t += s.len;
    }
    return t;
}
int arr_loop(int n)
{
#pragma cereal requires 0 <= n && n <= 8
    int a[8], i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        a[i] = i;
    }
    return 0;
}
