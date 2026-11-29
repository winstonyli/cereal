struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct T3 { struct T t; int j; };
struct W { struct S *s; int k; };
struct P { struct S *arr; int n; };
struct A { struct S e[3]; int k; };
struct L { struct L *next; int *d; int v; };
struct Q { int *buf; int *other; };
void init(struct S *s);
void clear(struct S *s);
void other(int k);
int ok(int k);
int cond(struct S *s);
struct S *mk(void);
struct S *pick(struct S *s);
int **addr(struct S *s);
int *getb(struct S *s);
void clr_ip(int **pp);
void clr_t(struct T *t);
void clr_t3(struct T3 *t);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_q(struct Q *q);
void clr_a(struct A *q);
void clr_p(struct P *q);
void die(void) __attribute__((noreturn));
int rec(struct S *s, int n);
int *lookup(int c);
void use(int *p);
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);

int g_001_tin_elseonly_pos_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    if (c) { other(9); } else { other(2); }
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_002_lnd_elseonly_loopre_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { other(9); } else { clr_l(l->next); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_003_alias_andcall_ne0_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c && ok(1)) { clear(s); }
    if (u->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_004_t3_elseonly_neg_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { other(9); } else { clr_t3(t3); }
    if (!t3->t.in.buf) return a[100];
    return 0;
}

int g_005_lnx_loopbrk_andsep_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(5); break; }
    }
    if (c && !l->next) return a[100];
    return 0;
}

int g_006_lnd_ifc_ne0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    if (c) { clr_l(l); }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_007_alias_elseonly_orsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c) { other(9); } else { init(u); }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_008_qo_orcall_eq0_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c || ok(1)) { clr_q(q); }
    if (q->other == 0) return a[100];
    return 0;
}

int g_009_tin_dowhile_orsep_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    do {
        clear(&t->in);
    } while (0);
    if (!t->in.buf || c > 100) return a[100];
    return 0;
}

int g_010_qo_orcall_loopre_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    if (c || ok(1)) { other(7); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_011_ws_loopbrk_orsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(4); break; }
    }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_012_lnd_while_ne0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    while (c) {
        clr_l(l->next);
        c = ok(2);
    }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_013_cres_andr_loopre_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    if (c) { other(6); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_014_t3_loopfor_ne0_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clear(&t3->t.in);
    }
    if (t3->t.in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_015_lnx_ifelse_loopre_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    if (c) { other(5); } else { other(9); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next) return a[100];
    }
    return 0;
}

int g_016_qo_ifc_andsep_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    if (c) { other(7); }
    if (c && !q->other) return a[100];
    return 0;
}

int g_017_alias_loopcont_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(s);
    }
    if (!u->buf) return a[100];
    return 0;
}

int g_018_ws_loopcont_orsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        other(4);
    }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_019_wsb_andr_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_020_t3_argcall_pos_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    other(ok(1));
    if (c) { clr_t3(t3); }
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_021_wsb_loopcont_ne0_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        other(3);
    }
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_022_qo_inif2_orsep_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c) { if (n > 1) { other(7); } }
    if (!q->other || c > 100) return a[100];
    return 0;
}

int g_023_cres_loopcont_eq0_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(t);
    }
    if (t->buf == 0) return a[100];
    return 0;
}

int g_024_tin_while_neg_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    while (c) {
        clr_t(t);
        c = ok(2);
    }
    if (!t->in.buf) return a[100];
    return 0;
}

int g_025_sb_nested_ne0_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { other(1); }
        }
    }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_026_alias_argcall_andsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    other(ok(1));
    if (c) { clear(s); }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_027_tin_dowhile_ne0_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    do {
        other(2);
    } while (0);
    if (t->in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_028_ws_loopfor_orsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_w(w);
    }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_029_tin_straight_orsep_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    clear(&t->in);
    if (!t->in.buf || c > 100) return a[100];
    return 0;
}

