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
/* ---- Val carriers of a snapshot: q nonnull before clear(s); after, s->buf may be null; a carrier of q must stay nonnull ---- */
/* T: R */
int q001(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (q + 1) return a[100]; }
    return 0;
}
/* T: R */
int q002(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (&q[1]) return a[100]; }
    return 0;
}
/* T: R */
int q003(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if ((void *)q) return a[100]; }
    return 0;
}
/* T: R */
int q004(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if ((_Bool)q) return a[100]; }
    return 0;
}
/* T: R */
int q005(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (!!q) return a[100]; }
    return 0;
}
/* T: R */
int q006(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (q != 0) return a[100]; }
    return 0;
}
/* T: R */
int q007(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (0 != q) return a[100]; }
    return 0;
}
/* T: R */
int q008(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (!(q == 0)) return a[100]; }
    return 0;
}
/* T: R */
int q009(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (q && a) return a[100]; }
    return 0;
}
/* T: R */
int q010(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (a && q) return a[100]; }
    return 0;
}
/* T: R */
int q011(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { while (q) return a[100]; }
    return 0;
}
/* T: R */
int q012(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { for (;q;) return a[100]; }
    return 0;
}
/* T: R */
int q013(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    return q ? (r ? 0 : a[100]) : 0;
}
/* T: R */
int q014(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) return q ? a[100] : 0;
    return 0;
}
/* T: R */
int q015(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) return (q ? 1 : 0) ? a[100] : 0;
    return 0;
}
/* T: R */
int q016(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { int z = q != 0; if (z) return a[100]; }
    return 0;
}
/* T: R */
int q017(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { int z = (int)(q == 0); if (!z) return a[100]; }
    return 0;
}
/* T: R */
int q018(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { int z = !q; if (z == 0) return a[100]; }
    return 0;
}
/* the same, the pre-call value read as a field value stored in an int slot before the call: a slot is a value */
/* T: R */
int q019(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int z = s->buf != 0;
    if (!z) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (z) return a[100]; }
    return 0;
}
/* T: R */
int q020(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int z = !s->buf;
    if (z) return 0;
    clear(s);
    int *r = s->buf;
    if (!r) { if (!z) return a[100]; }
    return 0;
}
/* the opposite direction: the alias was null before the call, the field is nonnull after; a read of the alias must be null */
/* T: R */
int q021(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    init(s);
    int *r = s->buf;
    if (r) { if (!q) return a[100]; }
    return 0;
}
/* T: R */
int q022(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    init(s);
    int *r = s->buf;
    if (r) { if (q == 0) return a[100]; }
    return 0;
}
/* the field read directly after the call against a pre-call alias in one condition */
/* T: R */
int q023(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    init(s);
    if (s->buf) { if (!q) return a[100]; }
    return 0;
}
/* T: R */
int q024(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* T: R */
int q025(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf && q) return a[100];
    return 0;
}
/* T: R */
int q026(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (q && !s->buf) return a[100];
    return 0;
}
/* T: R */
int q027(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (q || s->buf) { if (!s->buf) return a[100]; }
    return 0;
}
/* the two snapshots taken at different times, two calls */
/* T: R */
int q028(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    clear(s);
    int *q2 = s->buf;
    clear(s);
    if (q1 && !q2 && !s->buf) return a[100];
    return 0;
}
/* T: R */
int q029(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    clear(s);
    int *q2 = s->buf;
    clear(s);
    if (!q1 && q2 && !s->buf) return a[100];
    return 0;
}
/* T: R */
int q030(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    clear(s);
    int *q2 = s->buf;
    init(s);
    int *q3 = s->buf;
    if (!q1 && q2 && !q3) return a[100];
    return 0;
}
/* snapshots through the call arguments and the callee's spec evaluation (inspec) */
/* T: PP */
int q031(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    need(q);
    return 0;
}
/* T: NP */
int q032(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    need(q);
    return 0;
}
/* T: NP */
int q033(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    need(s->buf);
    return 0;
}
/* T: NP */
int q034(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    need(s->buf + 1);
    return 0;
}
/* T: NP */
int q035(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    needc(s->buf);
    return 0;
}
/* T: NP */
int q036(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    needz(q);
    needc(q);
    return 0;
}
/* T: R */
int q037(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    clear(s);
    if (s->buf) { needz(q); }
    return a[100];
}
/* T: R */
int q038(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    fill(q);
    clear(s);
    int *r = s->buf;
    if (!r) { if (q) return a[100]; }
    return 0;
}
/* T: R */
int q039(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    clear(s);
    int *r = s->buf;
    if (!r) return a[100];
    return 0;
}
/* T: R */
int q040(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    fill(s->buf);
    clear(s);
    int *r = s->buf;
    if (!r) { if (q) return a[100]; }
    return 0;
}
/* a callee that takes the pointer and returns it: its result is a fresh site, unrelated to q */
/* T: R */
int q041(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int *w = id(q);
    clear(s);
    if (!s->buf && w) return a[100];
    return 0;
}
/* T: R */
int q042(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int *w = id(q);
    if (!w) return 0;
    clear(s);
    if (!s->buf && w) return a[100];
    return 0;
}
/* T: R */
int q043(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *w = getb(s);
    if (!w) return 0;
    clear(s);
    int *r = getb(s);
    if (!r && w) return a[100];
    return 0;
}
/* T: R */
int q044(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *w = getb(s);
    clear(s);
    int *r = getb(s);
    if (w && !r) return a[100];
    return 0;
}
/* T: R */
int q045(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *w = getb(s);
    int *r = getb(s);
    if (w && !r) return a[100];
    return 0;
}
/* T: R */
int q046(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *w = getn();
    int *r = getn();
    if (!w && r) return a[100];
    return 0;
}
/* T: R */
int q047(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *w = getn();
    if (!w) return 0;
    int *r = getn();
    if (!r) return a[100];
    return 0;
}
/* T: R */
int q048(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *w = c ? getn() : getn();
    return a[100];
}
