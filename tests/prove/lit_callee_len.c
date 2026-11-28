/* A callee's $len requirement is checked against the literal's length, NUL included. */
int need4(const char *s)
{
#pragma cereal requires $len(s) >= 4
    return s[3];
}
int ok(void)
{
    return need4("abc");
}
int too_short(void)
{
    return need4("ab");
}
