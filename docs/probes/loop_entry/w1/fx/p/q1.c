int s1(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    long i;
    for (i = 0; i < n; i++) { int w[2] = { a[1] = 3, a[1] = 4 }; a[2] = w[0]; }
    return 0;
}
int s2(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 50
    long i;
    for (i = 0; i < n; i++) { int w[2] = { a[1] = 3, a[3] }; a[2] = w[0]; }
    return a[1];
}
