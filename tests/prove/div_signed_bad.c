/* A remainder of a possibly positive value is not always <= 0. */
int trunc_rem(int n)
{
#pragma cereal ensures return <= 0
    return n % 8;
}
