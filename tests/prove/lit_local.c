/* A pointer local bound to a literal is an alias of it. */
char masked(int i)
{
    const char *p = "abc";
    return p[i & 3];
}
char unmasked(int i)
{
    const char *p = "abc";
    return p[i];
}
