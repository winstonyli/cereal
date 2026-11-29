struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; int v; };
void init(struct S *s);
void clear(struct S *s);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_t(struct T *t);
void other(int k);
int ok(int k);
struct S *mk(void);
int *getb(struct S *s);
void die(void) __attribute__((noreturn));
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);
#pragma cereal ensures return == 0
int zl(struct L *l);
#pragma cereal ensures return == 0
int zw(struct W *w);
#pragma cereal requires x > 0
void pos(int x);
/* ---- hole 2: a nullness read in a ?: or && operand beside a call, a function with no integer array ---- */
/* T: NP */
int n67(struct L *l)
{
    if (!l->next) return 0;
    int r = (l->next ? 0 : -3) + (zl(l) ? 1 : 2);
    pos(r);
    return 0;
}
/* T: NP */
int n68(struct W *w)
{
    if (!w->s) return 0;
    int r = (zw(w) ? 1 : 2) + (w->s ? 0 : -3);
    pos(r);
    return 0;
}
/* T: NP */
int n69(struct W *w)
{
    if (!w->s) return 0;
    int r = ((w->s != 0) && zw(w) == 0) ? 0 : -1;
    pos(r + 1);
    return 0;
}
/* T: NP */
int n70(struct L *l)
{
    if (!l->next) return 0;
    int r = (zl(l) == 0 && l->next != 0) ? 5 : -5;
    pos(r);
    return 0;
}
/* ---- more loop and flow shapes ---- */
/* T: D */
int n71(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    while (ok(1)) {
        int *q = s->buf;
        if (q) { clear(s); if (!q) return a[100]; }
    }
    return 0;
}
/* T: R */
int n72(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    while (ok(1)) {
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
/* T: R */
int n73(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        struct S *t = mk();
        if (!t->buf) continue;
        clear(t);
        if (!t->buf) return a[100];
    }
    return 0;
}
/* T: R */
int n74(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    struct W *w2 = w;
    int *q = w2->s->buf;
    clr_w(w);
    if (q && !w->s) return a[100];
    return 0;
}
/* T: R */
int n75(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = s;
    int *q = u->buf;
    clear(s);
    if (q && !s->buf) return a[100];
    return 0;
}
/* T: D */
int n76(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    while (ok(2)) { other(3); }
    if (!q) return a[100];
    return 0;
}
/* T: R */
int n77(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    while (ok(2)) { other(3); }
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int n78(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
/* T: PP */
int n79(struct S *s)
{
    int *q = s->buf;
    if (!q) return 0;
    need(q);
    clear(s);
    return 0;
}
/* T: PP */
int n80(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        if (!q) continue;
        clear(s);
        need(q);
    }
    return 0;
}
/* T: NP */
int n81(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) continue;
        clear(s);
        need(s->buf);
    }
    return 0;
}
/* T: R */
int n82(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    int *q = p;
    int *r = q;
    clear(s);
    if (r && !s->buf) return a[100];
    return 0;
}
/* T: R */
int n83(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    clear(s);
    int *q = p;
    int *r = s->buf;
    if (q && !r) return a[100];
    return 0;
}
/* T: R */
int n84(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) {
        int *q = s->buf;
        clear(s);
        if (q && !s->buf) return a[100];
    } else {
        int *q = s->buf;
        other(1);
        if (!q) return 0;
    }
    return 0;
}
/* T: R */
int n85(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    int *q = s->buf;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!q) return 0;
        clear(s);
        if (!s->buf) return a[100];
    }
    return 0;
}
