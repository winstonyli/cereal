int fp1(int *a, long n)
{
#pragma cereal requires $len(a) >= 2 && n >= 1 && n <= $len(a)
    long i;
    a[0] = 5;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        a[i] = 0;
    }
    return 10 / a[0];
}
int fp2(int *a, long n, long d)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n <= 4 && d >= -1 && d <= 1
    long i = 3;
    int k;
    a[2] = 5;
    for (k = 0; k < n; k++) {
#pragma cereal invariant k >= 0 && k <= n && i >= 0 && i <= 5
        a[i] = 0;
        i = i + d;
        if (i < 0) i = 0;
    }
    return 10 / a[2];
}
int fp3(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 1 && n <= 4
    long i = 3, k;
    a[0] = 5;
    for (k = 0; k < n; k++) {
#pragma cereal invariant k >= 0 && k <= n && i >= 0 && i <= 3
        a[i--] = 0;
        if (i < 0) i = 0;
    }
    return 10 / a[0];
}
