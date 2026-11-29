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
/* ---- statement expressions: blocks inside an expression with no ?: register ---- */
/* T: NP */
int q540(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return ({ int r = needz2(z->next); r; }) + zlz(z);
}
/* T: NP */
int q541(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return zlz(z) + ({ int r = needz2(z->next); r; });
}
/* T: NP */
int q542(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (({ int r = c; if (c) r = needz2(z->next); r; })) + zlz(z);
}
/* T: NP */
int q543(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    int t = ({ int r = 0; if (c) { r = needz2(z->next); } r; }) + zlz(z);
    return t;
}
/* T: NP */
int q544(struct Z *z, int c)
{
    struct Z *q = z->next;
    int t = ({ int r = fillz(z->next); r; }) + zlz(z);
    needz2(q);
    return t;
}
/* the same shapes with the call in the stmt expr, the read plain */
/* T: PP */
int q545(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    int t = ({ int r = zlz(z); r; }) + needz2(z->next);
    return t;
}
/* nested conditional through a for loop condition */
/* T: NP */
int q546(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    int i, t = 0;
    for (i = 0; i < c; i++) t += (c ? needz2(z->next) : 0) + zlz(z);
    return t;
}
/* the read in a while condition's value operand */
/* T: NP */
int q547(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    while ((c ? needz2(z->next) : 0) + zlz(z)) { c--; }
    return 0;
}
/* result passed on: the lowered value as a call argument */
int take2(int x, int y);
/* T: NP */
int q548(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return take2((c ? needz2(z->next) : 0), zlz(z));
}
/* T: NP */
int q549(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return take2(zlz(z), (c ? needz2(z->next) : 0));
}
/* the call inside the lowered arm after the read in a plain operand: pessimistic order, fine */
/* T: PP */
int q550(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return needz2(z->next) + (c ? zlz(z) : 0);
}
/* the requires of the callee read through an arg whose snapshot is an alias: fine */
/* T: PP */
int q551(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? needz2(q) : 0) + zlz(z);
}
/* two live args, one lowered operand */
int need2z(struct Z *a, struct Z *b);
/* T: NP */
int q552(struct Z *z, struct Z *y, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? needz2(z->next) : 0) + (c ? zlz(y) : 0);
}
/* T: NP */
int q553(struct Z *z, int c)
{
    struct Z *q = z->next;
    if (!q) return 0;
    return (c ? needz2(z->next) : 0) + (c ? zlz(z) : 0);
}
