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
#pragma cereal requires q != 0 && r != 0
int need3(int *q, int *r);
void myset(void *p, int v, unsigned long n);
struct Q { struct Q *a; struct Q *b; int *p; };
void clr_q(struct Q *q);
/* ---- a: short-circuit, comma and sequence points beside calls (no value register) ---- */
/* T: R */
int q1100(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (zls(s) && !s->buf) return a[100];
    return 0;
}
/* T: R */
int q1101(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (zls(s) || !s->buf) return a[100];
    return 0;
}
/* T: R */
int q1102(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if ((zls(s), !s->buf)) return a[100];
    return 0;
}
/* T: R */
int q1103(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n && ok(i); i++) { if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int q1104(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i += zls(s)) { if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int q1105(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) { clear(s); if (!s->buf) break; }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1106(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) { if (!s->buf) return 0; } else { clear(s); }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1107(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c == 1) other(1); else if (c == 2) clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1108(struct S *s, int *a, int c, int d)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) { if (d) clear(s); }
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1109(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int b = s->buf == 0;
    clear(s);
    if (b != (s->buf == 0)) return a[100];
    return 0;
}
/* T: R */
int q1110(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b = s->buf != 0;
    if (b) { clear(s); if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int q1111(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    _Bool b = s->buf;
    if (!b) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1112(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int b = !s->buf;
    if (b) return 0;
    clear(s);
    if (!s->buf && !b) return a[100];
    return 0;
}
/* ---- b: invariants, ensures and requires over nullness (read the goals by hand) ---- */
int q1113(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant s->buf != 0 && 0 <= i
        clear(s); }
    if (!s->buf) return a[100];
    return 0;
}
int q1114(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant s->buf != 0 && 0 <= i
        other(i); }
    if (!s->buf) return a[100];
    return 0;
}
int q1115(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
#pragma cereal ensures s->buf != 0
    clear(s);
    return 0;
}
int q1116(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
#pragma cereal ensures s->buf != 0
    return 0;
}
int q1117(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal ensures return == 0
    if (!s->buf) return 0;
    clear(s);
    if (!s->buf) return 1;
    return 0;
}
/* ---- c: callee requires over pointer values (null args, aliases, nested) ---- */
/* T: NP */
int q1120(void)
{
    need(NULL);
    return 0;
}
/* T: NP */
int q1121(void)
{
    needlen(NULL);
    return 0;
}
/* T: NP */
int q1122(void)
{
    need(retnull());
    return 0;
}
/* T: NP */
int q1123(int *p)
{
    need3(p, NULL);
    return 0;
}
/* T: NP */
int q1124(int *p)
{
    need3(NULL, p);
    return 0;
}
/* T: NP */
int q1125(struct S *s)
{
    if (!s->buf) return 0;
    clear(s);
    need((zls(s), s->buf));
    return 0;
}
/* T: NP */
int q1126(struct S *s)
{
    if (!s->buf) return 0;
    zls(s);
    need(s->buf);
    return 0;
}
/* T: NP */
int q1127(struct S *s)
{
    if (!s->buf) return 0;
    needc(s->buf);
    clear(s);
    needc(s->buf);
    return 0;
}
/* T: NP */
int q1128(struct S *s)
{
    if (s->buf) return 0;
    init(s);
    needz(s->buf);
    return 0;
}
/* T: NP */
int q1129(struct S *s, int n)
{
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) { need(s->buf); clear(s); }
    return 0;
}
/* T: NP */
int q1130(struct S *s, struct S *t)
{
    if (!s->buf) return 0;
    clear(t);
    need(s->buf);
    return 0;
}
/* T: PP */
int q1131(struct S *s)
{
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    need(q);
    return 0;
}
/* T: PP */
int q1132(struct S *s)
{
    if (!s->buf) return 0;
    need(s->buf);
    return 0;
}
/* T: NP */
int q1133(struct S *s)
{
    int *q = s->buf;
    clear(s);
    if (!q) return 0;
    need(s->buf);
    return 0;
}
/* T: NP */
int q1134(struct W *w, int *p)
{
    if (!w->s) return 0;
    clr_w(w);
    need3(p, w->s->buf);
    return 0;
}
/* T: NP */
int q1135(struct L *l)
{
    if (!l->next) return 0;
    clr_l(l);
    need((int *)l->next);
    return 0;
}
/* T: PP */
int q1136(int *p)
{
#pragma cereal requires p != 0
    need(p);
    return 0;
}
/* T: NP */
int q1137(struct Q *q)
{
    if (!q->a) return 0;
    if (!q->a->b) return 0;
    clr_q(q);
    needf((struct S *)q->a->b);
    return 0;
}
/* ---- d: deep and cyclic paths, array parameters, struct views ---- */
/* T: R */
int q1140(struct Q *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->a) return 0;
    if (!q->a->b) return 0;
    if (!q->a->b->a) return 0;
    if (!q->a->b->a->b) return 0;
    clr_q(q);
    if (!q->a->b->a->b) return a[100];
    return 0;
}
/* T: R */
int q1141(struct Q *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->p) return 0;
    if (!q->a) return 0;
    if (!q->a->p) return 0;
    clr_q(q->a);
    if (!q->a->p) return a[100];
    return 0;
}
/* T: R */
int q1142(int arr[4], int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!arr) return a[100];
    return 0;
}
/* T: R */
int q1143(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = s;
    if (!u->buf) return 0;
    clear(u);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1144(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = &t->in;
    if (!u->buf) return 0;
    clr_t(t);
    if (!t->in.buf) return a[100];
    return 0;
}
/* T: R */
int q1145(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = &t->in;
    if (!t->in.buf) return 0;
    clr_t(t);
    if (!u->buf) return a[100];
    return 0;
}
/* T: R */
int q1146(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = &t->in;
    if (!t->in.buf) return 0;
    clear(u);
    if (!t->in.buf) return a[100];
    return 0;
}
/* T: R */
int q1147(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = w->s;
    if (!u) return 0;
    if (!u->buf) return 0;
    clr_w(w);
    if (!u->buf) return a[100];
    return 0;
}
/* T: R */
int q1148(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = w->s;
    if (!u) return 0;
    clr_w(w);
    if (!w->s) { if (u) return a[100]; }
    return 0;
}
/* T: R */
int q1149(struct W *w, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    struct S *u = w->s;
    if (!u) return 0;
    if (c) clr_w(w);
    if (!w->s) return a[100];
    return 0;
}
/* T: R */
int q1150(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    q++;
    if (!s->buf) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1151(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    myset(s, 0, sizeof *s);
    if (s->buf) return 0;
    init(s);
    if (s->buf) return a[100];
    return 0;
}
/* T: R */
int q1152(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    myset(s, 0, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1153(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    myset(&s->buf, 0, sizeof s->buf);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int q1154(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    myset(s->buf, 0, 4);
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int q1155(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    myset(s->buf, 0, 4);
    if (!s->buf) return a[100];
    return 0;
}
