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
/* ---- G3: aliases under the K5 hypothesis (one Bool ab<i> per LBind, a hypothesis of the path that binds it) ---- */
/* bind in a branch, tested after a call in the branch */
/* T: PP */
int q660(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) {
        int *q = s->buf;
        other(1);
        if (!q) return 0;
        need(q);
    }
    return 0;
}
/* bind in a branch, the field tested after the call, q kept: reachable */
/* T: R */
int q661(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) {
        int *q = s->buf;
        clear(s);
        if (!s->buf) { if (q) return a[100]; }
    }
    return 0;
}
/* bind before a join whose one side calls: reachable on the calling side */
/* T: R */
int q662(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) other(1);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* bind before a join, neither side calls: dead (the field has not changed) */
/* T: D */
int q663(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) a[0] = 1;
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* an alias bound in each arm, each used in its own arm */
/* T: PP */
int q664(struct S *s, int c)
{
    if (c) {
        int *q = s->buf;
        if (!q) return 0;
        other(1);
        need(q);
    } else {
        int *p = s->buf;
        if (!p) return 0;
        need(p);
    }
    return 0;
}
/* a bind in a loop body, used after a call in the same iteration */
/* T: PP */
int q665(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        if (!q) return 0;
        other(1);
        need(q);
    }
    return 0;
}
/* bound before the loop, tested after a call in the loop: reachable from the second iteration */
/* T: R */
int q666(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int *q = s->buf;
    if (!q) return 0;
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        other(1);
        if (!s->buf) { if (q) return a[100]; }
    }
    return 0;
}
/* bound after a call, read after another, compared with the field */
/* T: R */
int q667(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    other(1);
    int *q = s->buf;
    if (!q) return 0;
    other(2);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* two aliases bound across a call, the older tested, the newer used */
/* T: R */
int q668(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    other(1);
    int *r = s->buf;
    if (!r) { if (q) return a[100]; }
    return 0;
}
/* the same two aliases without the call between: dead */
/* T: D */
int q669(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int *r = s->buf;
    if (!r) return a[100];
    return 0;
}
/* alias of alias, tested after a call against the field */
/* T: R */
int q670(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = q;
    if (!r) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* alias of alias, the older one tested, the newer must be non-null: dead */
/* T: D */
int q671(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = q;
    if (!q) return 0;
    other(1);
    if (!r) return a[100];
    return 0;
}
/* an alias read in a ?: beside a call: not a field read, the alias is fixed */
/* T: D */
int q672(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int t = (q ? 1 : 0) + zls(s);
    if (t == 0) return a[100];
    return 0;
}
/* a join of two binds, then a call */
/* T: R */
int q673(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q;
    if (c) { q = 0; } else { q = s->buf; }
    other(1);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* the alias passed to a callee that requires it non-null, the guard on the field, not on the alias, after a call */
/* T: NP */
int q674(struct S *s, int *a)
{
    int *q = s->buf;
    clear(s);
    if (!s->buf) return 0;
    need(q);
    return 0;
}
/* fill(s->buf) ensures the value non-null; an alias bound after it, kept across clear */
/* T: R */
int q675(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
