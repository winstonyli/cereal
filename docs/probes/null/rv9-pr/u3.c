struct S { int *buf; int x; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; };
#pragma cereal ensures return == 0
int zw(struct W *w);
#pragma cereal ensures return == 0
int zl(struct L *l);
#pragma cereal ensures return == a
int first(int a, int b);
#pragma cereal ensures return == b
int second(int a, int b);
#pragma cereal requires x > 0
void pos(int x);
/* (a) value-&& as one operand, a call in the other */
int x_and(struct L *l)
{
    if (!l->next) return 0;
    pos((l->next != 0) && 1) ;
    return 0;
}
int x_and2(struct L *l)
{
    if (!l->next) return 0;
    int r = ((l->next != 0) && 1) + zl(l);
    pos(r);
    return 0;
}
int x_and3(struct L *l)
{
    if (!l->next) return 0;
    int r = zl(l) + ((l->next != 0) && 1);
    pos(r);
    return 0;
}
int x_or(struct L *l)
{
    if (!l->next) return 0;
    int r = ((l->next == 0) || 0) + zl(l);
    pos(1 - r);
    return 0;
}
/* (b) as call arguments */
int x_arg(struct L *l)
{
    if (!l->next) return 0;
    int r = first(l->next ? 1 : -3, zl(l));
    pos(r);
    return 0;
}
int x_arg2(struct L *l)
{
    if (!l->next) return 0;
    int r = second(zl(l) , l->next ? 1 : -3);
    pos(r);
    return 0;
}
int x_arg3(struct L *l)
{
    if (!l->next) return 0;
    int r = first(l->next ? 1 : -3, zl(l) ? 0 : 0);
    pos(r);
    return 0;
}
/* (c) comparison operands */
int x_cmp(struct L *l)
{
    if (!l->next) return 0;
    if ((l->next ? 1 : -3) == (zl(l) ? 1 : 1)) pos(-1);
    return 0;
}
/* (d) both orders, the model's order is "wrong" for the left-read-first, right-call-second spelling */
int x_both(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next ? 5 : -5) * (zl(l) ? 1 : 1);
    pos(r);
    return 0;
}
/* (e) pointer-field of a struct param through two levels */
int x_w(struct W *w)
{
    if (!w->s->buf) return 0;
    int r = (w->s->buf ? 0 : -3) + (zw(w) ? 1 : 2);
    pos(r);
    return 0;
}
/* (f) nullness read inside the arm, call in the condition: arm order fixed, fine */
int x_arm(struct L *l)
{
    if (!l->next) return 0;
    int r = zl(l) ? 1 : (l->next ? 7 : -7);
    pos(r);
    return 0;
}
/* (g) single operand: call first then read */
int x_seq(struct L *l)
{
    if (!l->next) return 0;
    zl(l);
    int r = l->next ? 7 : -7;
    pos(r);
    return 0;
}
/* (h) the same with int field array in the function: refused already? */
int zs(struct S *s);
int x_int(struct S *s)
{
    if (!s->buf) return 0;
    int r = (s->x ? 0 : -3) + (zs(s) ? 1 : 2);
    pos(r);
    return 0;
}
