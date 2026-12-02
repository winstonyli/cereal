/* Every operator that stores a parameter (k3): a decrement in a loop condition, compound assignments, and a narrow parameter whose
 * store wraps (narrow is not proved: c = 28 gives 128, which wraps to -128 in a char). */
int cond_dec(int *a, int n)
{
#pragma cereal requires n >= 0 && n <= $len(a)
    int s = 0;
    while (n--) {
#pragma cereal invariant n >= 0 && n <= $len(a)
        s += a[n];
    }
    return s;
}

int compound(int *a, int n, int k)
{
#pragma cereal requires k > 0 && n >= 0 && n <= $len(a)
    n /= k;
    ++n;
    n += -1;
    n -= 1;
    return n >= 0 ? a[n] : 0;
}

int narrow(int *a, char c)
{
#pragma cereal ensures return == c
    c += 100;
    return c - 100;
}
