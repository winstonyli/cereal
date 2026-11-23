/* The same shift of a negative value is not non-negative. */
int sar(int x)
{
#pragma cereal requires x < 0
#pragma cereal ensures return >= 0
    return x >> 3;
}
