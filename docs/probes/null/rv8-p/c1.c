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
/* ---- G1: spec reads of live arguments, order beside lowered operands and calls ---- */
/* T: R */
int q600(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = (c ? 1 : 2) + zls(s);
    if (!s->buf) return a[100];
    return t;
}
/* T: R */
int q601(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    other(1);
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q602(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q603(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    if (!s->buf) return a[100];
    other(1);
    return 0;
}
/* a spec read in a function with a call and a ?: (hole 3): refused or translated, never wrong */
/* T: PP */
int q604(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = (c ? 1 : 2) + zls(s);
    need(a);
    return t;
}
/* T: R */
int q605(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q606(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q607(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    fill(q);
    if (!q) return a[100];
    return 0;
}
/* T: NP */
int q608(struct S *s)
{
    need(s->buf);
    return 0;
}
/* T: NP */
int q609(struct S *s)
{
    if (!s->buf) return 0;
    other(1);
    need(s->buf);
    return 0;
}
/* T: PP */
int q610(struct S *s)
{
    if (!s->buf) return 0;
    need(s->buf);
    return 0;
}
/* T: PP */
int q611(struct S *s)
{
    int *q = s->buf;
    if (!q) return 0;
    other(1);
    need(q);
    return 0;
}
/* T: PP */
int q612(struct S *s)
{
    int *q = s->buf;
    other(1);
    if (!q) return 0;
    need(q);
    return 0;
}
/* T: NP */
int q613(struct S *s)
{
    int *q = s->buf;
    other(1);
    if (!s->buf) return 0;
    need(q);
    return 0;
}
/* ---- two aliases of one field, alias of alias ---- */
/* T: PP */
int q614(struct S *s)
{
    int *q = s->buf;
    int *r = s->buf;
    if (!q) return 0;
    need(r);
    return 0;
}
/* T: NP */
int q615(struct S *s)
{
    int *q = s->buf;
    other(1);
    int *r = s->buf;
    if (!q) return 0;
    need(r);
    return 0;
}
/* T: PP */
int q616(struct S *s)
{
    int *q = s->buf;
    int *r = q;
    if (!r) return 0;
    need(q);
    return 0;
}
/* T: PP */
int q617(struct S *s)
{
    int *q = s->buf;
    int *r = q;
    other(1);
    if (!r) return 0;
    need(q);
    return 0;
}
/* T: NP */
int q618(struct S *s)
{
    int *q = s->buf;
    int *r = q;
    other(1);
    if (!s->buf) return 0;
    need(r);
    return 0;
}
/* ---- ensures on the field ---- */
/* T: EN */
int q619(struct S *s)
{
#pragma cereal ensures s->buf != 0
    clear(s);
    return 0;
}
/* T: EN */
int q620(struct S *s, int c)
{
#pragma cereal ensures s->buf != 0
    int t = (c ? 1 : 2) + zls(s);
    return t;
}
/* T: EP */
int q621(struct S *s)
{
#pragma cereal requires s->buf != 0
#pragma cereal ensures s->buf != 0
    return s->x;
}
/* T: EN */
int q622(struct S *s)
{
#pragma cereal requires s->buf != 0
#pragma cereal ensures s->buf != 0
    other(1);
    return s->x;
}
