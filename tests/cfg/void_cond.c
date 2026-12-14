/* A void ?: lowers to branches and has no value node: no node of the graph keeps a kid for it (--verify-cfg reports one). */
void v(int);
int x;
void cast_void(int c)
{
    (void)(c ? (void)1 : (void)2);
}
void cast_calls(int c, int m)
{
    (void)(c ? v(m) : v(m));
}
void cast_twice(int c, int m)
{
    (void)(void)(c ? v(m) : v(m));
}
void comma_stmt(int c)
{
    (c ? v(1) : v(2)), x++;
}
void comma_left_cast(int c)
{
    (void)((void)(c ? v(1) : v(2)), 0);
}
void comma_void_right(int c)
{
    x++, (void)(c ? v(1) : v(2));
}
void stmt_expr(int c)
{
    ({ c ? v(1) : v(2); });
}
void stmt_expr_cast(int c)
{
    (void)({ (void)(c ? v(1) : v(2)); });
}
void ret_cast(int c)
{
    return (void)(c ? v(1) : v(2));
}
void ret_cond(int c)
{
    return c ? v(1) : v(2);
}
void nested(int c, int d)
{
    c ? (d ? v(1) : v(2)) : (d ? v(3) : v(4));
}
void nested_cast(int c, int d)
{
    (void)(c ? (void)(d ? v(1) : v(2)) : v(3));
}
void loop_cond(int c, int n)
{
    while ((c ? v(1) : v(2)), n--)
        x++;
}
void for_cond(int c, int n)
{
    for (; (void)(c ? v(1) : v(2)), n; n--)
        x++;
}
