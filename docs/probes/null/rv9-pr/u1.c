struct S { int *buf; int x; };
#pragma cereal ensures return == 0
int zero(struct S *s);
#pragma cereal requires x > 0
void pos(int x);
/* model: left read before the call (non-null: 0), right 2 -> r = 2; reality (right operand first): zero(s) nulls buf, left reads NULL -> -3 */
int u_add(struct S *s)
{
    if (!s->buf) return 0;
    int r = (s->buf ? 0 : -3) + (zero(s) ? 1 : 2);
    pos(r);
    return 0;
}
int u_add2(struct S *s)
{
    if (!s->buf) return 0;
    int r = (zero(s) ? 1 : 2) + (s->buf ? 0 : -3);
    pos(r);
    return 0;
}
int u_sub(struct S *s)
{
    if (!s->buf) return 0;
    int r = (s->buf != 0) - (zero(s) ? 1 : 2);
    pos(r + 5);
    return 0;
}
#pragma cereal ensures return == a
int first(int a, int b);
int u_arg(struct S *s)
{
    if (!s->buf) return 0;
    int r = first(s->buf != 0, zero(s));
    pos(r);
    return 0;
}
int u_cmp(struct S *s)
{
    if (!s->buf) return 0;
    if ((s->buf == 0) == zero(s)) pos(-1);
    return 0;
}
int u_and(struct S *s)
{
    if (!s->buf) return 0;
    int r = (s->buf != 0) && zero(s);
    pos(-1 + r);
    return 0;
}
int u_plain(struct S *s)
{
    if (!s->buf) return 0;
    int r = (s->buf != 0) + zero(s);
    pos(r - 1);
    return 0;
}
int u_plain2(struct S *s)
{
    if (!s->buf) return 0;
    int r = zero(s) + (s->buf == 0);
    pos(r + 1);
    return 0;
}
