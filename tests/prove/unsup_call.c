/* Two calls in one expression: each result is fresh, so f(x) - f(x) == 0 does not prove (refused before x1 T2). */
int f(int);
int g(int x)
{
#pragma cereal ensures return == 0
    return f(x) - f(x);
}
