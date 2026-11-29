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
/* T: NP */
int q1500(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = (c ? zlz(z) : 0) + needz2(z->next);
    return t;
}
/* T: NP */
int q1501(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = needz2(z->next) + (c ? zlz(z) : 0);
    return t;
}
/* T: NP */
int q1502(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = (c && zlz(z)) + needz2(z->next);
    return t;
}
/* T: NP */
int q1503(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = (c || zlz(z)) + needz2(z->next);
    return t;
}
/* T: NP */
int q1504(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = c ? zlz(z) : 0;
    needz2(z->next);
    return t;
}
/* T: PP */
int q1505(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = c ? 1 : 0;
    needz2(z->next);
    return t;
}
/* T: PP */
int q1506(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    struct Z *n = z->next;
    int t = (c ? zlz(z) : 0) + needz2(n);
    return t;
}
/* T: NP */
int q1507(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = (c ? zlz(z) : 0) + (z->next != 0);
    if (!t) return needz2(z->next);
    return 0;
}
/* T: NP */
int q1508(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    clrz(z);
    int t = c ? 1 : 2;
    return needz2(z->next) + t;
}
/* T: NP */
int q1509(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = c ? 1 : 2;
    clrz(z);
    return needz2(z->next) + t;
}
/* T: NP */
int q1510(struct Z *z, int c)
{
#pragma cereal requires z->next != 0
    int t = (c ? 1 : 2) + zlz(z);
    return needz2(z->next) + t;
}
/* T: R */
int q1511(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = (c ? 1 : 2) + zlz(z);
    if (!z->next) return a[100];
    return t;
}
/* T: R */
int q1512(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = c ? 1 : 2;
    clrz(z);
    if (!z->next) return a[100];
    return t;
}
/* T: R */
int q1513(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    clrz(z);
    int t = c ? 1 : 2;
    if (!z->next) return a[100];
    return t;
}
/* T: R */
int q1514(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = c ? clrz(z), 1 : 2;
    if (!z->next) return a[100];
    return t;
}
/* T: R */
int q1515(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = 0;
    if (c) { clrz(z); t = 1; }
    if (!z->next && (c || t)) return a[100];
    return t;
}
/* T: R */
int q1516(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = (c && z->next != 0) + zlz(z);
    return a[t * 100];
}
/* T: R */
int q1517(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = zlz(z) + (c && z->next == 0);
    return a[t * 100];
}
/* T: R */
int q1518(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = (z->next == 0) + (c ? zlz(z) : 0);
    return a[t * 100];
}
/* T: R */
int q1519(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = (c ? zlz(z) : 0) + (z->next == 0);
    return a[t * 100];
}
/* T: R */
int q1520(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = (c ? zlz(z) : 0) + (z->next ? 0 : 1);
    return a[t * 100];
}
/* T: R */
int q1521(struct Z *z, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && z->next != 0
    int t = (c ? zlz(z) : 0);
    int u = (z->next ? 0 : 1);
    return a[(t + u) * 100];
}
