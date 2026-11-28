/* A literal in the function's own requires is accepted; given to a caller through that contract it stays refused. */
int callee(const char *s)
{
#pragma cereal requires $len(s) >= $len("abc")
    return s[3];
}
int caller(const char *s)
{
    return callee(s);
}
