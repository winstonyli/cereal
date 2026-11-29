struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct T2 { struct S in; struct S in2; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; int v; };
union U { int *ip; char *cp; };
struct UU { union U u; int k; };
struct AR { int *arr[3]; int k; };
struct F { void (*cb)(struct S *); struct S *s; };
struct S g_s;
struct S *g_p;
int *g_ip;
static struct S st_s;
void init(struct S *s);
void clear(struct S *s);
void other(int k);
int ok(int k);
void clr_l(struct L *l);
void clr_w(struct W *w);
void clr_t2(struct T2 *t);
void clr_uu(struct UU *u);
void clr_ar(struct AR *u);
struct S *mk(void);
void die(void) __attribute__((noreturn));
#pragma cereal requires q != 0
void need(int *q);

/* ---- globals and statics ---- */
int k_glob1(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!g_s.buf) return 0;
    other(1);
    if (!g_s.buf) return a[100];
    return 0;
}
int k_glob2(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!g_p) return 0;
    other(1);
    if (!g_p) return a[100];
    return 0;
}
int k_glob3(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!g_ip) return 0;
    other(1);
    if (!g_ip) return a[100];
    return 0;
}
int k_glob4(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!st_s.buf) return 0;
    other(1);
    if (!st_s.buf) return a[100];
    return 0;
}
int k_glob5(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!g_p->buf) return 0;
    other(1);
    if (!g_p->buf) return a[100];
    return 0;
}
int k_glob6(int *a)
{
#pragma cereal requires $len(a) >= 4
    static int *sp;
    if (!sp) return 0;
    other(1);
    if (!sp) return a[100];
    return 0;
}
/* ---- local structs ---- */
int k_loc1(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l;
    init(&l);
    if (!l.buf) return 0;
    init(&l);
    if (!l.buf) return a[100];
    return 0;
}
int k_loc2(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l;
    init(&l);
    if (!l.buf) return 0;
    other(2);
    if (!l.buf) return a[100];
    return 0;
}
int k_loc3(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l = { 0, 0 };
    if (l.buf) return 0;
    init(&l);
    if (l.buf) return 0;
    return a[100];
}
int k_loc4(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l = { 0, 0 };
    if (l.buf) return a[100];
    return 0;
}
int k_loc5(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l = { a, 0 };
    if (!l.buf) return a[100];
    return 0;
}
int k_loc6(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l = *s;
    if (!l.buf) return 0;
    if (!s->buf) return a[100];
    return 0;
}
int k_loc7(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S l;
    l = *s;
    if (!s->buf) return 0;
    if (!l.buf) return a[100];
    return 0;
}
int k_loc8(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct T t;
    if (!t.in.buf) return 0;
    clear(&t.in);
    if (!t.in.buf) return a[100];
    return 0;
}
int k_loc9(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S arr[2];
    if (!arr[0].buf) return 0;
    if (!arr[1].buf) return a[100];
    return 0;
}
int k_loc10(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S arr[2];
    if (!arr[0].buf) return 0;
    clear(&arr[0]);
    if (!arr[0].buf) return a[100];
    return 0;
}
/* ---- function pointers ---- */
int k_fp1(struct F *f, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!f->s->buf) return 0;
    f->cb(f->s);
    if (!f->s->buf) return a[100];
    return 0;
}
int k_fp2(struct S *s, int *a, void (*cb)(struct S *))
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    cb(s);
    if (!s->buf) return a[100];
    return 0;
}
int k_fp3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    void (*cb)(struct S *) = clear;
    if (!s->buf) return 0;
    cb(s);
    if (!s->buf) return a[100];
    return 0;
}
int k_fp4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    (*clear)(s);
    if (!s->buf) return a[100];
    return 0;
}
/* ---- unprototyped / variadic ---- */
int vf();
int vv(int k, ...);
int k_va1(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    vv(1, s);
    if (!s->buf) return a[100];
    return 0;
}
int k_va2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    vf(s);
    if (!s->buf) return a[100];
    return 0;
}
/* ---- goto loops (back edge) ---- */
int k_goto1(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int n = 0;
    if (!s->buf) return 0;
top:
    if (n++ > 2) return 0;
    if (!s->buf) return a[100];
    clear(s);
    goto top;
}
int k_goto2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int n = 0;
    if (!s->buf) return 0;
