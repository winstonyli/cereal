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

int g_001_qo_argcall_loopre_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    other(ok(1));
    if (c) { clr_q(q); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_002_qo_ifc_neg_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c) { other(7); }
    if (!q->other) return a[100];
    return 0;
}

int g_003_ws_loopfor_eq0_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_w(w);
    }
    if (w->s == 0) return a[100];
    return 0;
}

int g_004_qo_andr_neg_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    if (c) { clr_q(q); }
    if (!q->other) return a[100];
    return 0;
}

int g_005_ws_condcall_loopre_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    while (ok(3)) { clr_w(w); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s) return a[100];
    }
    return 0;
}

int g_006_alias_loopbrk_neg_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(u); break; }
    }
    if (!u->buf) return a[100];
    return 0;
}

int g_007_ws_loopcont_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_w(w);
    }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_008_wsb_orcall_orsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    if (c || ok(1)) { init(w->s); }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_009_lnd_goto_ne0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { clr_l(l->next); goto L1; }
    L1: ;
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_010_cres_elseonly_pos_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    if (c) { other(9); } else { other(6); }
    if (t->buf) return 0;
    return a[100];
    return 0;
}

int g_011_tin_inif2_pos_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clr_t(t); } }
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_012_wsb_inif2_orsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    if (c) { if (n > 1) { other(3); } }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_013_lnd_loopbrk_loopre_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_l(l->next); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_014_cres_while_andsep_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    while (c) {
        clear(t);
        c = ok(2);
    }
    if (c && !t->buf) return a[100];
    return 0;
}

int g_015_lnd_elseonly_loopre_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    if (c) { other(9); } else { clr_l(l); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_016_alias_andcall_neg_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c && ok(1)) { clear(s); }
    if (!u->buf) return a[100];
    return 0;
}

int g_017_lnx_while_eq0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    while (c) {
        other(5);
        c = ok(2);
    }
    if (l->next == 0) return a[100];
    return 0;
}

int g_018_ws_condcall_ne0_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    while (ok(3)) { other(4); }
    if (w->s != 0) return 0;
    return a[100];
    return 0;
}

int g_019_qo_argcall_pos_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    other(ok(1));
    if (c) { other(7); }
    if (q->other) return 0;
    return a[100];
    return 0;
}

int g_020_wsb_ifc_andsep_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_021_lnx_condcall_neg_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    while (ok(3)) { clr_l(l); }
    if (!l->next) return a[100];
    return 0;
}

int g_022_qo_gotoskip_neg_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    if (!c) goto L1;
    other(7);
    L1: ;
    if (!q->other) return a[100];
    return 0;
}

int g_023_t3_while_orsep_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    while (c) {
        clear(&t3->t.in);
        c = ok(2);
    }
    if (!t3->t.in.buf || c > 100) return a[100];
    return 0;
}

int g_024_cres_ifc_orsep_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    if (c) { other(6); }
    if (!t->buf || c > 100) return a[100];
    return 0;
}

int g_025_cres_andcall_pos_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    if (c && ok(1)) { other(6); }
    if (t->buf) return 0;
    return a[100];
    return 0;
}

int g_026_lnd_straight_ne0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    clr_l(l->next);
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_027_sb_gotoskip_andsep_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (!c) goto L1;
    init(s);
    L1: ;
    if (c && !s->buf) return a[100];
    return 0;
}

int g_028_ws_loopcont_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        other(4);
    }
    if (c && !w->s) return a[100];
    return 0;
}

int g_029_t3_loopcont_pos_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_t3(t3);
    }
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_030_alias_condcall_andsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    while (ok(3)) { init(u); }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_031_alias_andcall_andsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    if (c && ok(1)) { init(u); }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_032_lnd_andr_eq0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    if (c) { clr_l(l->next); }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_033_lnx_orcall_eq0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    if (c || ok(1)) { clr_l(l); }
    if (l->next == 0) return a[100];
    return 0;
}

int g_034_sbn_ifc_pos_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { other(8); }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_035_tin_andr_pos_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    if (c) { clear(&t->in); }
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_036_ws_nested_pos_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_w(w); }
        }
    }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_037_alias_ifc_orsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c) { init(u); }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_038_lnd_condcall_orsep_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    while (ok(3)) { clr_l(l->next); }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_039_cres_argcall_neg_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    other(ok(1));
    if (c) { clear(t); }
    if (!t->buf) return a[100];
    return 0;
}

