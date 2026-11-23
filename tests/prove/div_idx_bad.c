/* The same remainder by 5 can reach element 4 of four. */
int pick(int *a, unsigned i)
{
#pragma cereal requires $len(a) >= 4
    return a[i % 5];
}
