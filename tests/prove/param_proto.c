/* A prototype's contract names the parameter m; the definition names it n and assigns it (k3).  The requires keeps the INT_MIN wrap
 * out of dec. */
#pragma cereal requires m > -2147483647
#pragma cereal ensures return == m - 1
int dec(int m);
int dec(int n)
{
    n--;
    return n;
}

int dec_bad(int n)
{
#pragma cereal requires n > -2147483647
#pragma cereal ensures return == n
    return --n;
}
