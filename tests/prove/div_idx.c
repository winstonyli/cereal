/* A remainder by 4 of an unsigned value is below 4: a legal index into four elements, once the divisor is a nonzero constant. */
int pick(int *a, unsigned i)
{
#pragma cereal requires $len(a) >= 4
    return a[i % 4];
}
