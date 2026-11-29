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
/* ---- G4: loops under the hascall rule (a loop region's nullness starts fresh in any function with a call) ---- */
/* the guard holds, no call in the loop, a call only after it: dead, lost to the function-level rule (precision) */
/* T: D */
int q680(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    other(1);
    return 0;
}
/* a guard before the loop, a call after it */
/* T: D */
int q681(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    other(1);
    return 0;
}
/* a call in the body after the test: the second iteration sees the changed field */
/* T: R */
int q682(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
        other(1);
    }
    return 0;
}
/* a call before the guard, none after it: the guard still holds in the loop: dead (precision) */
/* T: D */
int q683(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    other(1);
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
/* nested: the call in the outer loop after the inner loop */
/* T: R */
int q684(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i, j;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
            if (!s->buf) return a[100];
        }
        other(1);
    }
    return 0;
}
/* a call only on the path that leaves the loop (n21): dead (precision) */
/* T: D */
int q685(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
        if (i == 3) { clear(s); return 0; }
    }
    return 0;
}
/* the call in the loop condition */
/* T: R */
int q686(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i = 0;
    if (!s->buf) return 0;
    while (ok(i) && i < n) {
#pragma cereal invariant i >= 0 && i <= n
        i++;
        if (!s->buf) return a[100];
    }
    return 0;
}
/* no call anywhere: the field cannot change: dead and proved */
/* T: D */
int q687(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
/* do-while, call at the bottom, test at the top */
/* T: R */
int q688(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && c >= 0 && c < 5
    int i = 0;
    if (!s->buf) return 0;
    do {
#pragma cereal invariant i >= 0 && i <= c
        if (!s->buf) return a[100];
        other(1);
        i++;
    } while (i < c);
    return 0;
}
/* a guard and its use inside the body, a call after both: each iteration is self-contained: need holds */
/* T: PP */
int q689(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
        need(s->buf);
        other(1);
    }
    return 0;
}
/* the call before the loop, guard after it, the loop reads and does not call: holds (precision) */
/* T: PP */
int q690(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    int i;
    other(1);
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        need(s->buf);
    }
    return 0;
}
/* a call in an enclosing loop around an inner loop with the read */
/* T: R */
int q691(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        other(1);
        if (!s->buf) return 0;
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
            if (!s->buf) return a[100];
        }
    }
    return 0;
}
/* the NULL compare forms */
/* T: R */
int q692(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    clear(s);
    if (s->buf == 0) return a[100];
    return 0;
}
/* T: R */
int q693(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    clear(s);
    if (0 == s->buf) return a[100];
    return 0;
}
/* T: R */
int q694(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    clear(s);
    if (NULL == s->buf) return a[100];
    return 0;
}
/* a pointer compared with an int variable cast to a pointer: refused, never a null test */
/* T: R */
int q695(struct S *s, int *a, int k)
{
#pragma cereal requires $len(a) >= 4 && k == 0
    if (s->buf == (int *)(long)k) return a[100];
    return 0;
}
/* T: D */
int q696(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    if (s->buf == 0) return a[100];
    return 0;
}
/* T: D */
int q697(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    if (!(s->buf != 0)) return a[100];
    return 0;
}