int g_030_lnx_loopbrk_eq0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_l(l); break; }
    }
    if (l->next == 0) return a[100];
    return 0;
}

int g_031_cres_dowhile_andsep_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    do {
        clear(t);
    } while (0);
    if (c && !t->buf) return a[100];
    return 0;
}

int g_032_wsb_loopbrk_eq0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(w->s); break; }
    }
    if (w->s->buf == 0) return a[100];
    return 0;
}

int g_033_ws_condcall_loopre_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    while (ok(3)) { other(4); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s) return a[100];
    }
    return 0;
}

int g_034_wsb_condcall_loopre_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    while (ok(3)) { clr_w(w); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_035_lnd_loopfor_neg_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_l(l);
    }
    if (!l->next->d) return a[100];
    return 0;
}

int g_036_t3_elseonly_andsep_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { other(9); } else { clr_t(&t3->t); }
    if (c && !t3->t.in.buf) return a[100];
    return 0;
}

int g_037_qo_argcall_orsep_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    other(ok(1));
    if (c) { clr_q(q); }
    if (!q->other || c > 100) return a[100];
    return 0;
}

int g_038_cres_straight_ne0_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    clear(t);
    if (t->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_039_wsb_argcall_pos_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    other(ok(1));
    if (c) { other(3); }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_040_tin_elseonly_loopre_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    if (c) { other(9); } else { clear(&t->in); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->in.buf) return a[100];
    }
    return 0;
}

int g_041_cres_straight_neg_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    clear(t);
    if (!t->buf) return a[100];
    return 0;
}

int g_042_sb_straight_pos_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    init(s);
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_043_ws_nested_ne0_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { other(4); }
        }
    }
    if (w->s != 0) return 0;
    return a[100];
    return 0;
}

int g_044_sb_loopbrk_ne0_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clear(s); break; }
    }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_045_qo_dowhile_orsep_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    do {
        clr_q(q);
    } while (0);
    if (!q->other || c > 100) return a[100];
    return 0;
}

int g_046_lnx_while_neg_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    while (c) {
        clr_l(l);
        c = ok(2);
    }
    if (!l->next) return a[100];
    return 0;
}

int g_047_alias_ifc_loopre_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    if (c) { init(u); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!u->buf) return a[100];
    }
    return 0;
}

int g_048_qo_dowhile_neg_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    do {
        other(7);
    } while (0);
    if (!q->other) return a[100];
    return 0;
}

int g_049_sb_dowhile_ne0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    do {
        other(1);
    } while (0);
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_050_sbn_straight_neg_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    other(8);
    if (!s->buf) return a[100];
    return 0;
}

int g_051_alias_ifc_neg_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (c && !u->buf) return 0;
    if (!u->buf) return 0;
    if (c) { clear(s); }
    if (!u->buf) return a[100];
    return 0;
}

int g_052_lnd_while_pos_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    while (c) {
        clr_l(l);
        c = ok(2);
    }
    if (l->next->d) return 0;
    return a[100];
    return 0;
}

int g_053_wsb_orcall_andsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    if (c || ok(1)) { init(w->s); }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_054_wsb_andr_ne0_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { clr_w(w); }
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_055_ws_andr_andsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    if (c) { clr_w(w); }
    if (c && !w->s) return a[100];
    return 0;
}

int g_056_wsb_elseonly_loopre_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    if (c) { other(9); } else { init(w->s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_057_sbn_while_loopre_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    while (c) {
        other(8);
        c = ok(2);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_058_lnd_ifelse_andsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    if (c) { clr_l(l->next); } else { other(9); }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_059_alias_orcall_ne0_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    if (c || ok(1)) { init(u); }
    if (u->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_060_sb_while_andsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    while (c) {
        clear(s);
        c = ok(2);
    }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_061_lnx_loopbrk_ne0_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(5); break; }
    }
    if (l->next != 0) return 0;
    return a[100];
    return 0;
}

int g_062_qo_ifelse_loopre_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    if (c) { other(7); } else { other(9); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_063_ws_andr_loopre_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    if (c) { other(4); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s) return a[100];
    }
    return 0;
}

