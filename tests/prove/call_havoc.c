/* A call changes every array it can reach: a store before it does not survive. */
void touch(int *a);
int survives(int *a)
{
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 7
    a[0] = 7;
    touch(a);
    return a[0];
}
int before_only(int *a)
{
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 7
    a[0] = 7;
    return a[0];
}
