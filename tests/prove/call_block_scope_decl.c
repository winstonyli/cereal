/* A function declared inside a body is refused for the whole unit, not silently skipped. */
int outer(int x)
{
#pragma cereal requires x > 3
#pragma cereal ensures return > 3
    extern int inner(int);
    return inner(x);
}
#pragma cereal requires n > 0
#pragma cereal ensures return == n
int ident(int n);
int uses_block(int x)
{
#pragma cereal requires x > 0
#pragma cereal ensures return == x
    int ident(int);
    return ident(x);
}
