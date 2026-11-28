/* Indexing a literal owes 0 <= i < N; the bytes are not modelled. */
char in_mask(int i)
{
    return "bwlq"[i & 3];
}
char unconstrained(int i)
{
    return "bwlq"[i];
}
char nul(void)
{
    return "bwlq"[4];
}
char past(void)
{
    return "bwlq"[5];
}
