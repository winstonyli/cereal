/* A signed count below 32 may still be negative, which is undefined: the count is owed and not proved. */
int shl(int x, int n)
{
#pragma cereal requires n < 32
    return x << n;
}
