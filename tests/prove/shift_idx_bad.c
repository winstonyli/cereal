/* Shifted by 29 the value reaches 7: not inside four elements. */
int pick(int *a, unsigned i)
{
#pragma cereal requires $len(a) >= 4
    return a[i >> 29];
}
