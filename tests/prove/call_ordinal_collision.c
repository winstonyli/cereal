/* Calls of one callee at the same column on different lines, and two on one line, are separate goals. */
#pragma cereal requires n > 0
int need(int n);
int lines(int a, int b)
{
#pragma cereal requires a > 0
    int x = need(a);
    int y = need(b);
    int z = need(a), w = need(b);
    return x + y + z + w;
}
