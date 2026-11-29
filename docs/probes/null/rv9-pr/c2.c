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
/* ---- G2: statement expressions of every flavour.  requires s->x == 0: the read is 0 unless a call ran first ---- */
/* T: R */
int q640(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = first(({ int r = s->x; r; }), clr(s));
    if (t != 0) return a[100];
    return 0;
}
/* T: R */
int q641(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = second(clr(s), ({ int r = s->x; r; }));
    if (t != 0) return a[100];
    return 0;
}
/* nested */
/* T: R */
int q642(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = first(({ int k = ({ int r = s->x; r; }); k; }), clr(s));
    if (t != 0) return a[100];
    return 0;
}
/* an if inside */
/* T: R */
int q643(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = first(({ int r = 0; if (c) r = s->x; r; }), clr(s));
    if (t != 0) return a[100];
    return 0;
}
/* a loop inside */
/* T: R */
int q644(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = first(({ int r = 0; int i; for (i = 0; i < 2; i++) { r = s->x; } r; }), clr(s));
    if (t != 0) return a[100];
    return 0;
}
/* the call is in the statement expression, the read beside it (the read may run first, or last) */
/* T: R */
int q645(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = second(({ clr(s); 1; }), s->x);
    if (t == 0) return 0;
    return a[100];
}
/* stmt expr as a condition operand: the read in an && right operand after the stmt expr call: sequenced, a[100] reachable */
/* T: R */
int q646(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    if (({ clr(s); 1; }) && s->x != 0) return a[100];
    return 0;
}
/* stmt expr value used as an operand of a comparison beside a call */
/* T: R */
int q647(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    if (({ int r = s->x; r; }) == clr(s)) return 0;
    return a[100];
}
/* a nullness read in a stmt expr, a call as sibling: requires buf != 0 so r is 1 for the evaluator, 0 if clr runs first */
/* T: R */
int q648(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = first(({ int *p = s->buf; int r = 0; if (p) r = 1; r; }), oks(s));
    if (t == 0) return a[100];
    return 0;
}
/* T: R */
int q649(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = first(({ int r = 0; if (s->buf) r = 1; r; }), oks(s));
    if (t == 0) return a[100];
    return 0;
}
/* the stmt expr is the whole statement's value, nothing beside it: sequenced, a[100] dead given the requires */
/* T: D */
int q650(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = ({ int r = 0; if (s->buf) r = 1; r; });
    if (t == 0) return a[100];
    return 0;
}
/* a call in the stmt expr before the read: sequenced inside, the read sees the call's effect: reachable */
/* T: R */
int q651(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = ({ clear(s); int r = 0; if (s->buf) r = 1; r; });
    if (t == 0) return a[100];
    return 0;
}
/* the read first, then the call, inside one stmt expr: dead */
/* T: D */
int q652(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int t = ({ int r = 0; if (s->buf) r = 1; clear(s); r; });
    if (t == 0) return a[100];
    return 0;
}
/* a stmt expr as a call argument: the callee's requires reads the value: needs the field non-null: not guaranteed */
/* T: NP */
int q653(struct S *s)
{
    need(({ int *p = s->buf; p; }));
    return 0;
}
/* a stmt expr containing the guard, the value after it */
/* T: PP */
int q654(struct S *s)
{
    need(({ int *p = s->buf; if (!p) return 0; p; }));
    return 0;
}
/* a pointer-value stmt expr as a condition */
/* T: R */
int q655(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (({ clear(s); s->buf; })) return 0;
    return a[100];
}
/* a stmt expr in the middle of a larger sum with calls at both ends */
/* T: R */
int q656(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int t = second(clr(s) * 0, ({ int r = s->x; r; })) + second(0, 0);
    if (t != 0) return a[100];
    return 0;
}
/* the old class at int level: no pointer field involved (pre-existing at base) */
/* T: R */
int q657(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + clr(s);
    if (u != 0) return a[100];
    return t;
}
/* a stmt expr with no call anywhere in the function: nothing to order */
/* T: D */
int q658(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + 2;
    if (u != 0) return a[100];
    return t;
}
/* a void stmt expression */
/* T: R */
int q659(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    ({ clear(s); });
    if (!s->buf) return a[100];
    return 0;
}
