/* The same read with 7 elements: i & 7 can be 7. */
int get(int *a, unsigned i)
{
#pragma cereal requires $len(a) >= 7
    return a[i & 7];
}
