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
/* T: R */
int q1400(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    do { int *q = s->buf; if (!q) return 0; clear(s); if (!s->buf) { if (q) return a[100]; } } while (ok(1));
    return 0;
}
/* T: R */
int q1401(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { int *q = s->buf; if (!q) return 0; clear(s); if (!s->buf) { if (q) return a[100]; } }
    return 0;
}
/* T: R */
int q1402(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { int *q = s->buf; if (i > 0 && !q) return a[100]; if (!q) return 0; clear(s); }
    return 0;
}
/* T: D */
int q1403(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    while (s->buf) { clear(s); }
    if (s->buf) return a[100];
    return 0;
}
/* T: D */
int q1404(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    while (!s->buf) { init(s); }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1405(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    while (!s->buf) { init(s); }
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1406(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { if (!s->buf) break; clear(s); }
    if (s->buf) return a[100];
    return 0;
}
/* T: R */
int q1407(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { if (s->buf) continue; init(s); }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1408(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) { if (i == 3) clear(s); }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1409(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { if (!s->buf) return 0; }
    clear(s);
    for (i = 0; i < n; i++) { if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int q1410(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < n; i++) { if (s->buf) break; }
    clear(s);
    for (i = 0; i < n; i++) { if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int q1411(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    while (1) { if (s->buf) break; other(1); }
    while (1) { if (!s->buf) return a[100]; other(2); }
    return 0;
}
/* T: R */
int q1412(struct S *s, struct S *t, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf || !t->buf) return 0;
    for (i = 0; i < n; i++) { clear(t); }
    if (!t->buf) return a[100];
    return 0;
}
/* T: R */
int q1413(struct W *w, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) { if (!w->s->buf) return a[100]; clr_w(w); }
    return 0;
}
/* T: R */
int q1414(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    int b = s->buf != 0;
    for (i = 0; i < n; i++) { if (b && !s->buf) return a[100]; other(1); }
    return 0;
}
/* T: R */
int q1415(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    int *q = s->buf;
    for (i = 0; i < n; i++) { if (q && !s->buf) return a[100]; other(1); }
    return 0;
}
/* T: R */
int q1416(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) { if (!s->buf) return a[100]; other(1); }
    return 0;
}
/* T: R */
int q1417(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) { other(1); if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int q1418(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int i = 0;
    while (i < n) { i++; if (!s->buf) return a[100]; }
    clear(s);
    return 0;
}