int g_040_wsb_while_loopre_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    while (c) {
        other(3);
        c = ok(2);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_041_wsb_andr_andsep_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_042_ws_gotoskip_ne0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (!c) goto L1;
    other(4);
    L1: ;
    if (w->s != 0) return 0;
    return a[100];
    return 0;
}

int g_043_ws_loopcont_neg_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        other(4);
    }
    if (!w->s) return a[100];
    return 0;
}

int g_044_qo_while_neg_g2(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) return 0;
    while (c) {
        clr_q(q);
        c = ok(2);
    }
    if (!q->other) return a[100];
    return 0;
}

int g_045_ws_gotoskip_andsep_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    if (!c) goto L1;
    other(4);
    L1: ;
    if (c && !w->s) return a[100];
    return 0;
}

int g_046_sbn_loopcont_orsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(s);
    }
    if (!s->buf || c > 100) return a[100];
    return 0;
}

int g_047_lnd_ifc_andsep_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    if (c) { clr_l(l->next); }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_048_t3_goto_loopre_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    if (c) { clr_t(&t3->t); goto L1; }
    L1: ;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_049_ws_condcall_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    while (ok(3)) { other(4); }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_050_alias_inif2_orsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c) { if (n > 1) { clear(s); } }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_051_sbn_andcall_pos_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c && ok(1)) { other(8); }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_052_ws_loopbrk_neg_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(4); break; }
    }
    if (!w->s) return a[100];
    return 0;
}

int g_053_lnd_andcall_neg_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c && ok(1)) { clr_l(l->next); }
    if (!l->next->d) return a[100];
    return 0;
}

int g_054_sbn_goto_pos_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { other(8); goto L1; }
    L1: ;
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_055_lnd_ifelse_eq0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    if (c) { clr_l(l->next); } else { other(9); }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_056_t3_dowhile_ne0_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    do {
        clr_t3(t3);
    } while (0);
    if (t3->t.in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_057_cres_andcall_ne0_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    if (c && ok(1)) { clear(t); }
    if (t->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_058_sb_ifc_neg_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { init(s); }
    if (!s->buf) return a[100];
    return 0;
}

int g_059_t3_loopcont_neg_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_t3(t3);
    }
    if (!t3->t.in.buf) return a[100];
    return 0;
}

int g_060_qo_orcall_orsep_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    if (c || ok(1)) { clr_q(q); }
    if (!q->other || c > 100) return a[100];
    return 0;
}

int g_061_sbn_gotoskip_neg_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (!c) goto L1;
    clear(s);
    L1: ;
    if (!s->buf) return a[100];
    return 0;
}

int g_062_cres_dowhile_ne0_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    do {
        clear(t);
    } while (0);
    if (t->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_063_cres_ifelse_neg_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    if (c) { clear(t); } else { other(9); }
    if (!t->buf) return a[100];
    return 0;
}

int g_064_ws_inif2_orsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clr_w(w); } }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_065_ws_loopcont_orsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_w(w);
    }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_066_qo_loopbrk_andsep_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_q(q); break; }
    }
    if (c && !q->other) return a[100];
    return 0;
}

int g_067_wsb_elseonly_loopre_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { other(9); } else { other(3); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_068_ws_dowhile_eq0_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    do {
        other(4);
    } while (0);
    if (w->s == 0) return a[100];
    return 0;
}

int g_069_sbn_loopfor_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        other(8);
    }
    if (!s->buf) return a[100];
    return 0;
}

int g_070_sbn_andr_neg_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { other(8); }
    if (!s->buf) return a[100];
    return 0;
}

int g_071_sbn_loopcont_ne0_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(s);
    }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_072_wsb_nested_neg_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { init(w->s); }
        }
    }
    if (!w->s->buf) return a[100];
    return 0;
}

int g_073_alias_inif2_pos_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    if (c) { if (n > 1) { clear(s); } }
    if (u->buf) return 0;
    return a[100];
    return 0;
}

