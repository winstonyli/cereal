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
int chk(struct S *s);
/* ---- calls that may not be TO_CALL nodes: builtins, asm, memset ---- */
void *memset(void *, int, unsigned long);
void *memcpy(void *, const void *, unsigned long);
/* T: R */
int q501(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    memset(s, 0, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q502(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_memset(s, 0, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q503(struct S *s, int *a, struct S *t)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_memcpy(s, t, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q504(struct S *s, int *a, struct S *t)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    memcpy(s, t, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q505(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __asm__ volatile ("" ::: "memory");
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q506(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __sync_synchronize();
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q507(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (__builtin_expect(!s->buf, 0)) return 0;
    clear(s);
    if (__builtin_expect(!s->buf, 0)) return a[100];
    return 0;
}
/* T: R */
int q508(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) die();
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q509(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) die();
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q510(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) __builtin_trap();
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q511(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) __builtin_unreachable();
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q512(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    int z = (clear(s), 1);
    if (!s->buf && z) return a[100];
    return 0;
}
/* T: R */
int q513(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if ((clear(s), !s->buf)) return a[100];
    return 0;
}
/* T: R */
int q514(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    int z = ({ clear(s); 1; });
    if (!s->buf && z) return a[100];
    return 0;
}
/* T: R */
int q515(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    do { clear(s); } while (0);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q516(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    c ? clear(s) : init(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q517(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    c && (clear(s), 1);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q518(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    (void)(c || chk(s));
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q519(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    (void)(c && chk(s));
    if (!s->buf) return a[100];
    return 0;
}
/* the null guard before one path of a lowered value ?: whose other arm calls */
/* T: R */
int q520(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int t = c ? chk(s) : 0;
    int *r = s->buf;
    if (!r && q) return a[100];
    return t;
}
/* T: D */
int q521(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int t = c ? 5 : 6;
    int *r = s->buf;
    if (!r) return a[100];
    return t;
}
/* T: D */
int q522(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int t = c ? 5 : 6;
    int *r = s->buf;
    if (!r) return a[100];
    return t;
}
/* loop with break and an alias bound inside */
/* T: R */
int q523(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < c; i++) {
        int *q = s->buf;
        if (!q) break;
        clear(s);
        int *r = s->buf;
        if (!r && q) return a[100];
    }
    return 0;
}
/* T: R */
int q524(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < c; i++) {
        int *q = s->buf;
        if (!q) continue;
        clear(s);
        if (!s->buf && q) return a[100];
    }
    return 0;
}
/* the alias bound in the then-branch of a join read in the else of a later test (scope-free: two aliases of the field) */
/* T: R */
int q525(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = q;
    int *u = r;
    if (!u) return 0;
    if (c) { clear(s); }
    else { init(s); }
    int *v = s->buf;
    if (!v && r) return a[100];
    return 0;
}
/* alias bound from a parameter of the struct pointer's field twice with a call between (two separate bound values) */
/* T: R */
int q526(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    if (!q1) return 0;
    clear(s);
    int *q2 = s->buf;
    if (q2) return 0;
    init(s);
    int *q3 = s->buf;
    if (!q3) return 0;
    clear(s);
    if (!s->buf && q1 && !q2 && q3) return a[100];
    return 0;
}
/* T: D */
int q527(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    if (!q1) return 0;
    int *q2 = s->buf;
    if (!q2) return a[100];
    return 0;
}
/* T: D */
int q528(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    if (!q1) return 0;
    int *q2 = q1;
    int *q3 = q2;
    if (!q3) return a[100];
    return 0;
}
/* T: D */
int q529(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    if (q1) return 0;
    int *q2 = q1;
    if (q2) return a[100];
    return 0;
}
/* T: R */
int q530(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    if (q1) return 0;
    init(s);
    int *q2 = s->buf;
    if (q2 && !q1) return a[100];
    return 0;
}