int g_064_lnx_loopbrk_loopre_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_l(l); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next) return a[100];
    }
    return 0;
}

int g_065_wsb_orcall_pos_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    if (c || ok(1)) { clr_w(w); }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_066_wsb_nested_neg_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { other(3); }
        }
    }
    if (!w->s->buf) return a[100];
    return 0;
}

int g_067_sb_andr_andsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { clear(s); }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_068_t3_condcall_loopre_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    while (ok(3)) { clr_t(&t3->t); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_069_sb_andr_loopre_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c) { clear(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_070_lnx_nested_orsep_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_l(l); }
        }
    }
    if (!l->next || c > 100) return a[100];
    return 0;
}

int g_071_tin_nested_eq0_g4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_t(t); }
        }
    }
    if (t->in.buf == 0) return a[100];
    return 0;
}

int g_072_ws_orcall_orsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c || ok(1)) { other(4); }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_073_lnd_andcall_eq0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    if (c && ok(1)) { clr_l(l->next); }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_074_lnd_loopcont_orsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_l(l);
    }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_075_lnd_inif2_ne0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clr_l(l->next); } }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_076_sb_inif2_loopre_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { other(1); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_077_tin_loopcont_ne0_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(&t->in);
    }
    if (t->in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_078_wsb_nested_andsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { init(w->s); }
        }
    }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_079_sbn_elseonly_ne0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    if (c) { other(9); } else { clear(s); }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_080_tin_while_andsep_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    while (c) {
        other(2);
        c = ok(2);
    }
    if (c && !t->in.buf) return a[100];
    return 0;
}

int g_081_lnx_loopbrk_neg_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(5); break; }
    }
    if (!l->next) return a[100];
    return 0;
}

int g_082_cres_argcall_neg_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    other(ok(1));
    if (c) { clear(t); }
    if (!t->buf) return a[100];
    return 0;
}

int g_083_tin_dowhile_pos_g4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    do {
        clr_t(t);
    } while (0);
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_084_tin_while_ne0_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    while (c) {
        clr_t(t);
        c = ok(2);
    }
    if (t->in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_085_lnd_andr_orsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    if (c) { clr_l(l); }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_086_lnx_straight_ne0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    clr_l(l);
    if (l->next != 0) return 0;
    return a[100];
    return 0;
}

int g_087_cres_loopcont_orsep_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(t);
    }
    if (!t->buf || c > 100) return a[100];
    return 0;
}

int g_088_sbn_ifelse_eq0_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { other(8); } else { other(9); }
    if (s->buf == 0) return a[100];
    return 0;
}

int g_089_sb_ifc_pos_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c) { other(1); }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_090_lnx_andr_ne0_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    if (c) { other(5); }
    if (l->next != 0) return 0;
    return a[100];
    return 0;
}

int g_091_cres_loopbrk_loopre_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(6); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_092_cres_straight_andsep_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    other(6);
    if (c && !t->buf) return a[100];
    return 0;
}

int g_093_ws_elseonly_andsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    if (c) { other(9); } else { clr_w(w); }
    if (c && !w->s) return a[100];
    return 0;
}

int g_094_cres_while_ne0_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    while (c) {
        other(6);
        c = ok(2);
    }
    if (t->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_095_tin_andr_eq0_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    if (c) { clear(&t->in); }
    if (t->in.buf == 0) return a[100];
    return 0;
}

int g_096_wsb_loopcont_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_w(w);
    }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_097_alias_condcall_orsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    while (ok(3)) { init(u); }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_098_sb_andcall_loopre_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    if (c && ok(1)) { init(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_099_ws_ifc_neg_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    if (c) { clr_w(w); }
    if (!w->s) return a[100];
    return 0;
}

int g_100_ws_inif2_pos_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { if (n > 1) { clr_w(w); } }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_101_tin_dowhile_andsep_g4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    do {
        clear(&t->in);
    } while (0);
    if (c && !t->in.buf) return a[100];
    return 0;
}

