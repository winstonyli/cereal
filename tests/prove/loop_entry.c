/* A loop starts from what reaches its head (docs/PROVE_LOOP_ENTRY_PLAN.md): the states that arrive at the head, less the cells the loop's
 * own body may change.  A fact established before a loop (an early-return guard, a local set before it, a field array no call in the loop
 * can touch) reaches its body.  One function per case; the name carries the correct verdict (_ok: every goal is proved, or the case is a
 * known gap; _bad: some goal stays not proved).  No _bad function is fully proved.  The expected output has no refusal of the back-edge
 * check ("a loop changes a cell the loop scan missed"); the loop refusal is the goto into a loop body ("more than one entry"); ad_bad and adc_bad refuse for reasons outside loops.
 * Known gaps among the _ok functions (not proved, never wrongly proved): nest_ok, brk_ok, cmp3_ok, e1_ok, se03_ok. */
void ext(int *q);
int ext2(void);
int exti(int x);
struct R { int a[4]; int f; };
struct P { int *p; long n; };

/* ---- o1: early-return guards, stored parameters, field arrays and calls, nested and sibling loops ---- */
/* g1: an early-return guard before the loop (m3 g1) */
int g1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) s += 10 / k;
    return s;
}
/* restated guard: the invariant says it again */
int g2_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 10 / k;
    }
    return s;
}
/* stored parameter, negative: the loop makes k zero */
int g3_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        s += 10 / k;
        k = k - 1;
    }
    return s;
}
/* guard only inside the loop */
int g4_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    for (i = 0; i < n; i++) {
        if (k != 0) s += 10 / k;
    }
    return s;
}
/* the guard tests the wrong way round */
int g4_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    for (i = 0; i < n; i++) {
        if (k == 0) s += 10 / k;
    }
    return s;
}
/* sibling loops: the guard before the first reaches the second */
int g5_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) s += 1;
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* sibling loops, the first stores k: the guard is gone */
int g5_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) k = k - 1;
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a sibling chain of three, nothing stores k */
int g5c_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, j, l;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) s += 1;
    for (j = 0; j < n; j++) s += 2;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* k3: a local set before the loop and not stored in it */
