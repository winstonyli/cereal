/* (void) of a void ?: has no value node: accepted, its calls evaluated per branch. */
void v(int);
int cast_void_cond(int c, int m)
{
#pragma cereal ensures return == 0
    (void)(c ? (void)1 : (void)2);
    return 0;
}
int cast_void_calls(int c, int m)
{
#pragma cereal ensures return == 0
    (void)(c ? v(m) : v(m));
    return 0;
}
