/* A conditional in value position is a register the lowering sets on each branch: the max is not always above its first operand (equal operands). */
int pick(int a, int b)
{
#pragma cereal ensures return > a
    return a > b ? a : b;
}