int g_102_tin_condcall_orsep_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    while (ok(3)) { clear(&t->in); }
    if (!t->in.buf || c > 100) return a[100];
    return 0;
}

int g_103_wsb_loopfor_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_w(w);
    }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_104_ws_orcall_neg_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c || ok(1)) { other(4); }
    if (!w->s) return a[100];
    return 0;
}

int g_105_lnx_loopcont_loopre_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_l(l);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next) return a[100];
    }
    return 0;
}

int g_106_tin_loopfor_andsep_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_t(t);
    }
    if (c && !t->in.buf) return a[100];
    return 0;
}

int g_107_t3_loopcont_neg_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_t(&t3->t);
    }
    if (!t3->t.in.buf) return a[100];
    return 0;
}

int g_108_alias_argcall_pos_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    other(ok(1));
    if (c) { init(u); }
    if (u->buf) return 0;
    return a[100];
    return 0;
}

int g_109_sb_inif2_andsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { other(1); } }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_110_lnd_loopbrk_andsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_l(l->next); break; }
    }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_111_ws_ifelse_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { other(4); } else { other(9); }
    if (c && !w->s) return a[100];
    return 0;
}

int g_112_alias_dowhile_neg_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    do {
        clear(s);
    } while (0);
    if (!u->buf) return a[100];
    return 0;
}

int g_113_qo_andcall_loopre_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c && ok(1)) { other(7); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_114_wsb_dowhile_eq0_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    do {
        clr_w(w);
    } while (0);
    if (w->s->buf == 0) return a[100];
    return 0;
}

int g_115_lnd_dowhile_ne0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    do {
        clr_l(l->next);
    } while (0);
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_116_sb_andr_pos_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c) { init(s); }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_117_t3_orcall_orsep_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    if (c || ok(1)) { clr_t3(t3); }
    if (!t3->t.in.buf || c > 100) return a[100];
    return 0;
}

int g_118_lnd_condcall_pos_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    while (ok(3)) { clr_l(l); }
    if (l->next->d) return 0;
    return a[100];
    return 0;
}

int g_119_wsb_elseonly_andsep_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { other(9); } else { init(w->s); }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_120_cres_dowhile_eq0_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    do {
        clear(t);
    } while (0);
    if (t->buf == 0) return a[100];
    return 0;
}

int g_121_tin_loopbrk_loopre_g4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(2); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->in.buf) return a[100];
    }
    return 0;
}

int g_122_wsb_loopbrk_orsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(3); break; }
    }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_123_lnd_argcall_andsep_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    other(ok(1));
    if (c) { clr_l(l->next); }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_124_t3_dowhile_pos_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    do {
        clr_t3(t3);
    } while (0);
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_125_sb_argcall_andsep_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    other(ok(1));
    if (c) { clear(s); }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_126_wsb_loopbrk_pos_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(w->s); break; }
    }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_127_lnx_loopcont_pos_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_l(l);
    }
    if (l->next) return 0;
    return a[100];
    return 0;
}

int g_128_t3_condcall_pos_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    while (ok(3)) { clr_t3(t3); }
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_129_ws_loopbrk_loopre_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_w(w); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s) return a[100];
    }
    return 0;
}

int g_130_wsb_loopfor_loopre_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_w(w);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_131_qo_inif2_loopre_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    if (c) { if (n > 1) { clr_q(q); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_132_t3_andcall_andsep_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    if (c && ok(1)) { clr_t(&t3->t); }
    if (c && !t3->t.in.buf) return a[100];
    return 0;
}

int g_133_t3_andcall_pos_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    if (c && ok(1)) { clr_t(&t3->t); }
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_134_t3_loopcont_loopre_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_t3(t3);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_135_cres_loopcont_loopre_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(t);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_136_sbn_loopbrk_orsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clear(s); break; }
    }
    if (!s->buf || c > 100) return a[100];
    return 0;
}