int k3_ok(unsigned *a, unsigned n)
{
#pragma cereal requires $len(a) >= 8 && n < 100
    unsigned lim = 8, i, s = 0;
    for (i = 0; i < n; i++) s += a[i % lim];
    return s;
}
/* k3, negative: the loop stores the local */
int k3_bad(unsigned *a, unsigned n)
{
#pragma cereal requires $len(a) >= 8 && n < 100
    unsigned lim = 8, i, s = 0;
    for (i = 0; i < n; i++) {
        s += a[i % lim];
        lim = lim + 1;
    }
    return s;
}
/* a field array not stored in the loop: a[0] keeps the value set before it */
int fa_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) s += 10 / a[0];
    return s;
}
/* a call in the loop havocs every field array */
int fa_call_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) {
        s += 10 / a[0];
        ext(a);
    }
    return s;
}
/* a call in a different loop does not touch this one's field array (the call loop is a sibling after it) */
int fa_call_other_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) s += 10 / a[0];
    return s;
}
/* nested loops, only the outer stores m: the inner keeps the outer's value (m = i + 1 >= 1) */
int nest_ok(int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, j, m;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        m = i + 1;
        for (j = 0; j < n; j++) s += 10 / m;
    }
    return s;
}
/* nested, the outer stores k at its end: the guard before the loops holds only on the first round */
int nest_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / k;
        k = 0;
    }
    return s;
}
/* nested, nothing in either loop stores k */
int nest2_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* do-while */
int dw_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 100
    int s = 0, i = 0;
    if (k == 0) return 0;
    do {
        s += 10 / k;
    } while (++i < n);
    return s;
}
int dw_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 100
    int s = 0, i = 0;
    do {
        s += 10 / k;
    } while (++i < n);
    return s;
}
/* two forward arrivals, both guard k, by different tests */
int two_ok(int k, int c, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (c > 0) {
        if (k == 0) return 0;
    } else {
        if (k <= 0) return 0;
    }
    for (i = 0; i < n; i++) s += 10 / k;
    return s;
}
/* two forward arrivals, one unguarded */
int two_bad(int k, int c, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (c > 0) {
        if (k == 0) return 0;
    }
    for (i = 0; i < n; i++) s += 10 / k;
    return s;
}
/* two forward arrivals that set a local differently */
int two_cell_ok(int c, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, m;
    if (c > 0) m = 5; else m = 7;
    for (i = 0; i < n; i++) s += 10 / m;
    return s;
}
int two_cell_bad(int c, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i, m;
    if (c > 0) m = 5; else m = 0;
    for (i = 0; i < n; i++) s += 10 / m;
    return s;
}
/* the false-proof shape of an unordered implementation */
int fp_bad(int n, int c)
{
#pragma cereal requires n >= 1
    int i = 0, j = 0, s = 0;
    if (c != 0) goto B;
    if (c == 0 && n > 5) return 0;
A:  i++; if (i < n) goto A;
B:  s += 10 / c; j++; if (j < n) goto B;
    return s;
}
/* a pointer local set before the loop and not moved in it */
int ptr_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 5 && n >= 0 && n < 100
    int *p = a;
    int s = 0, i;
    p += 4;
    for (i = 0; i < n; i++) s += p[0];
    return s;
}
int ptr_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 5 && n >= 0 && n < 100
    int *p = a;
    int s = 0, i;
    p += 4;
    for (i = 0; i < n; i++) {
        s += p[0];
        p++;
    }
    return s;
}
/* a loop entered in a loop after an invariant-carrying sibling: the first's invariant reaches the second */
int inv_chain_ok(int n)
{
#pragma cereal requires n >= 1 && n < 100
    int i, j, s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s += 1;
    }
    for (j = i; j > 0; j--) {
#pragma cereal invariant j >= 0 && j <= n
        s += 10 / j;
    }
    return s;
}
/* a call in a later sibling loop does not reach the first loop's field array */
int fa_call_sib_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) s += 10 / a[0];
    for (j = 0; j < n; j++) ext(a);
    return s;
}
/* a call in an earlier sibling loop havocs the field array before the second loop */
int fa_call_early_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i, j;
    a[0] = 5;
    for (j = 0; j < n; j++) ext(a);
    for (i = 0; i < n; i++) s += 10 / a[0];
    return s;
}
/* the loop stores the field array */
int fa_store_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) {
        s += 10 / a[0];
        a[0] = a[0] - 1;
    }
    return s;
}
/* ---- rev: stores the loop reaches by another name, break and goto paths, comparisons ---- */
/* address-taken local stored through a pointer in the loop */
int ad_bad(int n)
{
#pragma cereal requires n >= 1 && n < 100
    int m = 5, s = 0, i;
    int *p = &m;
    for (i = 0; i < n; i++) { s += 10 / m; *p = 0; }
    return s;
}
/* address-taken local passed to a call in the loop */
int adc_bad(int n)
{
#pragma cereal requires n >= 1 && n < 100
    int m = 5, s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / m; ext(&m); }
    return s;
}
/* store through a param struct field the loop writes via another name */
int fs_bad(struct R *p, int n)
{
#pragma cereal requires n >= 1 && n < 100
    int s = 0, i;
    p->f = 5;
    for (i = 0; i < n; i++) { s += 10 / p->f; p->f = 0; }
    return s;
}
/* a break path sets k to zero; the next loop divides */
int brk_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 100 && n >= 1 && n < 100
    int k = 3, s = 0, i, j;
    for (i = 0; i < n; i++) { if (a[i] == 0) { k = 0; break; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
int brk_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 100 && n >= 1 && n < 100
    int k = 3, s = 0, i, j;
    for (i = 0; i < n; i++) { if (a[i] == 0) { k = 4; break; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* goto out of the loop to an earlier loop (backward forward-arrival) */
int gb_bad(int n, int c)
{
#pragma cereal requires n >= 1 && n < 100
    int k = 0, s = 0, i = 0, j = 0;
A:  s += 1;
    for (j = 0; j < n; j++) s += 10 / (k + 1 - c);
    k = 1;
    for (i = 0; i < n; i++) { if (i == 3) goto A; }
    return s;
}
/* loop entered with k = 1 first time, 0 later through an outer loop */
int ol_bad(int n)
{
#pragma cereal requires n >= 2 && n < 100
    int k = 1, s = 0, i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / k;
        k = k - 1;
    }
    return s;
}
/* a callee changes a field array reached through a pointer parameter the loop passes */
int cl_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 2 && n >= 1 && n < 100
    int s = 0, i, v = 7;
    a[1] = 5;
    for (i = 0; i < n; i++) { s += 10 / a[1]; v = ext2(); }
    return s;
}
/* local array */
int la_bad(int n)
{
#pragma cereal requires n >= 1 && n < 100
    int b[4], s = 0, i;
    b[2] = 5;
    for (i = 0; i < n; i++) { s += 10 / b[2]; b[i % 4] = 0; }
    return s;
}
/* store index the loop varies: a[i] = 0 with a[0] = 5 before */
int ai_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 100 && n >= 1 && n < 100
    int s = 0, i;
    a[1] = 5;
    for (i = 0; i < n; i++) { s += 10 / a[1]; a[i] = 0; }
    return s;
}
/* two arrival, one from a loop with exit before the loop: k fixed 5 on one path, loop zeroes it */
int cmp_bad(int *a, int n, int c)
{
#pragma cereal requires $len(a) >= 100 && n >= 1 && n < 100
    int k = 5, s = 0, i, j;
    if (c) { for (i = 0; i < n; i++) k = 0; }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
int cmp2_bad(int n, int c)
{
#pragma cereal requires n >= 1 && n < 100
    int k = 5, s = 0, i, j;
    if (c) { for (i = 0; i < n; i++) { k = 0; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
int cmp3_ok(int n, int c)
{
#pragma cereal requires n >= 1 && n < 100
    int k = 5, s = 0, i, j;
    if (c) { for (i = 0; i < n; i++) { k = 6; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* ---- pointer cells: an invariant naming the cell, a stored cell read in the loop ---- */
/* inv reads s->p (remade at head), loop stores s->p = q (non-fresh) then reads it */
int e1_ok(struct P *s, int *q, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(q) >= 4
    int r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 0
        s->p = q;
        r += s->p[3];
    }
    return r;
}
/* bad: s->p stored with q, q length unknown; reads index 3 */
int e4_bad(struct P *s, int *q, long n)
{
#pragma cereal requires n >= 0 && n < 100
    int r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 0
        s->p = q;
        r += s->p[3];
    }
    return r;
}
/* ---- an alias of the old object survives a store to the cell ---- */
int b1_ok(struct P *s, int *q, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s->p) >= 100
    int *b = s->p;
    int r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s->p = q;
        r += b[i];
    }
    return r;
}
int b2_ok(struct P *s, int *q, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s->p) >= 100
    int *b = s->p;
    int r = 0;
    s->p = q;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        r += b[i];
    }
    return r;
}
/* ---- a goto into a loop body: two entries, refused ---- */
int nest_goto_in(int n)
{
#pragma cereal requires n >= 1 && n < 100
    int s = 1, i = 0;
    goto mid;
    while (i < n) {
        s = 1;
    mid:
        s += i;
        i++;
    }
    return s;
}
/* ---- a loop inside a statement expression or a ?: ---- */
int se01_ok(int a, int n)
{
#pragma cereal requires n >= 1 && n < 50 && a > 0 && a < 100
    int x = a + ({ int s = 1; for (int i = 0; i < n; i++) s += i; s; });
    return 100 / a + x;
}
int se03_ok(int a, int n)
{
#pragma cereal requires n >= 1 && n < 50 && a > 0 && a < 100
    int t = a * 2;
    int x = t + ({ int s = 1; int i = 0; while (i < n) { s += t; i++; } s; });
    return 100 / (x - 0 + 1) + 100 / t;
}
int se04_bad(int a, int n)
{
#pragma cereal requires n >= 1 && n < 50 && a > 0 && a < 100
    int t = a - 1;
    int x = ({ int s = 0; for (int i = 0; i < n; i++) s += 1; s; }) + t;
    return 100 / t;
}
int se09_ok(struct P *q, int n)
{
#pragma cereal requires n >= 1 && n < 50 && $len(q->p) >= 4
    int x = q->p[3] + ({ int s = 0; for (int i = 0; i < n; i++) s += q->p[i & 3]; s; });
    return x;
}
int se10_bad(struct P *q, int *z, int n)
{
#pragma cereal requires n >= 1 && n < 50 && $len(q->p) >= 4
    int x = q->p[3] + ({ int s = 0; for (int i = 0; i < n; i++) { q->p = z; s += q->p[3]; } s; });
    return x;
}
int se11_ok(int a, int b)
{
#pragma cereal requires a > 0 && a < 100 && b >= 0 && b < 100
    int x = a + (b > 5 ? ({ int s = 1; for (int i = 0; i < b; i++) s += a; s; }) : 3);
    return 100 / a + x;
}
int se12_bad(int a, int b)
{
#pragma cereal requires a >= 0 && a < 100 && b >= 0 && b < 100
    int x = (b > 5 ? ({ int s = 0; for (int i = 0; i < b; i++) s += a; s; }) : 0);
    return 100 / x;
}
int se17_bad(int a, int n)
{
#pragma cereal requires n >= 1 && n < 50 && a > 0 && a < 100
    int c = a;
    int x = (c = c - a) + ({ int s = 0; for (int i = 0; i < n; i++) s++; s; });
    return 100 / c;
}
int sf06_bad(int a, int n)
{
#pragma cereal requires n >= 1 && n < 50 && a > 0 && a < 100
    int c = a;
    int x = c + ({ int s = 0; for (int i = 0; i < n; i++) { c = exti(i); s++; } s; });
    return 100 / c;
}
int sf13_ok(int a, int n)
{
#pragma cereal requires n >= 1 && n < 50 && a > 0 && a < 100
    int t = a + 1;
    int r = t + (a > 5 ? t : 0) + ({ int s = t; for (int k = 0; k < n; k++) { s += (k > 2 ? t : 1); } s; });
    return 100 / t + (r > 0);
}
/* ---- a call in an inner loop forgets what it may change ---- */
int call_inner_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 100
    int s = 0, i, j;
    a[0] = 5;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) { s += 10 / a[0]; ext(a); }
    return s;
}
