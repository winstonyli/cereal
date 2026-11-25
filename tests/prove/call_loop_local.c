/* A call in a loop body gives a fresh result per iteration; a local assigned from it is not constant across the loop. */
#pragma cereal ensures return >= 0 && return < 10
int digit(int i);
int sum_digits(int n)
{
#pragma cereal requires n >= 0 && n < 100
#pragma cereal ensures return < 1000
    int s = 0, i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && s >= 0 && s <= 9 * i
        s += digit(i);
    }
    return s;
}
int stale(int n)
{
#pragma cereal requires n >= 1 && n < 100
#pragma cereal ensures return == 0
    int v = 0, i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        v = digit(i);
    }
    return v;
}
