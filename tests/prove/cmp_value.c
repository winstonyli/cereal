/* A comparison used as a value is 1 or 0 at its C type, and `||` in value position joins the same way; the sum of two
   exclusive comparisons is at most 1. */
int lt(int a, int b)
{
#pragma cereal ensures return >= 0 && return <= 1
    int c = a < b;
    return c;
}

int either(int a, int b)
{
#pragma cereal ensures return >= 0 && return <= 1
    return a < 0 || b < 0;
}

int order(int a, int b)
{
#pragma cereal ensures return <= 1
    return (a < b) + (b < a);
}