int g_074_sb_condcall_loopre_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    while (ok(3)) { init(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_075_tin_ifc_orsep_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    if (c) { other(2); }
    if (!t->in.buf || c > 100) return a[100];
    return 0;
}

int g_076_alias_elseonly_orsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (c && !u->buf) return 0;
    if (!u->buf) return 0;
    if (c) { other(9); } else { init(u); }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_077_sb_while_orsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    while (c) {
        other(1);
        c = ok(2);
    }
    if (!s->buf || c > 100) return a[100];
    return 0;
}

int g_078_wsb_dowhile_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    do {
        init(w->s);
    } while (0);
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_079_sb_orcall_orsep_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c || ok(1)) { clear(s); }
    if (!s->buf || c > 100) return a[100];
    return 0;
}

int g_080_cres_while_loopre_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    while (c) {
        clear(t);
        c = ok(2);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_081_cres_while_neg_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    while (c) {
        clear(t);
        c = ok(2);
    }
    if (!t->buf) return a[100];
    return 0;
}

int g_082_t3_orcall_ne0_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    if (c || ok(1)) { clr_t3(t3); }
    if (t3->t.in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_083_wsb_dowhile_ne0_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    do {
        clr_w(w);
    } while (0);
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_084_lnd_gotoskip_andsep_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    if (!c) goto L1;
    clr_l(l);
    L1: ;
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_085_wsb_ifc_pos_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_086_lnd_argcall_andsep_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    other(ok(1));
    if (c) { clr_l(l); }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_087_ws_loopbrk_eq0_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_w(w); break; }
    }
    if (w->s == 0) return a[100];
    return 0;
}

int g_088_wsb_nested_orsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { other(3); }
        }
    }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_089_lnx_loopfor_andsep_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        other(5);
    }
    if (c && !l->next) return a[100];
    return 0;
}

int g_090_alias_while_orsep_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    while (c) {
        init(u);
        c = ok(2);
    }
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_091_wsb_dowhile_loopre_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    do {
        other(3);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_092_sb_elseonly_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c) { other(9); } else { clear(s); }
    if (!s->buf) return a[100];
    return 0;
}

int g_093_cres_inif2_andsep_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    if (c) { if (n > 1) { clear(t); } }
    if (c && !t->buf) return a[100];
    return 0;
}

int g_094_ws_orcall_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c || ok(1)) { clr_w(w); }
    if (c && !w->s) return a[100];
    return 0;
}

int g_095_wsb_loopcont_eq0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        init(w->s);
    }
    if (w->s->buf == 0) return a[100];
    return 0;
}

int g_096_lnd_argcall_neg_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    other(ok(1));
    if (c) { clr_l(l->next); }
    if (!l->next->d) return a[100];
    return 0;
}

int g_097_lnx_dowhile_neg_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    do {
        clr_l(l);
    } while (0);
    if (!l->next) return a[100];
    return 0;
}

int g_098_t3_elseonly_loopre_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    if (c) { other(9); } else { clr_t(&t3->t); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_099_ws_nested_andsep_g1(struct W *w, int *a, int c, int n)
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
    if (c && !w->s) return a[100];
    return 0;
}

int g_100_cres_goto_neg_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    if (c) { clear(t); goto L1; }
    L1: ;
    if (!t->buf) return a[100];
    return 0;
}

int g_101_sb_nested_neg_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clear(s); }
        }
    }
    if (!s->buf) return a[100];
    return 0;
}

int g_102_sb_straight_loopre_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    other(1);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_103_sbn_condcall_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    while (ok(3)) { clear(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_104_lnd_loopfor_neg_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_l(l->next);
    }
    if (!l->next->d) return a[100];
    return 0;
}

int g_105_tin_loopcont_orsep_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_t(t);
    }
    if (!t->in.buf || c > 100) return a[100];
    return 0;
}

int g_106_cres_ifc_loopre_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    if (c) { clear(t); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_107_sbn_elseonly_andsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { other(9); } else { other(8); }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_108_lnx_elseonly_loopre_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    if (c) { other(9); } else { clr_l(l); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next) return a[100];
    }
    return 0;
}

int g_109_sb_nested_ne0_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clear(s); }
        }
    }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_110_wsb_gotoskip_loopre_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    if (!c) goto L1;
    init(w->s);
    L1: ;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s->buf) return a[100];
    }
    return 0;
}

