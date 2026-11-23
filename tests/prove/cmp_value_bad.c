/* The same comparison value is not always 0, and the sum of two comparisons can be 1 only when the operands differ. */
int lt(int a, int b)
{
#pragma cereal ensures return == 0
    int c = a < b;
    return c;
}

int order(int a, int b)
{
#pragma cereal ensures return == 1
    return (a < b) + (b < a);
}
