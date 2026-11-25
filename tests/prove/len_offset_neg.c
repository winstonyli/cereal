/* A negative signed offset puts the pointer before the allocation: $len is 0. */
int f(int *p, int i)
{
#pragma cereal requires i < 0
#pragma cereal ensures $len(p + i) == 0
    return 0;
}