int g_111_t3_dowhile_loopre_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    do {
        clear(&t3->t.in);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_112_alias_inif2_loopre_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    if (c) { if (n > 1) { init(u); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!u->buf) return a[100];
    }
    return 0;
}

int g_113_alias_condcall_pos_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    while (ok(3)) { init(u); }
    if (u->buf) return 0;
    return a[100];
    return 0;
}

int g_114_ws_andcall_loopre_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    if (c && ok(1)) { other(4); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s) return a[100];
    }
    return 0;
}

int g_115_t3_while_loopre_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    while (c) {
        clr_t(&t3->t);
        c = ok(2);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_116_cres_condcall_neg_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    while (ok(3)) { other(6); }
    if (!t->buf) return a[100];
    return 0;
}

int g_117_ws_andcall_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    if (c && ok(1)) { other(4); }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_118_tin_condcall_pos_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    while (ok(3)) { clear(&t->in); }
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_119_lnd_ifelse_orsep_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    if (c) { clr_l(l); } else { other(9); }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_120_t3_andr_ne0_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { clear(&t3->t.in); }
    if (t3->t.in.buf != 0) return 0;
    return a[100];
    return 0;
}

int g_121_lnx_loopcont_neg_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_l(l);
    }
    if (!l->next) return a[100];
    return 0;
}

int g_122_qo_condcall_orsep_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    while (ok(3)) { clr_q(q); }
    if (!q->other || c > 100) return a[100];
    return 0;
}

int g_123_t3_ifc_andsep_g4(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t3->t.in.buf) return 0;
    if (!t3->t.in.buf) return 0;
    if (c) { clr_t3(t3); }
    if (c && !t3->t.in.buf) return a[100];
    return 0;
}

int g_124_lnd_dowhile_loopre_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    do {
        clr_l(l->next);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_125_wsb_ifelse_ne0_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); } else { other(9); }
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_126_t3_nested_neg_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_t3(t3); }
        }
    }
    if (!t3->t.in.buf) return a[100];
    return 0;
}

int g_127_qo_gotoskip_andsep_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    if (!c) goto L1;
    other(7);
    L1: ;
    if (c && !q->other) return a[100];
    return 0;
}

int g_128_wsb_orcall_ne0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    if (c || ok(1)) { init(w->s); }
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_129_lnd_orcall_ne0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c || ok(1)) { clr_l(l); }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_130_wsb_nested_pos_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { other(3); }
        }
    }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_131_lnd_loopfor_eq0_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clr_l(l->next);
    }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_132_t3_gotoskip_pos_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    if (!c) goto L1;
    clr_t3(t3);
    L1: ;
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_133_sb_ifc_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { init(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_134_t3_ifc_loopre_g1(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t3->t.in.buf) return 0;
    if (c) { clr_t3(t3); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_135_ws_condcall_neg_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s) return 0;
    while (ok(3)) { other(4); }
    if (!w->s) return a[100];
    return 0;
}

int g_136_tin_condcall_eq0_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    while (ok(3)) { other(2); }
    if (t->in.buf == 0) return a[100];
    return 0;
}

int g_137_cres_straight_andsep_g1(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (!t->buf) return 0;
    other(6);
    if (c && !t->buf) return a[100];
    return 0;
}

int g_138_sb_dowhile_loopre_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    do {
        init(s);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_139_lnx_straight_neg_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    clr_l(l);
    if (!l->next) return a[100];
    return 0;
}

int g_140_ws_inif2_eq0_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clr_w(w); } }
    if (w->s == 0) return a[100];
    return 0;
}

int g_141_lnd_andr_pos_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { clr_l(l->next); }
    if (l->next->d) return 0;
    return a[100];
    return 0;
}

int g_142_lnd_nested_orsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_l(l); }
        }
    }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_143_lnd_elseonly_eq0_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    if (c) { other(9); } else { clr_l(l->next); }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_144_wsb_gotoskip_ne0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    if (!c) goto L1;
    other(3);
    L1: ;
    if (w->s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_145_t3_dowhile_pos_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    do {
        clear(&t3->t.in);
    } while (0);
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_146_qo_nested_eq0_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_q(q); }
        }
    }
    if (q->other == 0) return a[100];
    return 0;
}

