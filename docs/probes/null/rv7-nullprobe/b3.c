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
struct B { int *buf; };
void clrb(struct B *b);
int zlb(struct B *b);
#pragma cereal requires q != 0
int needr(int *q);
/* ---- a pointer-typed value loaded from memory is a 64-bit BV: is it compared as if it were the NULL constant? ---- */
/* T: R */
int q201(struct S **ps, struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (*ps == s) return a[100];
    return 0;
}
/* T: R */
int q202(void **pp, struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (*pp == (void *)s) return a[100];
    return 0;
}
/* T: R */
int q203(int **pp, struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (pp[0] == b) return a[100];
    return 0;
}
/* T: R */
int q204(int **pp, struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (b == pp[1]) return a[100];
    return 0;
}
/* T: R */
int q205(int **pp, struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (!(*pp != b)) return a[100];
    return 0;
}
/* T: R */
int q206(struct PP *x, struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (*x->pp == b) return a[100];
    return 0;
}
/* T: R */
int q207(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    int *arr[2];
    arr[0] = 0;
    arr[1] = 0;
    if (arr[0] == b) return a[100];
    return 0;
}
/* T: D */
int q208(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *arr[2];
    arr[0] = 0;
    if (arr[0]) return a[100];
    return 0;
}
/* T: R */
int q209(int **pp, int *a)
{
#pragma cereal requires $len(a) >= 4
    *pp = 0;
    if (*pp) return a[100];
    return 0;
}
/* T: R */
int q210(int **pp, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (*pp) return 0;
    other(1);
    if (!*pp) return a[100];
    return 0;
}
/* T: R */
int q211(int **pp, int *a, int *e)
{
#pragma cereal requires $len(a) >= 4
    if (*pp != 0) return a[100];
    return 0;
}
/* T: R */
int q212(int **pp, int *a, int *e)
{
#pragma cereal requires $len(a) >= 4
    if (*pp == e) return a[100];
    return 0;
}
/* ---- the order of a nullness read in a live argument beside a call, no integer array (fa.len == 0) ---- */
/* T: NP */
int q220(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    return (c ? needr(b->buf) : 0) + zlb(b);
}
/* T: NP */
int q221(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    return (c && needr(b->buf)) + zlb(b);
}
/* T: NP */
int q222(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    return zlb(b) + (c ? needr(b->buf) : 0);
}
/* T: NP */
int q223(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    return (c || needr(b->buf)) + zlb(b);
}
/* T: NP */
int q224(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    int t = (c ? needr(b->buf + 1) : 2) + (zlb(b) ? 3 : 4);
    return t;
}
/* T: NP */
int q225(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    return needr(b->buf) + (c ? zlb(b) : 0);
}
/* T: NP */
int q226(struct B *b, int c)
{
    int *q = b->buf;
    if (!q) return 0;
    return (c ? 1 : 2) + needr(b->buf) + zlb(b);
}
/* the call reaching the lowered operand's own nullness read */
/* T: EN */
int q227(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    if (!q) return 0;
    return (b->buf ? 0 : 1) + (zlb(b) ? 0 : 0);
}
/* T: EN */
int q228(struct B *b, int c)
{
#pragma cereal ensures return == 0
    return (b->buf ? 0 : 1) + (zlb(b) ? 0 : 0);
}
/* T: EN */
int q229(struct B *b, int c)
{
#pragma cereal ensures return == 0
    if (!b->buf) return 1;
    return (b->buf ? 0 : 1) + (c ? 0 : 0) + zlb(b) * 0;
}
/* T: EN */
int q230(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    return (q ? 0 : 1) + (c ? 0 : 0) + (b->buf == 0 ? 0 : 1) * zlb(b);
}
/* nullness reads by other routes in a function with a call and a ?: */
/* T: EN */
int q231(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0) + (!b->buf);
    clrb(b);
    return z;
}
/* T: EN */
int q232(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    clrb(b);
    return !b->buf;
}
/* T: EN */
int q233(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    clrb(b);
    while (b->buf) { return 1; }
    return 0;
}
/* T: EN */
int q234(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    clrb(b);
    return (_Bool)b->buf;
}
/* T: EN */
int q235(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    clrb(b);
    return b->buf == 0;
}
/* T: EN */
int q236(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    clrb(b);
    return b->buf != (void *)0;
}
/* T: EN */
int q237(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    int *q = b->buf;
    clrb(b);
    return q == 0;
}
/* T: EN */
int q238(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int z = (c ? 0 : 0);
    int *q = b->buf;
    if (!q) return 0;
    clrb(b);
    return !b->buf + (q != 0);
}
/* T: EN */
int q239(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    if (!q) return 0;
    clrb(b);
    int *r = b->buf;
    return r == 0;
}
/* T: EN */
int q240(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    if (!q) return 0;
    clrb(b);
    int *r = b->buf;
    return !r;
}
/* T: EN */
int q241(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    if (!q) return 0;
    clrb(b);
    int *r = b->buf;
    return q != 0 && r == 0;
}
/* T: EN */
int q242(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    if (!q) return 0;
    clrb(b);
    int *r = b->buf;
    return (q != 0) & (r == 0);
}
/* T: EN */
int q243(struct B *b, int c)
{
#pragma cereal ensures return == 0
    int *q = b->buf;
    if (!q) return 0;
    clrb(b);
    int *r = b->buf;
    return (q != 0) * (r == 0);
}
/* ---- a struct with no integer field: no integer array, so the fa.len unseq arm is off ---- */
struct Z { struct Z *next; };
#pragma cereal requires q != 0
int needz2(struct Z *q);
void clrz(struct Z *z);
int zlz(struct Z *z);
/* T: NP */
int q250(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? needz2(z->next) : 0) + zlz(z);
}
/* T: NP */
int q251(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c && needz2(z->next)) + zlz(z);
}
/* T: NP */
int q252(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    int t = (c ? needz2(z->next) : 2) + (zlz(z) ? 3 : 4);
    return t;
}
/* T: NP */
int q253(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? 1 : 2) + needz2(z->next) + zlz(z);
}
/* T: NP */
int q254(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? 1 : 2) + zlz(z) + needz2(z->next);
}
/* T: NP */
int q255(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? needz2(z->next) : 2) + (c ? zlz(z) : 5);
}
/* T: NP */
int q256(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    int t = (c ? needz2(q) : 0);
    clrz(z);
    return t + needz2(z->next);
}
/* T: PP */
int q257(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    int t = (c ? needz2(q) : 0);
    clrz(z);
    return t + needz2(q);
}
/* T: EN */
int q258(struct Z *z, int c)
{
#pragma cereal ensures return == 0
    struct Z *q = z->next;
    if (!q) return 0;
    return (z->next ? 0 : 1) + zlz(z) * 0 + (c ? 0 : 0);
}
/* T: EN */
int q259(struct Z *z, int c)
{
#pragma cereal ensures return == 0
    return (c ? 0 : 0) + (z->next ? 1 : 0) + zlz(z) * 0;
}
