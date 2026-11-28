/* Unchanged refusals around literals. */
int printf(const char *fmt, ...);
int variadic(void)
{
    return printf("x");
}
int compare(const char *p)
{
    return p == "abc";
}
const char *pick(int c)
{
    return c ? "a" : "b";
}
const char *returned(void)
{
    return "abc";
}
