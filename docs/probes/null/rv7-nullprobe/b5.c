#define NULL ((void *)0)
struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; int v; };
struct PP { int **pp; int *q; char *cp; int k; };
union U { int i; char c; };
enum E { E0, E1 };
void init(struct S *s);
void clear(struct S *s);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_t(struct T *t);
void other(int k);
int ok(int k);
struct S *mk(void);
int *getb(struct S *s);
int *getn(void);
int *id(int *p);
void die(void) __attribute__((noreturn));
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);
#pragma cereal requires $len(q) >= 1
void needlen(int *q);
#pragma cereal requires q
void needc(int *q);
#pragma cereal requires !q
void needz(int *q);
#pragma cereal requires s->buf != 0
void needf(struct S *s);
#pragma cereal ensures s->buf != 0
void setf(struct S *s);
#pragma cereal requires q != 0
struct S *nns(struct S *q);
#pragma cereal ensures return == 0
int *retnull(void);
void takes_pp(int **q);
void takes_fp(void (*f)(void));
void takes_u(union U *u);
void takes_e(enum E *e);
void takes_c(char *c);
void takes_v(void *v);
void takes_s(struct S *s);
void takes_a(int (*arr)[4]);
void takes_i(int v);
int *two(int *x, int *y);
struct Z { struct Z *next; };
#pragma cereal requires q != 0
int needz2(struct Z *q);
#pragma cereal ensures p != 0
int fillz(struct Z *p);
void clrz(struct Z *z);
int zlz(struct Z *z);
struct Z *getz(struct Z *z);
/* ---- the ensures route: a hypothesis about a live argument's snapshot, order beside a call ---- */
/* T: NP */
int q260(struct Z *z, int c)
{
    struct Z *q = z->next;
    int t = (c ? fillz(z->next) : 0) + zlz(z);
    if (c) needz2(q);
    return t;
}
/* T: NP */
int q261(struct Z *z, int c)
{
    struct Z *q = z->next;
    int t = (c && fillz(z->next)) + zlz(z);
    if (c) needz2(q);
    return t;
}
/* T: NP */
int q262(struct Z *z, int c)
{
    struct Z *q = z->next;
    int t = zlz(z) + (c ? fillz(z->next) : 0);
    if (c) needz2(q);
    return t;
}
/* T: NP */
int q263(struct Z *z, int c)
{
    struct Z *q = z->next;
    int t = fillz(z->next);
    if (c) clrz(z);
    needz2(q);
    return t;
}
/* the plain order, a call after the read: sequenced, so the hypothesis holds */
/* T: PP */
int q264(struct Z *z, int c)
{
    struct Z *q = z->next;
    int t = fillz(z->next);
    clrz(z);
    needz2(q);
    return t;
}
/* T: NP */
int q265(struct Z *z, int c)
{
    struct Z *q = z->next;
    clrz(z);
    int t = fillz(z->next);
    needz2(q);
    return t;
}
/* the plain unlowered operands: refused by unseq */
/* T: NP */
int q266(struct Z *z, int c)
{
    return needz2(z->next) + zlz(z);
}
/* T: NP */
int q267(struct Z *z, int c)
{
    return zlz(z) + needz2(z->next);
}
/* the spec read of an alias is not live: sequenced at the bind */
/* T: PP */
int q268(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? needz2(q) : 0) + zlz(z);
}
/* T: NP */
int q269(struct Z *z, int c)
{
    struct Z *q = z->next;
    return (c ? needz2(q) : 0) + zlz(z);
}
/* T: NP */
int q270(struct Z *z, int c)
{
    struct Z *q = getz(z);
    return (c ? needz2(q) : 0) + zlz(z);
}
/* T: PP */
int q271(struct Z *z, int c)
{
    struct Z *q = getz(z);
    if (!q) return 0;
    return (c ? needz2(q) : 0) + zlz(z);
}
/* a field of the call result, a live read beside a call */
/* T: NP */
int q272(struct Z *z, int c)
{
    struct Z *q = getz(z);
    if (!q) return 0;
    struct Z *r = q->next;
    if (!r) return 0;
    return (c ? needz2(q->next) : 0) + zlz(z);
}
/* ---- pointer comparisons that stay refused, or are never wrong ---- */
/* T: R */
int q280(struct S *s, int *a, struct S *t)
{
#pragma cereal requires $len(a) >= 4
    if (s == t) return a[100];
    return 0;
}
/* T: R */
int q281(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = mk();
    if (s == u) return a[100];
    return 0;
}
/* T: R */
int q282(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf == a) return a[100];
    return 0;
}
/* T: R */
int q283(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = s->buf;
    if (q == r) return a[100];
    return 0;
}
/* T: R */
int q284(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf < a) return a[100];
    return 0;
}
/* T: R */
int q285(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (a == b) return a[100];
    return 0;
}
/* T: R */
int q286(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf == s->buf + 1) return 0;
    return a[100];
}
/* T: R */
int q287(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf == (void *)5) return a[100];
    return 0;
}
/* T: R */
int q288(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (a == (int *)(long)s->x) return a[100];
    return 0;
}
/* T: R */
int q289(struct S *s, int *a, long z)
{
#pragma cereal requires $len(a) >= 4
    if (s == (struct S *)z) return a[100];
    return 0;
}
/* T: R */
int q290(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((long)s == 0) return a[100];
    return 0;
}
/* T: R */
int q291(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    long z = (long)a;
    if (z == 0) return a[100];
    return 0;
}
/* ---- local struct objects ---- */
/* T: R */
int q295(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    if (!loc.buf) return 0;
    clear(&loc);
    if (!loc.buf) return a[100];
    return 0;
}
/* T: R */
int q296(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    int *q = loc.buf;
    if (!q) return 0;
    clear(&loc);
    if (!loc.buf && q) return a[100];
    return 0;
}
/* T: R */
int q297(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    init(&loc);
    if (loc.buf) return 0;
    return a[100];
}
/* T: R */
int q298(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc = { 0, 1 };
    if (loc.buf) return 0;
    return a[100];
}
/* T: R */
int q299(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc = { a, 1 };
    if (!loc.buf) return a[100];
    return 0;
}
/* T: R */
int q300(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    struct S *p = &loc;
    if (!p->buf) return a[100];
    return 0;
}
/* T: D */
int q401(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    struct S *p = &loc;
    if (!p) return a[100];
    return 0;
}
/* T: R */
int q402(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct T t;
    if (!t.in.buf) return 0;
    clr_t(&t);
    if (!t.in.buf) return a[100];
    return 0;
}
/* T: R */
int q403(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc[2];
    if (!loc[0].buf) return 0;
    clear(&loc[0]);
    if (!loc[0].buf) return a[100];
    return 0;
}
/* T: R */
int q404(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc[2];
    if (!loc[1].buf) return 0;
    clear(&loc[1]);
    if (!loc[1].buf) return a[100];
    return 0;
}
/* a struct copy carrying the pointer */
/* T: R */
int q405(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc = *s;
    if (!loc.buf) return 0;
    clear(s);
    if (!s->buf && loc.buf) return a[100];
    return 0;
}
/* T: R */
int q406(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    loc = *s;
    if (!loc.buf) return 0;
    clear(s);
    if (!s->buf && loc.buf) return a[100];
    return 0;
}
/* ---- returns and results ---- */
/* T: R */
int q410(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = getb(s);
    int *q = getb(s);
    if (p && q && !p) return 0;
    if (!p && q) return a[100];
    return 0;
}
/* T: R */
int q411(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    struct S *u = mk();
    int *q = t->buf;
    if (!q) return 0;
    clear(t);
    if (!t->buf && q) return a[100];
    return 0;
}
/* T: R */
int q412(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    int *q = t->buf;
    if (!q) return 0;
    clear(s);
    if (!t->buf && q) return a[100];
    return 0;
}
/* T: R */
int q413(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t->buf) return 0;
    clear(s);
    if (!t->buf) return a[100];
    return 0;
}
/* T: R */
int q414(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t->buf) return 0;
    other(2);
    if (!t->buf) return a[100];
    return 0;
}
/* T: R */
int q415(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s->buf) return 0;
    clr_w(w);
    if (!w->s->buf) return a[100];
    return 0;
}
/* T: R */
int q416(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s->buf) return 0;
    clear(w->s);
    if (!w->s->buf) return a[100];
    return 0;
}
/* T: R */
int q417(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = w->s;
    if (!t->buf) return 0;
    clear(t);
    if (!t->buf) return a[100];
    return 0;
}
/* T: R */
int q418(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = w->s;
    if (!t) return 0;
    int *q = t->buf;
    if (!q) return 0;
    clear(w->s);
    if (!t->buf && q) return a[100];
    return 0;
}
/* T: R */
int q419(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    clr_w(w);
    if (!w->s) return a[100];
    return 0;
}
/* T: R */
int q420(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return 0;
    clr_l(l);
    if (!l->next->next) return a[100];
    return 0;
}
/* T: R */
int q421(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *n = l->next;
    if (!n) return 0;
    struct L *m = n->next;
    if (!m) return 0;
    clr_l(l);
    if (!n->next && m) return a[100];
    return 0;
}
