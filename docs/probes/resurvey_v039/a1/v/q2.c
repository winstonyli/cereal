/* Q2 probes: can an invariant speak of elements of a field array a loop stores with a varying index? */
/* scalar read in an invariant: a[0] == 5 */
int sc_inv(int *a, long n)
{
#pragma cereal requires $len(a) >= 1 && n >= 1 && n <= $len(a)
    long i;
    a[0] = 5;
    for (i = 1; i < n; i++) {
#pragma cereal invariant a[0] == 5 && i >= 1 && i <= n
        a[i] = 0;
    }
    return 10 / a[0];
}
/* no invariant: the whole array is fresh at the head, so a[0] is lost */
int sc_none(int *a, long n)
{
#pragma cereal requires $len(a) >= 1 && n >= 1 && n <= $len(a)
    long i;
    a[0] = 5;
    for (i = 1; i < n; i++) {
#pragma cereal invariant i >= 1 && i <= n
        a[i] = 0;
    }
    return 10 / a[0];
}
/* slice equality stands in for the element: a[0:1] == b[0:1] */
int sl_inv(int *a, const int *b, long n)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1 && n >= 1 && n <= $len(a)
#pragma cereal ensures a[0:1] == b[0:1]
    long i;
    a[0] = b[0];
    for (i = 1; i < n; i++) {
#pragma cereal invariant a[0:1] == b[0:1] && i >= 1 && i <= n
        a[i] = 0;
    }
    return 0;
}
/* the same without the slice in the invariant */
int sl_none(int *a, const int *b, long n)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1 && n >= 1 && n <= $len(a)
#pragma cereal ensures a[0:1] == b[0:1]
    long i;
    a[0] = b[0];
    for (i = 1; i < n; i++) {
#pragma cereal invariant i >= 1 && i <= n
        a[i] = 0;
    }
    return 0;
}
/* element via a slice of the tail the loop has not reached: a[i:n] == b[i:n] with b = old copy */
int tail_inv(int *a, const int *b, long n)
{
#pragma cereal requires $len(a) >= n && $len(b) >= n && n >= 0 && a[0:n] == b[0:n]
#pragma cereal ensures a[0:n] == b[0:n]
    long i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && a[i:n] == b[i:n]
        a[i] = b[i];
    }
    return 0;
}