int g_147_alias_elseonly_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c) { other(9); } else { init(u); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!u->buf) return a[100];
    }
    return 0;
}

int g_148_sbn_goto_eq0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    if (c) { other(8); goto L1; }
    L1: ;
    if (s->buf == 0) return a[100];
    return 0;
}

int g_149_ws_inif2_pos_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    if (c) { if (n > 1) { clr_w(w); } }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_150_qo_gotoskip_pos_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    if (!c) goto L1;
    other(7);
    L1: ;
    if (q->other) return 0;
    return a[100];
    return 0;
}

int g_151_ws_ifc_pos_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { clr_w(w); }
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_152_cres_while_ne0_g4(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (c && !t->buf) return 0;
    if (!t->buf) return 0;
    while (c) {
        other(6);
        c = ok(2);
    }
    if (t->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_153_t3_condcall_andsep_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    while (ok(3)) { clr_t(&t3->t); }
    if (c && !t3->t.in.buf) return a[100];
    return 0;
}

int g_154_tin_while_pos_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    while (c) {
        other(2);
        c = ok(2);
    }
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_155_ws_while_orsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    while (c) {
        other(4);
        c = ok(2);
    }
    if (!w->s || c > 100) return a[100];
    return 0;
}

int g_156_tin_andcall_pos_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    if (c && ok(1)) { other(2); }
    if (t->in.buf) return 0;
    return a[100];
    return 0;
}

int g_157_tin_while_eq0_g2(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) return 0;
    while (c) {
        other(2);
        c = ok(2);
    }
    if (t->in.buf == 0) return a[100];
    return 0;
}

int g_158_lnd_ifelse_andsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    if (c) { clr_l(l->next); } else { other(9); }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_159_cres_straight_loopre_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    other(6);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_160_sb_straight_pos_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    clear(s);
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_161_cres_inif2_loopre_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clear(t); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->buf) return a[100];
    }
    return 0;
}

int g_162_sbn_inif2_andsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { if (n > 1) { clear(s); } }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_163_ws_andr_neg_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { clr_w(w); }
    if (!w->s) return a[100];
    return 0;
}

int g_164_ws_loopcont_ne0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        other(4);
    }
    if (w->s != 0) return 0;
    return a[100];
    return 0;
}

int g_165_ws_orcall_neg_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) { return 0; }
    else { }
    if (c || ok(1)) { clr_w(w); }
    if (!w->s) return a[100];
    return 0;
}

int g_166_qo_while_andsep_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    while (c) {
        other(7);
        c = ok(2);
    }
    if (c && !q->other) return a[100];
    return 0;
}

int g_167_cres_inif2_neg_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    if (c) { if (n > 1) { other(6); } }
    if (!t->buf) return a[100];
    return 0;
}

int g_168_lnx_while_andsep_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    while (c) {
        clr_l(l);
        c = ok(2);
    }
    if (c && !l->next) return a[100];
    return 0;
}

int g_169_lnd_gotoskip_loopre_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) return 0;
    if (!c) goto L1;
    clr_l(l);
    L1: ;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!l->next->d) return a[100];
    }
    return 0;
}

int g_170_lnx_goto_orsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    if (c) { other(5); goto L1; }
    L1: ;
    if (!l->next || c > 100) return a[100];
    return 0;
}

int g_171_lnd_loopcont_eq0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_l(l->next);
    }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_172_sb_gotoskip_orsep_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (!c) goto L1;
    init(s);
    L1: ;
    if (!s->buf || c > 100) return a[100];
    return 0;
}

int g_173_alias_ifc_ne0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) { return 0; }
    else { }
    if (c) { clear(s); }
    if (u->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_174_lnx_loopbrk_orsep_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(5); break; }
    }
    if (!l->next || c > 100) return a[100];
    return 0;
}

int g_175_t3_nested_pos_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_t3(t3); }
        }
    }
    if (t3->t.in.buf) return 0;
    return a[100];
    return 0;
}

int g_176_sbn_inif2_ne0_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!s->buf) return 0;
    if (c) { if (n > 1) { other(8); } }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_177_lnx_while_ne0_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    while (c) {
        clr_l(l);
        c = ok(2);
    }
    if (l->next != 0) return 0;
    return a[100];
    return 0;
}

