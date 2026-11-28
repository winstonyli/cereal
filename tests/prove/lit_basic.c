/* A string literal is an allocation of its length (N including the NUL): passing it to a contract-free callee owes nothing. */
int strcmp(const char *a, const char *b);
void use(const char *s);
int cmp(const char *a)
{
    return strcmp(a, "x");
}
void pass(void)
{
    use("abc");
}