int g_137_lnd_condcall_ne0_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    while (ok(3)) { clr_l(l); }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_138_wsb_andcall_orsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    if (c && ok(1)) { clr_w(w); }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_139_cres_loopbrk_ne0_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clear(t); break; }
    }
    if (t->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_140_qo_loopfor_neg_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_q(q);
    }
    if (!q->other) return a[100];
    return 0;
}

int g_141_wsb_argcall_loopre_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    other(ok(1));
    if (c) { clr_w(w); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_142_alias_straight_eq0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    clear(s);
    if (u->buf == 0) return a[100];
    return 0;
}

int g_143_ws_loopbrk_eq0_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(4); break; }
    }
    if (w->s == 0) return a[100];
    return 0;
}

int g_144_t3_ifc_loopre_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { clear(&t3->t.in); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_145_cres_loopfor_eq0_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        other(6);
    }
    if (t->buf == 0) return a[100];
    return 0;
}

int g_146_lnd_argcall_pos_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    other(ok(1));
    if (c) { clr_l(l->next); }
    if (l->next->d) return 0;
    return a[100];
    return 0;
}

int g_147_sb_dowhile_loopre_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    do {
        other(1);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_148_alias_inif2_pos_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clear(s); } }
    if (u->buf) return 0;
    return a[100];
    return 0;
}

int g_149_lnx_loopbrk_orsep_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_l(l); break; }
    }
    if (!l->next || c > 100) return a[100];
    return 0;
}

int g_150_t3_dowhile_loopre_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    do {
        clr_t3(t3);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_151_qo_loopcont_eq0_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_q(q);
    }
    if (q->other == 0) return a[100];
    return 0;
}

int g_152_alias_ifelse_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c) { init(u); } else { other(9); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!u->buf) return a[100];
    }
    return 0;
}

int g_153_wsb_dowhile_orsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    do {
        init(w->s);
    } while (0);
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_154_t3_argcall_loopre_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    other(ok(1));
    if (c) { clear(&t3->t.in); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_155_alias_ifc_pos_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (c && !u->buf) return 0;
    if (!u->buf) return 0;
    if (c) { clear(s); }
    if (u->buf) return 0;
    return a[100];
    return 0;
}

int g_156_sbn_loopfor_eq0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clear(s);
    }
    if (s->buf == 0) return a[100];
    return 0;
}

int g_157_tin_orcall_eq0_g4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    if (c || ok(1)) { clr_t(t); }
    if (t->in.buf == 0) return a[100];
    return 0;
}

int g_158_qo_andcall_eq0_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c && ok(1)) { clr_q(q); }
    if (q->other == 0) return a[100];
    return 0;
}

int g_159_wsb_elseonly_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { other(9); } else { clr_w(w); }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_160_sbn_condcall_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    while (ok(3)) { clear(s); }
    if (!s->buf) return a[100];
    return 0;
}

int g_161_cres_andr_eq0_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    if (c) { clear(t); }
    if (t->buf == 0) return a[100];
    return 0;
}

int g_162_sb_ifc_neg_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { init(s); }
    if (!s->buf) return a[100];
    return 0;
}

int g_163_tin_andcall_andsep_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    if (c && ok(1)) { other(2); }
    if (c && !t->in.buf) return a[100];
    return 0;
}

int g_164_qo_straight_neg_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    clr_q(q);
    if (!q->other) return a[100];
    return 0;
}

int g_165_qo_argcall_neg_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    other(ok(1));
    if (c) { clr_q(q); }
    if (!q->other) return a[100];
    return 0;
}

int g_166_cres_while_orsep_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    while (c) {
        clear(t);
        c = ok(2);
    }
    if (!t->buf || c > 100) return a[100];
    return 0;
}

int g_167_qo_andcall_orsep_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    if (c && ok(1)) { clr_q(q); }
    if (!q->other || c > 100) return a[100];
    return 0;
}