int g_178_lnx_orcall_pos_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    if (c || ok(1)) { other(5); }
    if (l->next) return 0;
    return a[100];
    return 0;
}

int g_179_ws_goto_pos_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s == 0) return 0;
    if (c) { clr_w(w); goto L1; }
    L1: ;
    if (w->s) return 0;
    return a[100];
    return 0;
}

int g_180_wsb_dowhile_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    do {
        other(3);
    } while (0);
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_181_tin_dowhile_loopre_g4(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !t->in.buf) return 0;
    if (!t->in.buf) return 0;
    do {
        clear(&t->in);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->in.buf) return a[100];
    }
    return 0;
}

int g_182_sb_loopbrk_ne0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { init(s); break; }
    }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_183_alias_andr_neg_g4(struct S *s, int *a, int c, int n)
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

int g_184_ws_andr_eq0_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    if (c) { clr_w(w); }
    if (w->s == 0) return a[100];
    return 0;
}

int g_185_lnx_goto_neg_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) { return 0; }
    else { }
    if (c) { clr_l(l); goto L1; }
    L1: ;
    if (!l->next) return a[100];
    return 0;
}

int g_186_lnd_inif2_orsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    if (c) { if (n > 1) { clr_l(l); } }
    if (!l->next->d || c > 100) return a[100];
    return 0;
}

int g_187_wsb_elseonly_pos_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { other(9); } else { init(w->s); }
    if (w->s->buf) return 0;
    return a[100];
    return 0;
}

int g_188_wsb_goto_neg_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s->buf) return 0;
    if (!w->s->buf) return 0;
    if (c) { other(3); goto L1; }
    L1: ;
    if (!w->s->buf) return a[100];
    return 0;
}

int g_189_wsb_straight_eq0_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    other(3);
    if (w->s->buf == 0) return a[100];
    return 0;
}

int g_190_qo_loopbrk_eq0_g1(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!q->other) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(7); break; }
    }
    if (q->other == 0) return a[100];
    return 0;
}

int g_191_lnd_loopcont_andsep_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clr_l(l);
    }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_192_tin_nested_neg_g1(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!t->in.buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_t(t); }
        }
    }
    if (!t->in.buf) return a[100];
    return 0;
}

int g_193_t3_condcall_orsep_g2(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) return 0;
    while (ok(3)) { clear(&t3->t.in); }
    if (!t3->t.in.buf || c > 100) return a[100];
    return 0;
}

int g_194_sb_ifc_ne0_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { clear(s); }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_195_wsb_condcall_orsep_g3(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) { return 0; }
    else { }
    while (ok(3)) { other(3); }
    if (!w->s->buf || c > 100) return a[100];
    return 0;
}

int g_196_sbn_ifc_ne0_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    if (c) { clear(s); }
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_197_lnd_loopbrk_eq0_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clr_l(l->next); break; }
    }
    if (l->next->d == 0) return a[100];
    return 0;
}

int g_198_qo_inif2_loopre_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { clr_q(q); } }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_199_ws_argcall_neg_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    other(ok(1));
    if (c) { other(4); }
    if (!w->s) return a[100];
    return 0;
}

int g_200_cres_loopfor_eq0_g2(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        other(6);
    }
    if (t->buf == 0) return a[100];
    return 0;
}

int g_201_sb_ifc_pos_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { other(1); }
    if (s->buf) return 0;
    return a[100];
    return 0;
}

int g_202_wsb_goto_andsep_g1(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!w->s->buf) return 0;
    if (c) { init(w->s); goto L1; }
    L1: ;
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_203_alias_goto_eq0_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    if (c) { init(u); goto L1; }
    L1: ;
    if (u->buf == 0) return a[100];
    return 0;
}

int g_204_t3_nested_loopre_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clear(&t3->t.in); }
        }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t3->t.in.buf) return a[100];
    }
    return 0;
}

int g_205_qo_condcall_loopre_g4(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !q->other) return 0;
    if (!q->other) return 0;
    while (ok(3)) { other(7); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!q->other) return a[100];
    }
    return 0;
}

int g_206_lnd_argcall_pos_g1(struct L *l, int *a, int c, int n)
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

