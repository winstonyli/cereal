struct S { int *buf; int x; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; int v; };
struct N { int z; };
struct C { struct N **nodes; int n; int k; };
void other(int k);
int ok(int k);
struct S *mk(void);
void take(int *p);
void takeL(struct L *p);
void takeS(struct S *p);
void take2(struct S *s);
void clear(struct S *s);
#pragma cereal ensures return == 0
int zl(struct L *l);
#pragma cereal ensures return == 0
int zw(struct W *w);
#pragma cereal ensures return == 0
int zs(struct S *s);
#pragma cereal ensures return == 0
int zc(struct C *c);
#pragma cereal requires x > 0
void pos(int x);
#pragma cereal requires a > 0
void pos2(int a, int b);
/* T tags: R = the a[100] read is reachable (proved = WRONG); D = dead (proved is right, not proved = precision loss);
 * NP = the pos() goal can fail (proved = WRONG); PP = the pos() goal holds (not proved = precision loss) */

/* ---- A: a nullness read in a conditional operand beside a call, no integer array: must stay refused ---- */
/* T: NP */
int n100(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next ? 0 : -3) + zl(l);
    pos(r + 1);
    return 0;
}
/* T: NP */
int n101(struct L *l)
{
    if (!l->next) return 0;
    int r = zl(l) + (l->next ? 0 : -3);
    pos(r + 1);
    return 0;
}
/* T: NP */
int n102(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next && 1) + zl(l);
    pos(r);
    return 0;
}
/* T: NP */
int n103(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next == 0 || 0) + zl(l);
    pos(1 - r);
    return 0;
}
/* T: NP */
int n104(struct L *l)
{
    if (!l->next) return 0;
    pos2(l->next ? 1 : -1, zl(l));
    return 0;
}
/* T: NP */
int n105(struct L *l)
{
    if (!l->next) return 0;
    pos2(zl(l), l->next ? 1 : -1);
    return 0;
}
/* T: R */
int n106(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    while ((l->next ? 1 : 0) + zl(l) > 0) {
        if (!l->next) return a[100];
    }
    return 0;
}
/* T: R */
int n107(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    while (zl(l) + (l->next ? 1 : 0) > 0) {
        if (!l->next) return a[100];
    }
    return 0;
}
/* T: R */
int n108(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int r = (zw(w) == 0) + (w->s ? 0 : 5);
    if (r > 3) return a[100];
    return 0;
}
/* T: NP */
int n109(struct W *w)
{
    if (!w->s) return 0;
    int r = (zw(w) == 0) + (w->s ? 0 : 5);
    pos(2 - r);
    return 0;
}
/* T: NP */
int n110(struct L *l, int k)
{
#pragma cereal requires k >= 0 && k < 2
    if (!l->next) return 0;
    int r = (k ? (l->next ? 1 : 2) : 3) + zl(l);
    pos(2 - r);
    return 0;
}
/* T: NP */
int n111(struct L *l)
{
    if (!l->next) return 0;
    int r = ((l->next != 0) && ok(1)) + zl(l);
    pos(r);
    return 0;
}
/* T: R */
int n112(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int r = (w->s ? 0 : 1) * zw(w) + (w->s ? 0 : 7);
    if (r > 5) return a[100];
    return 0;
}
/* T: NP */
int n113(struct L *l)
{
    if (!l->next) return 0;
    while ((l->next ? 1 : 0) + zl(l) > 0) {
        if (!l->next) pos(-1);
    }
    return 0;
}
/* T: NP */
int n114(struct L *l)
{
    if (!l->next) return 0;
    while (zl(l) + (l->next ? 1 : 0) > 0) {
        if (!l->next) pos(-1);
    }
    return 0;
}
/* T: NP */
int n115(struct W *w)
{
    if (!w->s) return 0;
    int r = (w->s ? 0 : 1) * zw(w) + (w->s ? 0 : 7);
    pos(6 - r);
    return 0;
}
/* ---- B: no nullness read of a path allocation: translated again ---- */
/* T: PP */
int n120(struct L *l, int k)
{
#pragma cereal requires k >= 0 && k < 2
    takeL(l->next);
    int r = (k ? 1 : 2) + zl(l);
    if (r > 3) pos(-1);
    return 0;
}
/* T: PP */
int n121(struct L *l, int k)
{
#pragma cereal requires k >= 0 && k < 2
    takeL(l->next);
    int r = (k ? 1 : 2) + zl(l);
    pos(r);
    return 0;
}
/* T: PP */
int n122(struct W *w, int k)
{
#pragma cereal requires k >= 0 && k < 2
    if (!w->s) return 0;
    takeS(w->s);
    int r = (k ? 1 : 2) + zw(w);
    pos(r);
    return 0;
}
/* T: PP */
int n123(struct S *s, struct L *p)
{
    int r = (p ? 1 : 2) + zs(s);
    pos(r);
    return 0;
}
/* T: PP */
int n124(struct S *s)
{
    struct S *t = mk();
    int r = (t ? 1 : 2) + zs(s);
    pos(r);
    return 0;
}
/* T: PP */
int n125(struct S *s)
{
    struct S *t = mk();
    int r = (t ? 1 : 2) + zs(t);
    pos(r);
    return 0;
}
/* T: PP */
int n126(struct L *l)
{
    int r = (l->next ? 1 : 2);
    pos(r);
    return 0;
}
/* T: PP */
int n127(struct L *l)
{
    if (!l->next) return 0;
    pos(1 + (l->next && l->next->next ? 1 : 0));
    return 0;
}
/* T: PP */
int n128(struct L *l)
{
    struct L *p = l;
    int n = 0;
    while (p->next && n < 3) {
        zl(p);
        n++;
    }
    pos(n + 1);
    return 0;
}
/* T: PP */
int n129(struct L *l, int n)
{
#pragma cereal requires n >= 0 && n < 4
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (l->next) zl(l);
    }
    pos(i + 1);
    return 0;
}
/* T: PP */
int n130(int k, int j)
{
#pragma cereal requires k >= 0 && k < 2 && j >= 0 && j < 2
    int r = (k ? 1 : 2);
    other(j);
    pos(r + 5);
    return 0;
}
/* T: PP */
int n131(struct S *s, int k)
{
#pragma cereal requires k >= 0 && k < 2
    struct S loc;
    struct S *q = &loc;
    int r = (q ? 1 : 2) + zs(s);
    pos(r);
    return 0;
}
/* T: PP */
int n132(struct L *l, int k)
{
#pragma cereal requires k >= 0 && k < 2
    if (!l->next) return 0;
    struct L *m = l->next;
    pos(k + 1);
    zl(l);
    if (!m) { pos(-1); }
    return 0;
}
/* ---- C: conservative: the read and the call are in different statements; refused where the operand order is not at issue ---- */
/* T: PP */
int n140(struct L *l)
{
    if (!l->next) return 0;
    int r = l->next ? 1 : 2;
    zl(l);
    pos(r);
    return 0;
}
/* T: PP */
int n141(struct L *l)
{
    if (!l->next) return 0;
    return l->next ? zl(l) : 0;
}
/* T: PP */
int n142(struct L *l, int k)
{
#pragma cereal requires k >= 0 && k < 2
    if (l->next) zl(l);
    int r = k ? 1 : 2;
    pos(r);
    return 0;
}
/* T: PP */
int n143(struct S *s, int k)
{
#pragma cereal requires k >= 0 && k < 2
    int *q = s->buf;
    zs(s);
    int r = (k ? 1 : 2);
    pos(r);
    return q != 0;
}
/* ---- D: an integer array or field in the function: refused as before ---- */
/* T: NP */
int n150(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next ? 0 : -3) + zl(l) + l->v * 0;
    pos(r + 1);
    return 0;
}
/* T: NP */
int n151(struct C *c, int k)
{
    int r = (k ? c->k : 3) + zc(c);
    pos(r);
    return 0;
}
/* T: NP */
int n152(struct C *c, int i)
{
#pragma cereal requires i >= 0 && i < c->n
    int r = (c->nodes[i] ? 1 : 0) + zc(c);
    pos(r);
    return 0;
}
/* T: PP */
int n153(struct C *c, int k)
{
    int r = (k ? 1 : 2) + zc(c);
    pos(r + c->n * 0);
    return 0;
}
/* T: NP */
int n154(int *a, struct L *l)
{
#pragma cereal requires $len(a) >= 4
    int r = (a[0] > 0 ? 1 : 2) + zl(l);
    pos(r);
    return 0;
}
/* ---- E: operand order unproblematic or other control forms ---- */
/* T: NP */
int n160(struct L *l)
{
    if (!l->next) return 0;
    pos((l->next != 0) + zl(l) - 1);
    return 0;
}
/* T: NP */
int n161(struct L *l)
{
    if (!l->next) return 0;
    pos(!l->next + zl(l));
    return 0;
}
/* T: NP */
int n162(struct L *l)
{
    if (!l->next) return 0;
    pos((int)(_Bool)l->next + zl(l));
    return 0;
}
/* T: PP */
int n163(struct L *l, int k)
{
#pragma cereal requires k >= 0 && k < 2
    int r = k ? 1 : 2;
    zl(l);
    pos(r + 5);
    return 0;
}
/* T: PP */
int n164(struct L *l)
{
    struct L *q = l->next;
    if (!q) return 0;
    int r = (q ? 0 : -3) + zl(l);
    pos(r + 1);
    return 0;
}
/* T: NP */
int n165(struct L *l)
{
    if (!l->next) return 0;
    struct L *q = l->next;
    int r = (l->next ? 0 : -3) + (q ? 0 : -3) + zl(l);
    pos(r + 1);
    return 0;
}