int g_168_wsb_inif2_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { if (n > 1) { clr_w(w); } }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_169_alias_loopbrk_orsep_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(u); break; }
    }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_170_qo_loopfor_andsep_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_q(q);
    }
    if (c && !q->other) return a[100];
    return 0;
}

int g_171_cres_elseonly_loopre_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    if (c) { other(9); } else { clear(t); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_172_sbn_condcall_ne0_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    while (ok(3)) { clear(s); }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_173_sb_elseonly_eq0_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c) { other(9); } else { other(1); }
    if (s->buf == 0) return a[100];
    return 0;
}

int g_174_cres_dowhile_pos_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    do {
        other(6);
    } while (0);
    if (t->buf) return 0;
    return a[100];
    return 0;
}

int g_175_ws_inif2_orsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { if (n > 1) { clr_w(w); } }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_176_lnx_while_eq0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    while (c) {
        clr_l(l);
        c = ok(2);
    }
    if (l->next == 0) return a[100];
    return 0;
}

int g_177_wsb_argcall_neg_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    other(ok(1));
    if (c) { init(w->s); }
    if (!w->s->buf) return a[100];
    return 0;
}

int g_178_sb_loopcont_andsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        init(s);
    }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_179_wsb_inif2_loopre_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { if (n > 1) { init(w->s); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_180_wsb_ifc_loopre_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    if (c) { init(w->s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_181_wsb_ifelse_ne0_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); } else { other(9); }
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_182_sbn_while_pos_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    while (c) {
        other(8);
        c = ok(2);
    }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_183_cres_condcall_andsep_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    while (ok(3)) { other(6); }
    if (c && !t->buf) return a[100];
    return 0;
}

int g_184_cres_argcall_andsep_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    other(ok(1));
    if (c) { clear(t); }
    if (c && !t->buf) return a[100];
    return 0;
}

int g_185_alias_loopbrk_andsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (c && !u->buf) return 0;
    if (!u->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clear(s); break; }
    }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_186_t3_dowhile_neg_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    do {
        clr_t(&t3->t);
    } while (0);
    if (!t3->t.in.buf) return a[100];
    return 0;
}

int g_187_t3_ifc_pos_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { clear(&t3->t.in); }
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_188_qo_while_ne0_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    while (c) {
        clr_q(q);
        c = ok(2);
    }
    if (q->other != 0) return 0;
    return a[100];
    return 0;
}

int g_189_tin_straight_eq0_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    other(2);
    if (t->in.buf == 0) return a[100];
    return 0;
}

int g_190_wsb_loopbrk_ne0_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(3); break; }
    }
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_191_sbn_andcall_loopre_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c && ok(1)) { clear(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_192_qo_nested_andsep_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_q(q); }
        }
    }
    if (c && !q->other) return a[100];
    return 0;
}

int g_193_lnx_dowhile_loopre_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    do {
        other(5);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next) return a[100];
    }
    return 0;
}

int g_194_cres_argcall_pos_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    other(ok(1));
    if (c) { clear(t); }
    if (t->buf) return 0;
    return a[100];
    return 0;
}

int g_195_lnd_loopfor_loopre_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_l(l);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_196_qo_orcall_pos_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c || ok(1)) { other(7); }
    if (q->other) return 0;
    return a[100];
    return 0;
}

int g_197_lnd_nested_andsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_l(l); }
        }
    }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_198_lnd_andcall_ne0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    if (c && ok(1)) { clr_l(l); }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_199_qo_dowhile_ne0_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    do {
        other(7);
    } while (0);
    if (q->other != 0) return 0;
    return a[100];
    return 0;
}

int g_200_lnx_condcall_loopre_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    while (ok(3)) { clr_l(l); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next) return a[100];
    }
    return 0;
}

int g_201_lnd_ifc_eq0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    if (c) { clr_l(l->next); }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_202_sb_loopbrk_loopre_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(1); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_203_sb_orcall_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c || ok(1)) { init(s); }
    if (!s->buf) return a[100];
    return 0;
}

