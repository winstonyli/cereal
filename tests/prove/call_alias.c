/* Aliased pointer arguments are refused only when the callee has a contract. */
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
int two(int *a, int *b);
int plain(int *a, int *b);
int al1(int *p)
{
#pragma cereal requires $len(p) >= 2
    return two(p, p);
}
int al2(int *p)
{
#pragma cereal requires $len(p) >= 2
    return two(p, p + 1);
}
int ok_plain(int *p)
{
    return plain(p, p);
}
int distinct(int *p, int *q)
{
#pragma cereal requires $len(p) >= 1 && $len(q) >= 1
    return two(p, q);
}