int g_207_lnd_nested_neg_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next->d) return 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_l(l->next); }
        }
    }
    if (!l->next->d) return a[100];
    return 0;
}

int g_208_sbn_loopbrk_neg_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(8); break; }
    }
    if (!s->buf) return a[100];
    return 0;
}

int g_209_t3_elseonly_neg_g3(struct T3 *t3, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t3->t.in.buf == 0) { return 0; }
    else { }
    if (c) { other(9); } else { clr_t(&t3->t); }
    if (!t3->t.in.buf) return a[100];
    return 0;
}

int g_210_sbn_andcall_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c && ok(1)) { clear(s); }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_211_lnx_inif2_neg_g4(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !l->next) return 0;
    if (!l->next) return 0;
    if (c) { if (n > 1) { other(5); } }
    if (!l->next) return a[100];
    return 0;
}

int g_212_ws_dowhile_loopre_g4(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !w->s) return 0;
    if (!w->s) return 0;
    do {
        clr_w(w);
    } while (0);
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!w->s) return a[100];
    }
    return 0;
}

int g_213_sb_goto_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    if (c) { init(s); goto L1; }
    L1: ;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_214_sb_loopbrk_loopre_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { clear(s); break; }
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}

int g_215_alias_inif2_andsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    if (c) { if (n > 1) { clear(s); } }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_216_wsb_condcall_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    while (ok(3)) { init(w->s); }
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_217_sb_loopfor_andsep_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        clear(s);
    }
    if (c && !s->buf) return a[100];
    return 0;
}

int g_218_sbn_loopbrk_eq0_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (c && !s->buf) return 0;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 2) { other(8); break; }
    }
    if (s->buf == 0) return a[100];
    return 0;
}

int g_219_alias_argcall_andsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    other(ok(1));
    if (c) { init(u); }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_220_qo_inif2_pos_g3(struct Q *q, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (q->other == 0) { return 0; }
    else { }
    if (c) { if (n > 1) { other(7); } }
    if (q->other) return 0;
    return a[100];
    return 0;
}

int g_221_lnd_while_andsep_g3(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next->d == 0) { return 0; }
    else { }
    while (c) {
        clr_l(l->next);
        c = ok(2);
    }
    if (c && !l->next->d) return a[100];
    return 0;
}

int g_222_cres_while_orsep_g3(int c0, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *t = mk();
    if (t->buf == 0) { return 0; }
    else { }
    while (c) {
        other(6);
        c = ok(2);
    }
    if (!t->buf || c > 100) return a[100];
    return 0;
}

int g_223_alias_dowhile_orsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (u->buf == 0) return 0;
    do {
        init(u);
    } while (0);
    if (!u->buf || c > 100) return a[100];
    return 0;
}

int g_224_lnd_nested_ne0_g1(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (!l->next->d) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
    #pragma cereal invariant j >= 0 && j <= n
            if (j == 1) { clr_l(l); }
        }
    }
    if (l->next->d != 0) return 0;
    return a[100];
    return 0;
}

int g_225_tin_while_loopre_g3(struct T *t, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (t->in.buf == 0) { return 0; }
    else { }
    while (c) {
        other(2);
        c = ok(2);
    }
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (!t->in.buf) return a[100];
    }
    return 0;
}

int g_226_wsb_gotoskip_andsep_g2(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->s->buf == 0) return 0;
    if (!c) goto L1;
    init(w->s);
    L1: ;
    if (c && !w->s->buf) return a[100];
    return 0;
}

int g_227_sbn_gotoskip_ne0_g3(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) { return 0; }
    else { }
    if (!c) goto L1;
    other(8);
    L1: ;
    if (s->buf != 0) return 0;
    return a[100];
    return 0;
}

int g_228_alias_loopfor_neg_g4(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (c && !u->buf) return 0;
    if (!u->buf) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        init(u);
    }
    if (!u->buf) return a[100];
    return 0;
}

int g_229_alias_orcall_andsep_g1(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    struct S *u = s;
    if (!u->buf) return 0;
    if (c || ok(1)) { init(u); }
    if (c && !u->buf) return a[100];
    return 0;
}

int g_230_lnx_andcall_eq0_g2(struct L *l, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (l->next == 0) return 0;
    if (c && ok(1)) { other(5); }
    if (l->next == 0) return a[100];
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
