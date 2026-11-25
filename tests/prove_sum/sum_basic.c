/* Each function with a requires or an ensures keeps a contract; one without keeps none. */
int both(int *p, unsigned n)
{
#pragma cereal requires n <= $len(p)
#pragma cereal requires n > 0
#pragma cereal ensures return >= 0
    return p[0] & 1;
}

int ens_only(int x)
{
#pragma cereal ensures return == x
    return x;
}

int none(int x)
{
    return x;
}

int inv_only(unsigned n)
{
    unsigned i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n
    }
    return 0;
}

int fact(int n)
{
#pragma cereal requires n >= 0 && n < 10
    return n == 0 ? 1 : n * fact(n - 1);
}
