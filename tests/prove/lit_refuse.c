/* Unchanged refusals around literals. */
int printf(const char *fmt, ...);
int variadic(void)
{
    return printf("x");
}
const char *pick(int c)
{
    return c ? "a" : "b";
}
const char *returned(void)
{
    return "abc";
}
