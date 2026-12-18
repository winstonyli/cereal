int t1(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10
    long i; int r = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant a[1] != 0 && i >= 0
        r += 10 / a[1];
        a[2] = 0;
    }
    return r;
}
