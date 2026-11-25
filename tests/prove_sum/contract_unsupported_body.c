/* A body that does not lower still keeps its contract (the parameters and result are integers). */
int f(int x)
{
#pragma cereal requires x > 0
#pragma cereal ensures return > 0
    double d = x * 0.5;
    return (int)(d * 2) ;
}

int g(int x)
{
#pragma cereal requires x > 0
    __builtin_trap();
    return x;
}
