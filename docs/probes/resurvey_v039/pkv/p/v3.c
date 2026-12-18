int h();
int h(long x)
{
#pragma cereal requires x >= 0
#pragma cereal ensures return == 0
    return 0;
}
int c1(int n)
{
#pragma cereal requires n < 0
    return h(n);
}
int k();
int k(char c)
{
#pragma cereal ensures return == 1
    return 1;
}
int c2(void)
{
    return k(1);
}
int m(int a, ...);
int c3(int n)
{
    return m(n);
}
