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
#pragma cereal ensures return != 0
struct S *gp1(void);
#pragma cereal ensures return == 0
struct S *gp2(void);
#pragma cereal ensures return != 0
int *gp3(int *p);
#pragma cereal requires q == 0
void req0(int *q);
#pragma cereal ensures q == 0
void ens0(int *q);
#pragma cereal requires q != 0 && $len(q) >= 1
void needboth(int *q);
#pragma cereal requires q == 0 || $len(q) >= 1
void needeither(int *q);
/* ---- NULL as a 64-bit BV zero ---- */
/* T: R */
int q301(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (NULL == NULL) return a[100];
    return 0;
}
/* T: D */
int q302(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (NULL != NULL) return a[100];
    return 0;
}
/* T: R */
int q303(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!NULL) return a[100];
    return 0;
}
/* T: D */
int q304(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (NULL) return a[100];
    return 0;
}
/* T: D */
int q305(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((int *)0) return a[100];
    return 0;
}
/* T: D */
int q306(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s == NULL) return a[100];
    return 0;
}
/* T: D */
int q307(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (NULL == s) return a[100];
    return 0;
}
/* T: R */
int q308(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s != NULL) return a[100];
    return 0;
}
/* T: D */
int q309(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((void *)s == 0) return a[100];
    return 0;
}
/* T: R */
int q310(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((char *)s != NULL) return a[100];
    return 0;
}
/* T: D */
int q311(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s) return a[100];
    return 0;
}
/* T: R */
int q312(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    return s ? a[100] : 0;
}
/* T: R */
int q313(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    return !s ? 0 : a[100];
}
/* T: R */
int q314(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (b != NULL) return a[100];
    return 0;
}
/* T: D */
int q315(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (b == NULL) return a[100];
    return 0;
}
/* T: D */
int q316(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (b + 4 == NULL) return a[100];
    return 0;
}
/* T: D */
int q317(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b[4];
    if (&b[2] == NULL) return a[100];
    return 0;
}
/* T: R */
int q318(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (a + 1 == NULL) return 0;
    return a[100];
}
/* T: R */
int q319(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    long z = (long)NULL;
    return a[z + 100];
}
/* T: R */
int q320(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((long)NULL == 0) return a[100];
    return 0;
}
/* T: D */
int q321(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((long)NULL != 0) return a[100];
    return 0;
}
/* T: R */
int q322(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    a[0] = (int)(long)NULL;
    if (a[0] == 0) return a[100];
    return 0;
}
/* T: R */
int q323(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    a[0] = (int)(long)NULL + 1;
    if (a[0] == 1) return a[100];
    return 0;
}
/* T: R */
int q324(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c == (int)(long)NULL) return a[100];
    return 0;
}
/* return of NULL under own and inherited contracts */
/* T: EP */
int *q330(int c)
{
#pragma cereal ensures return == 0
    return 0;
}
/* T: EN */
int *q331(int c)
{
#pragma cereal ensures return != 0
    return NULL;
}
/* T: EN */
struct S *q332(int c)
{
#pragma cereal ensures return != 0
    return (struct S *)0;
}
/* T: EN */
int *q333(int *p)
{
#pragma cereal ensures return != 0
    return p ? p : 0;
}
/* T: EN */
int *q334(int *p, int c)
{
#pragma cereal ensures return == 0
    if (c) return 0;
    return p;
}
/* T: EN */
int *q335(int *p, int c)
{
#pragma cereal ensures return != 0
    if (c) return p;
    return 0;
}
/* T: EN */
struct S *gp1(void)
{
    return 0;
}
/* T: EP */
struct S *gp2(void)
{
    return 0;
}
/* T: EN */
int *gp3(int *p)
{
    return 0;
}
/* T: EN */
int *q336(struct S *s)
{
#pragma cereal ensures return == 0
    return s->buf;
}
/* T: EN */
int *q337(struct S *s)
{
#pragma cereal ensures return != 0
    if (!s->buf) return 0;
    return s->buf;
}
/* T: EN */
int q338(struct S *s)
{
#pragma cereal ensures return == 1
    return s->buf == NULL;
}
/* T: EN */
int q339(struct S *s)
{
#pragma cereal ensures return == 0
    return s->buf != NULL;
}
/* T: EN */
int q340(struct S *s, int *a)
{
#pragma cereal ensures return == 0
    return a == NULL;
}
/* T: EN */
int q341(struct S *s, int *a)
{
#pragma cereal ensures return == 1
    return a != NULL;
}
/* T: EP */
int q342(struct S *s, int *a)
{
#pragma cereal ensures return == 0
    return s == NULL;
}
/* NULL as a call argument */
/* T: R */
int q350(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_pp(NULL);
    return a[100];
}
/* T: R */
int q351(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_fp(NULL);
    return a[100];
}
/* T: R */
int q352(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_u(NULL);
    return a[100];
}
/* T: R */
int q353(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_e(NULL);
    return a[100];
}
/* T: R */
int q354(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_c(NULL);
    return a[100];
}
/* T: R */
int q355(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_v(0);
    return a[100];
}
/* T: R */
int q356(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_a(NULL);
    return a[100];
}
/* T: R */
int q357(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    takes_s(NULL);
    return a[100];
}
/* T: NP */
int q358(struct S *s, int *a)
{
    need(NULL);
    return 0;
}
/* T: NP */
int q359(struct S *s, int *a)
{
    needc(NULL);
    return 0;
}
/* T: PP */
int q360(struct S *s, int *a)
{
    needz(NULL);
    return 0;
}
/* T: PP */
int q361(struct S *s, int *a)
{
    req0(NULL);
    return 0;
}
/* T: NP */
int q362(struct S *s, int *a)
{
    int b[4];
    req0(b);
    return 0;
}
/* T: NP */
int q363(struct S *s, int *a)
{
    req0(&a[1]);
    return 0;
}
/* T: NP */
int q364(struct S *s, int *a)
{
    needboth(NULL);
    return 0;
}
/* T: NP */
int q365(struct S *s, int *a)
{
    needeither(a);
    return 0;
}
/* T: D (archive note: C1 proves this read, because a callee with only an ensures on a NULL argument makes the path vacuous (plan round 7)) */
int q366(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    ens0(a);
    if (a) return a[100];
    return 0;
}
/* T: D (archive note: C1 proves this read, because a callee with only an ensures on a NULL argument makes the path vacuous (plan round 7)) */
int q367(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(NULL);
    return a[100];
}
/* T: R */
int q368(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = id(NULL);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q369(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (id(NULL) == NULL) return a[100];
    return 0;
}
/* T: R */
int q370(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    two(NULL, NULL);
    return a[100];
}
/* T: R */
int q371(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    two(NULL, a);
    return a[100];
}
/* T: R */
int q372(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    two(a, a);
    return a[100];
}
/* T: R */
int q373(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = nns(NULL);
    return a[100];
}
/* T: R */
int q374(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = nns(s);
    if (!t) return a[100];
    return 0;
}
/* T: NP */
int q375(struct S *s, int *a)
{
    struct S *t = nns(0);
    return 0;
}
/* T: R */
int q376(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    takes_pp(c ? NULL : NULL);
    return a[100];
}
/* T: R */
int q377(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = NULL;
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q378(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = c ? NULL : a;
    if (!q) return a[100];
    return 0;
}
/* T: R */
int q379(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = c ? a : a;
    if (!q) return 0;
    return a[100];
}
/* a gp-returning function used as a call result */
/* T: R */
int q380(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = gp2();
    return a[100];
}
/* T: R */
int q381(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = gp1();
    if (!t) return a[100];
    return 0;
}
/* T: R */
int q382(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *t = gp3(a);
    if (!t) return a[100];
    return 0;
}
/* T: R */
int q383(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *t = retnull();
    return a[100];
}
