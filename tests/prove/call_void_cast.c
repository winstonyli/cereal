int f(int);
int g(int x)
{
#pragma cereal ensures return == 3
    (void)f(x);
    return 3;
}
