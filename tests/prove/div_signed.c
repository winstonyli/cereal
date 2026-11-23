/* Signed division truncates toward zero and the remainder takes the dividend's sign: -7 / 2 is -3 and -7 % 2 is -1. */
int trunc_div(void)
{
#pragma cereal ensures return == -3
    int a = -7, b = 2;
    return a / b;
}
int trunc_rem(int n)
{
#pragma cereal requires n < 0
#pragma cereal ensures return <= 0
    return n % 8;
}
