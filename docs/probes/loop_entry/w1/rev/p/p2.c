int sp1(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    for (i = 0; i < n; i++) { r += (a[1] = 3) + a[1]; }
    return r;
}
int sp2(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    for (i = 0; i < n; i++) { r += (a[1] = 3) + (a[1] = 4); }
    return r;
}
int sp3(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    for (i = 0; i < n; i++) { a[1] = a[1] + (a[1] = 3); }
    return r;
}
int sp4(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    for (i = 0; i < n; i++) { a[a[2] & 1] = (a[1] = 3); }
    return r;
}
int sp5(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    int r = 0; long i;
    for (i = 0; i < n; i++) { a[1] = a[1]++ + 1; }
    return r;
}
