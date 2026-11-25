/* A load takes the access type's sign: *(unsigned *)p over an int is 4294967295 when p[0] is -1. */
int f(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    if (p[0] != -1)
        return 1;
    if ((long long)*(unsigned *)p > 0)
        return 1;
    return 0;
}
