int *mk2(int);
int clone_init(int c)
{
    int *p = mk2(c ? 1 : 2);
    return p[0];
}
int clone_plain(int c)
{
    int *p = mk2(c);
    return p[0];
}
