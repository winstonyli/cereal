char *vp(const char *f, ...);
int p1(int n)
{
    char *s = vp("x", n);
    return s[0];
}
int vq(int a, ...);
int p2(int n)
{
    int r = vq(n, n, n);
    return 100 / r;
}
int p3(int n)
{
    vq(n, 1.5);
    return n;
}
int p4(char *b, int n)
{
#pragma cereal requires n >= 0 && n <= (b)
    vq(0, b);
    return b[n];
}
