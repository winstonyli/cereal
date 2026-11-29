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
int *gp;
static int *sgp;
struct S gs;
static struct S sgs;
struct S garr[2];
int gbuf[4];
/* ---- globals, locals and objects ---- */
/* T: R */
int q1200(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!gp) return 0;
    other(1);
    if (!gp) return a[100];
    return 0;
}
/* T: R */
int q1201(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!sgp) return 0;
    other(1);
    if (!sgp) return a[100];
    return 0;
}
/* T: R */
int q1202(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!gs.buf) return 0;
    other(1);
    if (!gs.buf) return a[100];
    return 0;
}
/* T: R */
int q1203(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!sgs.buf) return 0;
    clear(&sgs);
    if (!sgs.buf) return a[100];
    return 0;
}
/* T: R */
int q1204(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!garr[0].buf) return 0;
    clear(&garr[0]);
    if (!garr[0].buf) return a[100];
    return 0;
}
/* T: R */
int q1205(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    init(&loc);
    if (!loc.buf) return 0;
    clear(&loc);
    if (!loc.buf) return a[100];
    return 0;
}
/* T: R */
int q1206(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc = { 0, 0 };
    init(&loc);
    if (loc.buf) return a[100];
    return 0;
}
/* T: R */
int q1207(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc = { getn(), 0 };
    if (!loc.buf) return a[100];
    return 0;
}
/* T: R */
int q1208(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    loc.x = 0;
    if (!loc.buf) return a[100];
    return 0;
}
/* T: R */
int q1209(int *a)
{
#pragma cereal requires $len(a) >= 4
    static int *p;
    if (!p) return 0;
    other(1);
    if (!p) return a[100];
    return 0;
}
/* T: R */
int q1210(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct T loc;
    clr_t(&loc);
    if (!loc.in.buf) return 0;
    clr_t(&loc);
    if (!loc.in.buf) return a[100];
    return 0;
}
/* T: R */
int q1211(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S loc;
    init(&loc);
    struct S *u = &loc;
    if (!u->buf) return 0;
    clear(u);
    if (!loc.buf) return a[100];
    return 0;
}
/* T: R */
int q1212(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = getn();
    if (!q) return 0;
    q = gp;
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q1213(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = gp;
    if (!q) return 0;
    other(1);
    if (!gp) return a[100];
    return 0;
}
/* T: D (archive note: C1 proves this read, because gbuf is a global array: the branch is dead) */
int q1214(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (gbuf == 0) return a[100];
    return 0;
}
/* T: D */
int q1215(int *a)
{
#pragma cereal requires $len(a) >= 4
    int loc[4];
    if (!loc) return a[100];
    return 0;
}
/* T: R */
int q1216(int *a, int *b)
{
#pragma cereal requires $len(a) >= 4
    if (a == b) return a[100];
    return 0;
}
/* T: R */
int q1217(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf == a) return a[100];
    return 0;
}
