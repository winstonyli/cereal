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
/* ---- alias cells (lbn): bind in a branch, join, loop; alias of alias; two aliases; nested field parents ---- */
/* T: R */
int q101(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) {
        int *q = s->buf;
        if (!q) return 0;
        if (c > 1) clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
/* T: R */
int q102(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < c; i++) {
        int *q = s->buf;
        if (!q) return 0;
        clear(s);
        if (!s->buf && q) return a[100];
    }
    return 0;
}
/* T: R */
int q103(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int i;
    if (!q) return 0;
    for (i = 0; i < c; i++) {
        clear(s);
        if (!s->buf && q) return a[100];
    }
    return 0;
}
/* guard held before a loop with no call in it and none before: dead */
/* T: D */
int q104(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
    while (k > 0) k--;
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q105(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
    clear(s);
    while (k-- > 0) {
        if (!s->buf) return a[100];
    }
    return 0;
}
/* T: R */
int q106(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i, j;
    if (!s->buf) return 0;
    for (i = 0; i < c; i++) {
        for (j = 0; j < c; j++) {
            if (!s->buf) return a[100];
        }
        clear(s);
    }
    return 0;
}
/* a loop reached by goto only */
/* T: R */
int q107(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
again:
    if (k-- > 0) { clear(s); goto again; }
    if (!s->buf) return a[100];
    return 0;
}
/* a loop by continue */
/* T: R */
int q108(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
    while (1) {
        if (k > 0) { clear(s); k--; continue; }
        if (!s->buf) return a[100];
        break;
    }
    return 0;
}
/* a loop in an else, the call in the then branch: the call does not precede the loop on its path: dead */
/* T: D */
int q109(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
    if (k == 5) { clear(s); }
    else {
        while (k > 0) { if (!s->buf) return a[100]; k--; }
    }
    return 0;
}
/* a call only in the loop's exit path: the loop body itself is dead for the guard */
/* T: D */
int q110(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < c; i++) {
        if (!s->buf) return a[100];
        if (i == 3) { clear(s); break; }
    }
    return 0;
}
/* T: R */
int q111(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
    do {
        if (!s->buf) return a[100];
        clear(s);
    } while (--k > 0);
    return 0;
}
/* the call in the loop condition */
/* T: R */
int q112(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    while (chk(s)) {
        if (!s->buf) return a[100];
    }
    return 0;
}
/* T: R */
int q113(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; chk(s); i++) {
        if (!s->buf) return a[100];
    }
    return 0;
}
/* a nested loop: the call in the outer loop after the inner loop, the guard read in the inner loop */
/* T: R */
int q114(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i, j;
    if (!s->buf) return 0;
    for (i = 0; i < c; i++) {
        j = 0;
        while (j < 3) { if (!s->buf) return a[100]; j++; }
        init(s);
    }
    return 0;
}
/* the call in an earlier loop, then a second loop reads the guard */
/* T: R */
int q115(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < c; i++) clear(s);
    for (i = 0; i < c; i++) { if (!s->buf) return a[100]; }
    return 0;
}
/* the call is in a branch before the loop on one path only */
/* T: R */
int q116(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    if (c == 3) clear(s);
    for (i = 0; i < 4; i++) { if (!s->buf) return a[100]; }
    return 0;
}
/* the call after the loop: loop dead */
/* T: D */
int q117(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < 4; i++) { if (!s->buf) return a[100]; }
    clear(s);
    return 0;
}
/* the alias carried into a loop */
/* T: R */
int q118(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int i;
    if (q) return 0;
    for (i = 0; i < c; i++) {
        init(s);
        if (s->buf && !q) return a[100];
    }
    return 0;
}
/* T: R */
int q119(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    int z = 1;
    if (!s->buf) return 0;
    while (k-- > 0) {
        if (z && !s->buf) return a[100];
        clear(s);
    }
    return 0;
}
/* alias of alias, passed on, two aliases of one field, parents */
/* T: R */
int q120(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int *r = q;
    clear(s);
    if (!s->buf && r) return a[100];
    return 0;
}
/* T: R */
int q121(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = q;
    int *u = r;
    if (!u) return 0;
    clear(s);
    if (!s->buf && q) return a[100];
    return 0;
}
/* T: R */
int q122(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf && r) return a[100];
    return 0;
}
/* T: R */
int q123(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    clear(s);
    int *r = s->buf;
    if (!q) return 0;
    if (r) return 0;
    init(s);
    if (s->buf && q && !r) return a[100];
    return 0;
}
/* T: R */
int q124(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = (int *)s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf && q) return a[100];
    return 0;
}
/* T: R */
int q125(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = (void *)s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf && q) return a[100];
    return 0;
}
/* T: R */
int q126(struct W *w, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = w->s->buf;
    if (!q) return 0;
    clr_w(w);
    if (!w->s->buf && q) return a[100];
    return 0;
}
/* T: R */
int q127(struct T *t, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = t->in.buf;
    if (!q) return 0;
    clr_t(t);
    if (!t->in.buf && q) return a[100];
    return 0;
}
/* T: R */
int q128(struct T *t, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = t->in.buf;
    if (!q) return 0;
    clear(&t->in);
    if (!t->in.buf && q) return a[100];
    return 0;
}
/* T: R */
int q129(struct L *l, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    struct L *n = l->next;
    if (!n) return 0;
    clr_l(l);
    if (!l->next && n) return a[100];
    return 0;
}
/* an alias n of a path allocation, a field read through it, the field's parent passed to a call */
/* T: R */
int q130(struct L *l, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    struct L *n = l->next;
    if (!n) return 0;
    int *d = n->d;
    if (!d) return 0;
    clr_l(n);
    if (!n->d && d) return a[100];
    return 0;
}
/* T: R */
int q131(struct L *l, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    struct L *n = l->next;
    if (!n) return 0;
    int *d = n->d;
    if (!d) return 0;
    clr_l(l);
    if (!n->d && d) return a[100];
    return 0;
}
/* join: the alias bound before the join, two paths, a call on one */
/* T: R */
int q132(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) clear(s);
    if (!q) return 0;
    if (!s->buf && q) return a[100];
    return 0;
}
/* T: R */
int q133(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c > 0) {
        int *q = s->buf;
        if (!q) return 0;
        clear(s);
        if (!s->buf && q) return a[100];
    } else {
        int *p = s->buf;
        if (p) return 0;
        init(s);
        if (s->buf && !p) return a[100];
    }
    return 0;
}
/* multiway join: calls on some paths */
/* T: R */
int q134(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c == 1) clear(s);
    else if (c == 2) init(s);
    else if (c == 3) other(1);
    else if (c == 4) { }
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q135(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int k = c;
    if (!s->buf) return 0;
    if (k == 1) { k = 5; }
    else if (k == 2) { k = 7; }
    else if (k == 3) { k = 8; }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q136(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    if (c == 1) clear(s);
    else if (c == 2) { int *r = s->buf; if (!r) return 0; init(s); }
    else if (c == 3) other(1);
    if (!s->buf && q) return a[100];
    return 0;
}
/* the alias used for a plain-slot join: a bool slot set on the paths */
/* T: R */
int q137(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int z;
    int *q = s->buf;
    if (!q) return 0;
    if (c) { clear(s); z = 1; } else { z = 0; }
    if (z && !s->buf && q) return a[100];
    return 0;
}
/* T: D */
int q138(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int z;
    int *q = s->buf;
    if (!q) return 0;
    if (c) { z = 1; } else { z = 0; }
    if (z && !s->buf && q) return a[100];
    if (z && !q) return a[100];
    return 0;
}
/* a value ?: result and a call, the field read as an alias bound after the call (not live) */
/* T: R */
int q139(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    int t = c ? 1 : 2;
    clear(s);
    int *r = s->buf;
    if (!r && q && t) return a[100];
    return 0;
}
/* T: R */
int q140(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int z = c ? s->buf != 0 : 0;
    clear(s);
    if (z && !s->buf) return a[100];
    return 0;
}
/* T: R */
int q141(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int z = c ? (q != 0) : 0;
    clear(s);
    int *r = s->buf;
    if (z && !r) return a[100];
    return 0;
}
/* T: R */
int q142(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int z = c ? 3 : 4;
    clear(s);
    int *r = s->buf;
    if (q && !r && z) return a[100];
    return 0;
}
/* T: R */
int q143(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int i;
    int *r;
    if (!q) return 0;
    for (i = 0; i < c; i++) {
        int *r2 = s->buf;
        clear(s);
        if (r2 && !s->buf) return a[100];
    }
    return 0;
}
/* the for-init alias */
/* T: R */
int q144(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    for (int *q = s->buf; q; ) {
        clear(s);
        if (!s->buf) return a[100];
        break;
    }
    return 0;
}
/* a label anywhere: no alias is bound */
/* T: R */
int q145(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
lab:
    if (!s->buf && q) return a[100];
    if (c-- > 0) goto lab;
    return 0;
}
/* T: R */
int q146(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    switch (c) {
    case 1: clear(s); break;
    default: break;
    }
    if (!s->buf && q) return a[100];
    return 0;
}
