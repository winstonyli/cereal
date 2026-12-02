/* A loop invariant reads a parameter's current value at the loop head (q1, k3): inv_current_bad's invariant is preserved only under a
 * reading of the entry value. */
int inv_current(int *a, int n)
{
#pragma cereal requires n >= 0 && n <= $len(a)
    while (n > 0) {
#pragma cereal invariant n >= 0 && n <= $len(a)
        a[n - 1] = 0;
        n--;
    }
    return 0;
}

int inv_current_bad(int *a, int n, int k)
{
#pragma cereal requires n >= 0 && n <= $len(a) && n < $len(a)
    while (k-- > 0) {
#pragma cereal invariant n >= 0 && n < $len(a)
        a[n] = 0;
        n++;
    }
    return 0;
}
