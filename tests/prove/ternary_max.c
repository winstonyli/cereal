/* A conditional in value position is a register the lowering sets on each branch: the max is at least its first operand. */
int pick(int a, int b)
{
#pragma cereal ensures return >= a
    return a > b ? a : b;
}
