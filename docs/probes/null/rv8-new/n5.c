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
int clobber(struct S *s);
int pure(int k);
int two2(int p, int q);
/* T: R */
int q1300(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1301(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    if (({ u = s->x; 1; }) < clobber(s)) return 0;
    if (u != 0) return a[100];
    return 1;
}
/* T: R */
int q1302(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = two2(({ u = s->x; 1; }), clobber(s));
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1303(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = (c ? ({ u = s->x; 1; }) : 0) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: D */
int q1304(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) && clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1305(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    a[({ u = s->x; 0; })] = clobber(s);
    if (u != 0) return a[100];
    return 0;
}
/* T: R */
int q1306(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    if (({ u = s->x; 1; }) + clobber(s)) { if (u != 0) return a[100]; }
    return 0;
}
/* T: R */
int q1307(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0, i = 0;
    while (({ u = s->x; 1; }) + clobber(s) < n) { if (u != 0) return a[100]; i++; if (i > 3) break; }
    return 0;
}
/* T: R */
int q1308(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0, i;
    for (i = 0; i < n; i += ({ u = s->x; 1; }) + clobber(s)) { if (u != 0) return a[100]; }
    return 0;
}
/* T: R */
int q1309(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = s->x + ({ u = clobber(s); 1; });
    if (t != 0) return a[100];
    return u;
}
/* T: R */
int q1310(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int u = 0;
    int t = ({ u = !s->buf; 1; }) + clobber(s);
    if (u) return a[100];
    return t;
}
/* T: R */
int q1311(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int u = 0;
    int t = clobber(s) + ({ u = !s->buf; 1; });
    if (u) return a[100];
    return t;
}
/* T: R */
int q1312(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int u = 0;
    int t = ({ int *q = s->buf; u = q == 0; 1; }) + clobber(s);
    if (u) return a[100];
    return t;
}
/* T: R */
int q1313(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = (({ u = s->x; 1; }) + 1) * (clobber(s) + 2);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1314(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ int w = ({ u = s->x; 1; }); w; }) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1315(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0, i;
    int t = ({ int w = 0; for (i = 0; i < n; i++) w += s->x; u = w; 1; }) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1316(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + ({ 2; }) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1317(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + pure(clobber(s));
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1318(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = -({ u = s->x; 1; }) - clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R */
int q1319(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = (long)({ u = s->x; 1; }) + (long)clobber(s);
    if (u != 0) return a[100];
    return (int)t;
}
/* T: D */
int q1320(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + pure(3);
    if (u != 0) return a[100];
    return t;
}
