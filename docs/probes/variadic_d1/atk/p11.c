int vp(const char *f, ...);
int g();
int cl1_bad(void)
{
    int *p = (int[]){5, 6};
    vp("%p", (void *)p);
    return 10 / p[0];
}
int cl2_bad(void)
{
    return 10 / (vp("%p", (int[]){5, 6}) + 0 * 1);
}
int cl3_bad(void)
{
    return vp("%d", ((int[]){5, 0})[1] ? 10 / ((int[]){5, 0})[1] : 0) + 10 / ((int[]){1, 0})[1];
}
int fn1_bad(void)
{
    return vp("%p", (void *)vp);
}
int fn2_bad(void)
{
    return g(g, vp);
}
int lit1_ok(void)
{
    return vp("%s", "abc") - vp("%s", "abc") + 1 - 1 + 0;
}
int lit2_bad(void)
{
    char *s = "abc";
    vp("%n", s);
    return 10 / (s[0] - 97);
}
int lit3_bad(void)
{
    return 10 / ("abc"[1] - 98);
}
int lit4_ok(void)
{
    const char *s = "abc";
    vp("%s", s);
    return 10 / (s[1] - 97);
}