top:
    n++;
    if (n > 2) return 0;
    if (!s->buf) return a[100];
    if (n == 1) clear(s);
    goto top;
}
int k_goto3(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int n = 0;
top:
    if (n > 3) return 0;
    n++;
    if (!s->buf) { if (n > 1) return a[100]; return 0; }
    init(s);
    goto top;
}
int k_goto4(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int n = 0;
    if (!s->buf) return 0;
    goto mid;
top:
    if (!s->buf) return a[100];
mid:
    n++;
    if (n > 2) return 0;
    init(s);
    goto top;
}
int k_goto5(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int n = 0;
    if (!s->buf) return 0;
    for (;;) {
        if (n++ > 3) return 0;
        if (c) goto fin;
        if (!s->buf) return a[100];
        init(s);
    }
fin:
    return 0;
}
/* ---- unions, indices, arrays of pointers ---- */
int k_un1(struct UU *u, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!u->u.ip) return 0;
    if (!u->u.cp) return a[100];
    return 0;
}
int k_un2(struct UU *u, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!u->u.ip) return 0;
    clr_uu(u);
    if (!u->u.cp) return a[100];
    return 0;
}
int k_ar1(struct AR *u, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!u->arr[0]) return 0;
    if (!u->arr[1]) return a[100];
    return 0;
}
int k_ar2(struct AR *u, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!u->arr[0]) return 0;
    clr_ar(u);
    if (!u->arr[0]) return a[100];
    return 0;
}
int k_ar3(struct AR *u, int *a, int i)
{
#pragma cereal requires $len(a) >= 4 && i >= 0 && i < 3
    if (!u->arr[0]) return 0;
    if (!u->arr[i]) return a[100];
    return 0;
}
int k_idx1(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s[0].buf) return 0;
    if (!s[1].buf) return a[100];
    return 0;
}
int k_idx2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s[0].buf) return 0;
    if (!s->buf) return a[100];
    return 0;
}
int k_idx3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s[1].buf) return 0;
    clear(s);
    if (!s[1].buf) return a[100];
    return 0;
}
int k_idx4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!(s + 1)->buf) return 0;
    if (!s[1].buf) return 0;
    other(1);
    if (!(s + 1)->buf) return a[100];
    return 0;
}
int k_idx5(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!(s + 1)->buf) return 0;
    if (!(s + 2)->buf) return a[100];
    return 0;
}
int k_idx6(struct S *s, int *a, int i)
{
#pragma cereal requires $len(a) >= 4
    if (!(s + i)->buf) return 0;
    if (!s->buf) return a[100];
    return 0;
}
int k_two1(struct T2 *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    if (!t->in2.buf) return a[100];
    return 0;
}
int k_two2(struct T2 *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    if (!t->in2.buf) return 0;
    clr_t2(t);
    if (!t->in2.buf) return a[100];
    return 0;
}
int k_cast1(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    if (!((struct S *)t)->buf) return a[100];
    return 0;
}
int k_cast2(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    clear((struct S *)t);
    if (!t->in.buf) return a[100];
    return 0;
}
/* ---- depth ---- */
int k_d1(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next->next->next->d) return 0;
    if (!l->next->next->next->next->d) return a[100];
    return 0;
}
int k_d2(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next->next->next->next->next->next) return 0;
    if (!l->next->next->next->next->next) return a[100];
    return 0;
}
int k_d3(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next->next->next->next->next->next->d) return 0;
    clr_l(l->next->next->next->next->next->next);
    if (!l->next->next->next->next->next->next->d) return a[100];
    return 0;
}
int k_d4(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return 0;
    if (!l->next->next->next) return 0;
    if (!l->next->next->next->next) return 0;
    if (!l->next->next->next->next->next) return a[100];
    return 0;
}
int k_d5(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return 0;
    if (!l->next->next->next) return 0;
    if (!l->next->next->next->next) return 0;
    other(1);
    if (!l->next->next->next->next) return a[100];
    return 0;
}
/* ---- own ensures/requires on fields ---- */
int k_e1(struct S *s, int *a)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4
#pragma cereal ensures s->buf != 0
    other(1);
    return 0;
}
int k_e2(struct S *s, int *a)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4
#pragma cereal ensures s->buf != 0
    return 0;
}
int k_e3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal ensures s->buf != 0
    if (!s->buf) { init(s); return 0; }
    return 0;
}
int k_e4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal ensures s->buf != 0
    if (!s->buf) return 0;
    return 0;
}
int k_e5(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal ensures return == 0 || s->buf != 0
    if (s->buf) { clear(s); return 1; }
    return 0;
}
int k_e6(struct S *s, int *a)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4
    other(1);
    if (!s->buf) return a[100];
    return 0;
}
int k_e7(struct S *s, int *a)
{
#pragma cereal requires s->buf == 0 && $len(a) >= 4
    if (s->buf) return a[100];
    other(1);
    if (s->buf) return a[100];
    return 0;
}
int k_e8(struct S *s, int *a)
{
#pragma cereal requires (s->buf != 0 || a != 0) && $len(a) >= 4
    other(1);
    if (!s->buf) return a[100];
    return 0;
}
int k_e9(struct S *s, int *a)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4
    int i;
    for (i = 0; i < 3; i++) {
#pragma cereal invariant i >= 0 && i <= 3
        if (!s->buf) return a[100];
    }
    other(1);
    return 0;
}
int k_e10(struct S *s, int *a, int n)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && s->buf != 0
        clear(s);
    }
    return 0;
}
int k_e11(struct S *s, int *a, int n)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && s->buf != 0
        if (!s->buf) return a[100];
        clear(s);
    }
    return 0;
}
int k_e12(struct S *s, int *a, int n)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && s->buf != 0
        if (!s->buf) return a[100];
        other(1);
    }
    return 0;
}
int k_e13(struct S *s, int *a, int n)
{
#pragma cereal requires s->buf != 0 && $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && s->buf != 0
        if (!s->buf) return a[100];
    }
    return 0;
}
/* ---- sibling loops with calls ---- */
int k_sib1(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        other(1);
    }
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
int k_sib2(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
    }
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        clear(s);
        if (!s->buf) return a[100];
    }
    return 0;
}
int k_sib3(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        if (!s->buf) { if (seen) return a[100]; return 0; }
        seen = 1;
        if (i == 1) clear(s);
    }
    return 0;
}
int k_sib4(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        if (s->buf) seen = 1;
        else if (seen) return a[100];
        if (i == 1) clear(s);
    }
    return 0;
}
int k_sib5(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        if (s->buf) seen = 1;
        else if (seen) return a[100];
    }
    other(1);
    return 0;
}
int k_sib6(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        if (s->buf) seen = 1;
        else if (seen) return a[100];
    }
    return 0;
}
/* ---- call results ---- */
int *lookup(int c);
int k_cr1(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        if (lookup(i)) seen = 1;
        else if (seen) return a[100];
    }
    return 0;
}
int k_cr2(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        int *p = lookup(i);
        if (p) seen = 1;
        else if (seen) return a[100];
    }
    return 0;
}
int k_cr3(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        struct S *t = mk();
        if (!t->buf) { if (seen) return a[100]; return 0; }
        seen = 1;
    }
    return 0;
}
int k_cr4(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i, seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        int *p = lookup(i);
        if (seen && !p) return a[100];
        if (p) seen = 1;
    }
    return 0;
}
int k_cr5(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = lookup(0);
    if (!p) return 0;
    int *q = lookup(0);
    if (!q) return a[100];
    return 0;
}
int k_cr6(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (lookup(0) == 0) return 0;
    if (lookup(0) == 0) return a[100];
    return 0;
}
int k_cr7(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    int ok1 = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && ok1 >= 0 && ok1 <= 1
        if (!lookup(0)) { if (ok1) return a[100]; }
        else ok1 = 1;
    }
    return 0;
}
int k_cr8(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (t == 0) return 0;
    if (t->buf == 0) return 0;
    struct S *u = mk();
    if (u->buf == 0) return a[100];
    return 0;
}
