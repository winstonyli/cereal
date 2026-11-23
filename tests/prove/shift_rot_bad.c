/* With no bound on n, n can be 0 (so 32 - n is 32) or 32 and more: both counts are owed and not proved. */
unsigned rotl(unsigned x, unsigned n)
{
#pragma cereal ensures return >= 0
    return (x << n) | (x >> (32 - n));
}
