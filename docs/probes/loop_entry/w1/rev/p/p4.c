int m1(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; int *p = c ? a : a + 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; p[0] = 0; }
    return r;
}
int m2(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; int *p = a + 1;
    if (c) p = a;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; p[0] = 0; }
    return r;
}
int m3(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; int *p = a + 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; if (c) p = a; p[0] = 0; }
    return r;
}
int m4(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; int *p = a + 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; p[0] = 0; p = p - 1; }
    return r;
}
int m5(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; int *p = a + 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; *p = 0; p -= 1; }
    return r;
}
int m6(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i; long k = 1;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[k] = 0; k--; }
    return r;
}
int m7(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && k >= 0 && k < 4
    int r = 0; long i;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[i % (k + 1)] = 0; }
    return r;
}
int m8(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50 && k >= 1 && k < 4
    int r = 0; long i;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; a[k] = 0; k = 0; }
    return r;
}
