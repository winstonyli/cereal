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
/* ---- A: aliases across joins ---- */
/* T: R */
int q901(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) clear(s);
    if (!q) return 0;
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* T: R */
int q902(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) other(1);
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q903(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    if (c) other(1);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q904(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf) { if (r) return a[100]; }
    return 0;
}
/* T: R */
int q906(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = q;
    if (!r) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* T: R */
int q907(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    q = NULL;
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q908(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    if (c) q = getn();
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q909(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    p = getn();
    if (!p) return a[100];
    return 0;
}
/* T: R */
int q910(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *p = l;
    while (p) p = p->next;
    if (!p) return a[100];
    return 0;
}
/* T: R */
int q911(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *p = l->next;
    if (!p) return 0;
    p = p->next;
    if (!p) return a[100];
    return 0;
}
/* T: R */
int q912(struct L *l, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    struct L *p = l;
    int i;
    for (i = 0; i < n; i++) { if (!p) return 0; p = p->next; }
    if (!p) return a[100];
    return 0;
}
/* ---- B: loops with calls ---- */
/* T: R */
int q913(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    int *q = s->buf;
    if (!q) return 0;
    for (i = 0; i < n; i++) clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* T: R */
int q914(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) { if (!s->buf) return a[100]; clear(s); }
    return 0;
}
/* T: R */
int q915(struct S *s, int *a, int n, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) {
        if (i == 0 && !s->buf) return 0;
        if (!s->buf) return a[100];
        if (c) continue;
        clear(s);
    }
    return 0;
}
/* T: R */
int q916(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i, j;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) for (j = 0; j < n; j++) { if (!s->buf) return a[100]; clear(s); }
    return 0;
}
/* T: R */
int q917(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    do { if (!s->buf) return a[100]; } while (ok(1));
    return 0;
}
/* T: R */
int q918(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    while (1) { if (!s->buf) return a[100]; if (c) break; other(1); }
    return 0;
}
/* T: R */
int q919(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) other(i);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q921(int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { int *g = getn(); if (i == 1 && !g) return a[100]; if (!g) return 0; }
    return 0;
}
/* T: R */
int q923(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
again:
    if (!s->buf) return a[100];
    clear(s);
    if (c) goto again;
    return 0;
}
/* T: R */
int q924x(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) {
        int *q = s->buf;
        if (!q) return 0;
        clear(s);
        if (!s->buf) { if (q) return a[100]; }
    }
    return 0;
}
/* T: R */
int q925x(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    int *q = s->buf;
    if (!q) return 0;
    for (i = 0; i < n; i++) { if (!s->buf) { if (q) return a[100]; } other(i); }
    return 0;
}
/* T: D */
int q926x(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    int *q = s->buf;
    if (!q) return 0;
    for (i = 0; i < n; i++) { if (!q) return a[100]; other(i); }
    return 0;
}
/* ---- C: statement expressions ---- */
/* T: NP */
int q927(struct Z *z)
{
#pragma cereal requires z->next != 0
    int t = ({ int r = needz2(z->next); r; }) + zlz(z);
    return t;
}
/* T: NP */
int q928(struct Z *z)
{
#pragma cereal requires z->next != 0
    int t = zlz(z) + ({ int r = needz2(z->next); r; });
    return t;
}
/* T: NP */
int q929(struct Z *z)
{
#pragma cereal requires z->next != 0
    int t = ({ int u = ({ int r = needz2(z->next); r; }); u; }) + zlz(z);
    return t;
}
/* T: NP */
int q930(struct Z *z)
{
#pragma cereal requires z->next != 0
    other(({ int r = needz2(z->next); r; }) + zlz(z));
    return 0;
}
/* T: NP */
int q931(struct Z *z)
{
#pragma cereal requires z->next != 0
    if (({ int r = needz2(z->next); r; }) + zlz(z)) return 1;
    return 0;
}
/* T: NP */
int q932(struct Z *z, int n)
{
#pragma cereal requires z->next != 0
    int i, t = 0;
    for (i = 0; i < n; i++) { t += ({ int r = needz2(z->next); r; }) + zlz(z); }
    return t;
}
/* T: R */
int q933(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = ({ clear(s); 0; }) + (s->buf == 0);
    if (t) return a[100];
    return 0;
}
/* T: R */
int q934(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = (s->buf == 0) + ({ clear(s); 0; });
    if (t) return a[100];
    return 0;
}
/* T: R */
int q935(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    return a[({ int r = s->x; r; }) * 100 + (zls(s) & 0)];
}
/* T: NP */
int q936(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = ({ int r = 0; if (c) r = needz2(z->next); r; }) + zlz(z);
    return t;
}
/* T: NP */
int q937(struct Z *z, int n)
{
#pragma cereal requires z->next != 0
    int t = ({ int r = 0, i; for (i = 0; i < n; i++) r += needz2(z->next); r; }) + zlz(z);
    return t;
}
/* T: NP */
int q938(struct Z *z)
{
#pragma cereal requires z->next != 0
    int t = (1 + ({ int r = needz2(z->next); r; })) * (zlz(z) + 2);
    return t;
}
/* T: NP */
int q939(struct S *s, int c)
{
#pragma cereal requires s->buf != 0
    int t = ({ int r = need2(s->buf, 0); r; }) + zls(s);
    return t;
}