int g_204_lnx_elseonly_andsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    if (c) { other(9); } else { other(5); }
    if (c && !l->next) return a[100];
    return 0;
}

int g_205_t3_andcall_loopre_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c && ok(1)) { clr_t3(t3); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_206_sbn_andcall_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c && ok(1)) { other(8); }
    if (!s->buf) return a[100];
    return 0;
}

int g_207_sbn_nested_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { other(8); }
        }
    }
    if (!s->buf) return a[100];
    return 0;
}

int g_208_sbn_andr_pos_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { other(8); }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_209_lnd_elseonly_andsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { other(9); } else { clr_l(l); }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_210_sbn_dowhile_eq0_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    do {
        other(8);
    } while (0);
    if (s->buf == 0) return a[100];
    return 0;
}

int g_211_qo_dowhile_pos_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    do {
        other(7);
    } while (0);
    if (q->other) return 0;
    return a[100];
    return 0;
}

int g_212_t3_condcall_ne0_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    while (ok(3)) { clear(&t3->t.in); }
    if (t3->t.in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_213_lnd_ifelse_orsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { clr_l(l->next); } else { other(9); }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_214_tin_dowhile_loopre_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    do {
        other(2);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->in.buf) return a[100];
    }
    return 0;
}

int g_215_cres_straight_eq0_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    clear(t);
    if (t->buf == 0) return a[100];
    return 0;
}

int g_216_t3_straight_pos_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    clr_t(&t3->t);
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_217_lnd_argcall_orsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    other(ok(1));
    if (c) { clr_l(l->next); }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_218_alias_loopbrk_pos_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(u); break; }
    }
    if (u->buf) return 0;
    return a[100];
    return 0;
}

int g_219_ws_ifelse_ne0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { clr_w(w); } else { other(9); }
    if (w->s != 0) return 0;
    return a[100];
    return 0;
}

int g_220_sb_loopcont_orsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        init(s);
    }
    if (!s->buf || c > 100) return a[100];
    return 0;
}

int g_221_sb_ifc_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { other(1); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_222_lnx_ifelse_orsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    if (c) { clr_l(l); } else { other(9); }
    if (!l->next || c > 100) return a[100];
    return 0;
}

int g_223_wsb_straight_orsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    init(w->s);
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_224_lnd_inif2_loopre_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    if (c) { if (n > 1) { clr_l(l->next); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_225_lnx_dowhile_orsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    do {
        other(5);
    } while (0);
    if (!l->next || c > 100) return a[100];
    return 0;
}

int g_226_wsb_loopfor_orsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_w(w);
    }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_227_wsb_loopbrk_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(w->s); break; }
    }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_228_qo_straight_andsep_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    other(7);
    if (c && !q->other) return a[100];
    return 0;
}

int g_229_ws_nested_orsep_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_w(w); }
        }
    }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_230_ws_argcall_eq0_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    other(ok(1));
    if (c) { clr_w(w); }
    if (w->s == 0) return a[100];
    return 0;
}

int s_001_sb_v0(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    other(1);
    if (!s->buf) return 0;
    if (!s->buf) return a[100];
    other(2);
    return 0;
}

int s_002_sb_v1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (s->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_003_sb_v2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    use(0);
    if (s->buf) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_004_sb_v3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { } else { }
    if (s->buf != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_005_sb_v4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!s->buf) return a[100];
    other(5);
    return 0;
}

int s_006_sb_v5(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    while (c) { c = 0; }
    if (s->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_007_tin_v0(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    other(1);
    if (!t->in.buf) return 0;
    if (!t->in.buf) return a[100];
    other(2);
    return 0;
}

int s_008_tin_v1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    if (t->in.buf == 0) return a[100];
    other(5);
    return 0;
}

int s_009_tin_v2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    use(0);
    if (t->in.buf) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_010_tin_v3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    if (c) { } else { }
    if (t->in.buf != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_011_tin_v4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!t->in.buf) return a[100];
    other(5);
    return 0;
}

