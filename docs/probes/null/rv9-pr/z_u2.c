struct S { int *buf; int x; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; };
#pragma cereal ensures return == 0
int zw(struct W *w);
#pragma cereal ensures return == 0
int zl(struct L *l);
#pragma cereal ensures return == 0
int zs(struct S *s);
struct S *mk(void);
#pragma cereal requires x > 0
void pos(int x);
int v_w(struct W *w)
{
    if (!w->s) return 0;
    int r = (w->s ? 0 : -3) + (zw(w) ? 1 : 2);
    pos(r);
    return 0;
}
int v_w2(struct W *w)
{
    if (!w->s) return 0;
    int r = (w->s != 0) - (zw(w) ? 1 : 2);
    pos(r + 5);
    return 0;
}
int v_l(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next ? 0 : -3) + (zl(l) ? 1 : 2);
    pos(r);
    return 0;
}
int v_l2(struct L *l)
{
    if (!l->next) return 0;
    int r = (zl(l) ? 1 : 2) + (l->next ? 0 : -3);
    pos(r);
    return 0;
}
int v_l3(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next ? 0 : -3) + zl(l);
    pos(r);
    return 0;
}
int v_l4(struct L *l)
{
    if (!l->next) return 0;
    pos((l->next != 0) + zl(l));
    return 0;
}
int v_l5(struct L *l)
{
    if (!l->next) return 0;
    pos(zl(l) + 1 - (l->next == 0) * 5);
    return 0;
}
int v_l6(struct L *l)
{
    if (!l->next) return 0;
    pos(zl(l) + (l->next != 0));
    return 0;
}
int v_l7(struct L *l)
{
    if (!l->next) return 0;
    int r = 1;
    r = r + (l->next == 0) * 10 - zl(l);
    pos(1 - r);
    return 0;
}
int v_cres(void)
{
    struct S *t = mk();
    if (!t) return 0;
    pos(zs(t) + (t != 0));
    return 0;
}
int v_loc(struct L *l)
{
    struct S loc;
    int r;
    if (!loc.buf) return 0;
    r = (loc.buf != 0) + zs(&loc) - 1;
    pos(r + 1);
    return 0;
}
int v_loc2(struct S *s)
{
    struct S loc;
    if (!loc.buf) return 0;
    pos((loc.buf == 0) * 5 + zs(&loc) + 1 - 6 + 5);
    return 0;
}
