/* A ring-buffer index: i & 7 is below 8 for every i, so the read is in bounds when the array holds 8 elements. */
int get(int *a, unsigned i)
{
#pragma cereal requires $len(a) >= 8
    return a[i & 7];
}