int s_012_tin_v5(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    while (c) { c = 0; }
    if (t->in.buf == 0) return a[100];
    other(5);
    return 0;
}

int s_013_t3_v0(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    other(1);
    if (!t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return a[100];
    other(2);
    return 0;
}

int s_014_t3_v1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    if (t3->t.in.buf == 0) return a[100];
    other(5);
    return 0;
}

int s_015_t3_v2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    use(0);
    if (t3->t.in.buf) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_016_t3_v3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { } else { }
    if (t3->t.in.buf != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_017_t3_v4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!t3->t.in.buf) return a[100];
    other(5);
    return 0;
}

int s_018_t3_v5(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    while (c) { c = 0; }
    if (t3->t.in.buf == 0) return a[100];
    other(5);
    return 0;
}

int s_019_wsb_v0(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    other(1);
    if (!w->s->buf) return 0;
    if (!w->s->buf) return a[100];
    other(2);
    return 0;
}

int s_020_wsb_v1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    if (w->s->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_021_wsb_v2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    use(0);
    if (w->s->buf) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_022_wsb_v3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    if (c) { } else { }
    if (w->s->buf != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_023_wsb_v4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!w->s->buf) return a[100];
    other(5);
    return 0;
}

int s_024_wsb_v5(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    while (c) { c = 0; }
    if (w->s->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_025_ws_v0(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    other(1);
    if (!w->s) return 0;
    if (!w->s) return a[100];
    other(2);
    return 0;
}

int s_026_ws_v1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (w->s == 0) return a[100];
    other(5);
    return 0;
}

int s_027_ws_v2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    use(0);
    if (w->s) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_028_ws_v3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    if (c) { } else { }
    if (w->s != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_029_ws_v4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!w->s) return a[100];
    other(5);
    return 0;
}

int s_030_ws_v5(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    while (c) { c = 0; }
    if (w->s == 0) return a[100];
    other(5);
    return 0;
}

int s_031_lnx_v0(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    other(1);
    if (!l->next) return 0;
    if (!l->next) return a[100];
    other(2);
    return 0;
}

int s_032_lnx_v1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    if (l->next == 0) return a[100];
    other(5);
    return 0;
}

int s_033_lnx_v2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    use(0);
    if (l->next) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_034_lnx_v3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    if (c) { } else { }
    if (l->next != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_035_lnx_v4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!l->next) return a[100];
    other(5);
    return 0;
}

int s_036_lnx_v5(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    while (c) { c = 0; }
    if (l->next == 0) return a[100];
    other(5);
    return 0;
}

int s_037_alias_v0(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    other(1);
    if (!u->buf) return 0;
    if (!u->buf) return a[100];
    other(2);
    return 0;
}

int s_038_alias_v1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (u->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_039_alias_v2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    use(0);
    if (u->buf) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_040_alias_v3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (c && !u->buf) return 0;
    if (!u->buf) return 0;
    if (c) { } else { }
    if (u->buf != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_041_alias_v4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!u->buf) return a[100];
    other(5);
    return 0;
}

int s_042_alias_v5(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    while (c) { c = 0; }
    if (u->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_043_cres_v0(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    other(1);
    if (!t->buf) return 0;
    if (!t->buf) return a[100];
    other(2);
    return 0;
}

int s_044_cres_v1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    if (t->buf == 0) return a[100];
    other(5);
    return 0;
}

int s_045_cres_v2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    use(0);
    if (t->buf) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_046_cres_v3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    if (c) { } else { }
    if (t->buf != 0) return 0;
    return a[100];
    other(5);
    return 0;
}

int s_047_cres_v4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
    }
    if (!t->buf) return a[100];
    other(5);
    return 0;
}

int s_048_cres_v5(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    while (c) { c = 0; }
    if (t->buf == 0) return a[100];
    other(5);
    return 0;
}
