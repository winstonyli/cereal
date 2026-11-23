/* An unsigned 32-bit value shifted right by 30 is below 4: a legal index into four elements. */
int pick(int *a, unsigned i)
{
#pragma cereal requires $len(a) >= 4
    return a[i >> 30];
}
