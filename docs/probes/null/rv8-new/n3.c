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
int zls(struct S *s);
int clr(struct S *s);
int oks(struct S *s);
#pragma cereal ensures return == x
int first(int x, int y);
#pragma cereal ensures return == y
int second(int x, int y);
#pragma cereal requires q != 0
int need2(int *q, int k);
void *memset(void *, int, unsigned long);
void *memcpy(void *, const void *, unsigned long);
#pragma cereal ensures return != 0
int *retnn(void);
/* ---- D: spec reads of field args ---- */
/* T: NP */
int q950(struct S *s)
{
    if (!s->buf) return 0;
    clear(s);
    needf(s);
    return 0;
}
/* T: NP */
int q951(struct S *s)
{
    if (!s->buf) return 0;
    clear(s);
    need(s->buf);
    return 0;
}
/* T: NP */
int q952(struct S *s)
{
#pragma cereal requires s->buf != 0
    need2(s->buf, zls(s));
    return 0;
}
/* T: NP */
int q953(struct T *t)
{
    if (!t->in.buf) return 0;
    clr_t(t);
    need(t->in.buf);
    return 0;
}
/* T: NP */
int q954(struct W *w)
{
    if (!w->s->buf) return 0;
    clr_w(w);
    need(w->s->buf);
    return 0;
}
/* T: NP */
int q955(struct W *w)
{
    if (!w->s->buf) return 0;
    clr_w(w);
    needf(w->s);
    return 0;
}
/* T: NP */
int q956(struct S *s, int n)
{
#pragma cereal requires s->buf != 0
    int i;
    for (i = 0; i < n; i++) { needf(s); clear(s); }
    return 0;
}
/* T: PP */
int q957(struct S *s)
{
#pragma cereal requires s->buf != 0
    needf(s);
    return 0;
}
/* T: NP */
int q958(struct S *s, int c)
{
#pragma cereal requires s->buf != 0
    int t = zls(s) + (c ? 1 : 2);
    needf(s);
    return t;
}
/* T: NP */
int q959(struct S *s, int c)
{
#pragma cereal requires s->buf != 0
    int t = (c ? zls(s) : 0) + need2(s->buf, 0);
    return t;
}
/* T: NP */
int q960(struct S *s, int c)
{
#pragma cereal requires s->buf != 0
    int t = need2(s->buf, 0) + (c ? zls(s) : 0);
    return t;
}
/* T: NP */
int q961(struct S *s)
{
#pragma cereal requires s->buf == 0
    init(s);
    needz(s->buf);
    return 0;
}
/* T: NP */
int q962(struct S *s, int c)
{
#pragma cereal requires s->buf != 0
    if (c) clear(s);
    needf(s);
    return 0;
}
/* T: NP */
int q963(struct S *s, int c)
{
#pragma cereal requires s->buf != 0
    int t = c ? zls(s) : 0;
    needf(s);
    return t;
}
/* ---- E: call results ---- */
/* T: R */
int q964(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *p = mk();
    if (!p->buf) { init(p); if (p->buf) return a[100]; }
    return 0;
}
/* T: R */
int q965(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *g = getn();
    if (!g) return a[100];
    return 0;
}
/* T: R */
int q966(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *g = retnull();
    if (!g) return a[100];
    return 0;
}
/* T: D */
int q967(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *g = retnull();
    if (g) return a[100];
    return 0;
}
/* T: R */
int q968(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *g1 = getn();
    if (!g1) return 0;
    int *g2 = getn();
    if (!g2) return a[100];
    return 0;
}
/* T: R */
int q969(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    int *g = id(p);
    if (!g) return a[100];
    return 0;
}
/* T: R */
int q970(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *p = mk();
    if (!p->buf) return 0;
    other(1);
    if (!p->buf) return a[100];
    return 0;
}
/* T: R */
int q971(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (getb(s)) { if (!getb(s)) return a[100]; }
    return 0;
}
/* T: D */
int q972(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *g = getn();
    if (g) { other(1); if (!g) return a[100]; }
    return 0;
}
/* T: R */
int q973(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t) return a[100];
    return 0;
}
/* T: R */
int q974(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return a[100];
    return 0;
}
/* T: R */
int q975(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = w->s;
    if (!u) return a[100];
    return 0;
}
/* T: R */
int q976(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return a[100];
    return 0;
}
/* T: R */
int q977(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return a[100];
    return 0;
}
/* ---- F: names, casts, orientation ---- */
/* T: R */
int q978(struct S *s, int *a, int nul0, int nul1, int nul2, int nul3, int ab0, int ab1, int N1_r1, int N2_r1, int Nc1_0, int Nc2_0, int Nc1_1, int Nc2_1)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q979(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    int nul1 = 0, nul2 = 0, ab0 = 0, ab1 = 0, N1_r1 = 0, N2_r1 = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) { if (!s->buf) return a[100]; clear(s); }
    return nul1 + nul2 + ab0 + ab1 + N1_r1 + N2_r1;
}
/* T: R */
int q980(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if ((long)p != 0) return a[100];
    return 0;
}
/* T: R */
int q981(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clear(s);
    if ((long)s->buf == 0) return a[100];
    return 0;
}
/* T: R */
int q982(int n, int *a)
{
#pragma cereal requires $len(a) >= 4 && n != 0
    int *q = (int *)(long)n;
    if (q) return a[100];
    return 0;
}
/* T: R */
int q983(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    char *c8 = (char *)s->buf;
    if (!c8) return 0;
    clear(s);
    if (!s->buf) { if (c8) return a[100]; }
    return 0;
}
/* T: R */
int q984(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    void *v = s->buf;
    if (!v) return 0;
    clear(s);
    if (!s->buf) { if (v) return a[100]; }
    return 0;
}
/* T: R */
int q985(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b = s->buf != 0;
    if (!b) return 0;
    clear(s);
    if (!s->buf) { if (b) return a[100]; }
    return 0;
}
/* T: R */
int q986(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (p != NULL) return a[100];
    return 0;
}
/* T: R */
int q987(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (NULL != p) return a[100];
    return 0;
}
/* T: D */
int q988(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (p == NULL) return a[100];
    return 0;
}
/* T: D */
int q989(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (0 == p) return a[100];
    return 0;
}
/* T: R */
int q990(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (!(p == NULL)) return a[100];
    return 0;
}
/* T: R */
int q991(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (!!p) return a[100];
    return 0;
}
/* T: D */
int q992(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if (!!!p) return a[100];
    return 0;
}
/* T: R */
int q993(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p != 0
    if ((void *)0 != p) return a[100];
    return 0;
}
/* T: R */
int q994(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p == 0
    if (p == NULL) return a[100];
    return 0;
}
/* T: D */
int q995(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4 && p == 0
    if (p != NULL) return a[100];
    return 0;
}
/* T: R */
int q996(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf == 0
    init(s);
    if (s->buf) return a[100];
    return 0;
}
/* T: D */
int q997(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf == 0
    if (s->buf) return a[100];
    return 0;
}
/* T: R */
int q998(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf == 0
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q999(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = NULL;
    if (!q) return a[100];
    return 0;
}
/* ---- G: memory effects not through a plain call ---- */
/* T: R */
int q1000(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    memset(s, 0, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1001(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_memset(s, 0, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1002(struct S *s, struct S *s2, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_memcpy(s, s2, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1003(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    *(long *)s = 0;
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1004(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    *(int **)s = 0;
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1005(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    s->buf = 0;
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1006(struct S *s, struct S *s2, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    *s = *s2;
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1007(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *s2 = s;
    if (!s->buf) return 0;
    clear(s2);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1008(struct S *s, int *a, void (*fp)(struct S *))
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    fp(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1009(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c && zls(s)) { }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1010(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    switch (c) { case 1: clear(s); break; default: break; }
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q1011(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) return 0;
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1012(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = zls(s) + (c && s->buf == 0);
    return a[t * 100];
}
/* T: R */
int q1013(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = c ? s->buf : 0;
    if (!q) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* T: R */
int q1014(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clear(s);
    if (s->buf == NULL && c) return a[100];
    return 0;
}
/* ---- H: ensures of the function itself ---- */
/* T: EN */
int *q1015(struct S *s)
{
#pragma cereal ensures return != 0
    return s->buf;
}
/* T: EN */
int *q1016(struct S *s, int *a)
{
#pragma cereal requires a != 0
#pragma cereal ensures return != 0
    if (!s->buf) return a;
    clear(s);
    return s->buf;
}
/* T: EP */
int *q1017(struct S *s, int *a)
{
#pragma cereal requires a != 0
#pragma cereal ensures return != 0
    int *q = s->buf;
    if (!q) return a;
    clear(s);
    return q;
}
/* T: EN */
int *q1018(struct S *s)
{
#pragma cereal ensures return == 0
    if (!s->buf) return 0;
    clear(s);
    return s->buf;
}
/* T: EN */
int *q1019(struct S *s, int *a, int c)
{
#pragma cereal requires a != 0
#pragma cereal ensures return != 0
    int *q = s->buf;
    if (!q) return a;
    if (c) q = getn();
    return q;
}
