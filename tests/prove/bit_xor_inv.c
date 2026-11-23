/* (i ^ k) ^ k == i: the index is i again, inside the array. */
int twice(int *a, unsigned i, unsigned k)
{
#pragma cereal requires i < $len(a)
    return a[(i ^ k) ^ k];
}
