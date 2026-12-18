/* Refusals around literals (a variadic call of a literal is translated: variadic.c). */
int printf(const char *fmt, ...);
int variadic_call(void)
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
