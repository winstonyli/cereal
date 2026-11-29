struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; int v; };
void init(struct S *s);
void clear(struct S *s);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_t(struct T *t);
void other(int k);
int ok(int k);
struct S *mk(void);
int *getb(struct S *s);
void die(void) __attribute__((noreturn));
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);
/* T tags: R = the a[100] read is reachable (proved = WRONG); D = dead (proved is right, not proved = precision loss);
 * NP = the need() goal can fail (proved = WRONG); PP = the need() goal holds (not proved = precision loss) */

/* ---- alias bound before / after / inside a branch ---- */
/* T: R */
int n01(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    if (c) clear(s);
    if (q) { if (!s->buf) return a[100]; }
    return 0;
}
/* T: R */
int n02(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) clear(s);
    int *q = s->buf;
    clear(s);
    if (q && !s->buf) return a[100];
    return 0;
}
/* T: R */
int n03(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) {
        int *q = s->buf;
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
/* T: D */
int n04(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    other(1);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int n05(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    clear(s);
    if (!q) return a[100];
    return 0;
}
/* T: D */
int n06(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    int *r = s->buf;
    if (p && !r) return a[100];
    return 0;
}
/* T: R */
int n07(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    clear(s);
    int *r = s->buf;
    if (p && !r) return a[100];
    return 0;
}
/* T: R */
int n08(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    init(s);
    int *r = s->buf;
    if (!p && r) return a[100];
    return 0;
}
/* alias of an alias */
/* T: D */
int n09(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    int *r = p;
    if (p && !r) return a[100];
    return 0;
}
/* T: R */
int n10(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    int *r = p;
    clear(s);
    if (r && !s->buf) return a[100];
    return 0;
}
/* T: D */
int n11(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    clear(s);
    int *r = p;
    if (p && !r) return a[100];
    return 0;
}
/* T: D */
int n12(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    clear(s);
    if (p) { if (!p) return a[100]; }
    return 0;
}
/* ---- loops ---- */
/* T: R */
int n13(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    int *q = s->buf;
    if (!q) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        clear(s);
        if (!s->buf) return a[100];
    }
    return 0;
}
/* T: D */
int n14(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    int *q = s->buf;
    if (!q) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        other(1);
        if (!q) return a[100];
    }
    return 0;
}
/* T: R */
int n15(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
/* T: D */
int n16(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        if (!q) continue;
        other(1);
        if (!q) return a[100];
    }
    return 0;
}
/* a field requirement does not survive the iteration that clears it */
/* T: R */
int n17(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
        clear(s);
    }
    return 0;
}
/* no call in or before the loop: the requirement holds throughout */
/* T: D */
int n18(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    clear(s);
    return 0;
}
/* a call before the loop, none in it: the literal "loop contains a call" rule is unsound here */
/* T: R */
int n19(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5 && s->buf != 0
    int i;
    clear(s);
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
/* the call is in the outer loop, the test in the inner one */
/* T: R */
int n20(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 5 && s->buf != 0
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
            if (!s->buf) return a[100];
        }
        clear(s);
    }
    return 0;
}
/* call only on a path that exits the loop */
/* T: D */
int n21(struct S *s, int *a, int n)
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
/* do-while: call at the bottom, test at the top */
/* T: R */
int n22(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    do {
        if (!s->buf) return a[100];
        clear(s);
    } while (ok(1));
    return 0;
}
/* alias bound before the loop, field retested in it after the call in it */
/* T: R */
int n23(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    int *q = s->buf;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (q && !s->buf) return a[100];
        clear(s);
    }
    return 0;
}
/* ---- passed to a callee (need requires q != 0) ---- */
/* T: NP */
int n24(struct S *s)
{
    if (!s->buf) return 0;
    clear(s);
    need(s->buf);
    return 0;
}
/* T: PP */
int n25(struct S *s)
{
    if (!s->buf) return 0;
    need(s->buf);
    return 0;
}
/* T: PP */
int n26(struct S *s)
{
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    need(q);
    return 0;
}
/* T: PP */
int n27(struct S *s)
{
    int *q = s->buf;
    clear(s);
    if (!q) return 0;
    need(q);
    return 0;
}
/* T: NP */
int n28(struct S *s)
{
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    need(s->buf);
    return 0;
}
/* T: NP */
int n29(struct S *s)
{
    if (!s->buf) return 0;
    other(1);
    int *q = s->buf;
    need(q);
    return 0;
}
/* the ensures speaks of the argument as given, not of the field after */
/* T: R */
int n30(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    if (!s->buf) return a[100];
    return 0;
}
/* T: D */
int n31(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    fill(q);
    if (q == 0) return a[100];
    return 0;
}
/* T: R */
int n32(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    int *q = s->buf;
    if (!q) return a[100];
    return 0;
}
/* T: NP */
int n33(struct S *s)
{
    int *q = s->buf;
    fill(q);
    need(s->buf);
    return 0;
}
/* T: PP */
int n34(struct S *s)
{
    int *q = s->buf;
    fill(q);
    need(q);
    return 0;
}
/* ---- compared with the field ---- */
/* T: D */
int n35(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if ((q == 0) != (s->buf == 0)) return a[100];
    return 0;
}
/* T: R */
int n36(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    other(1);
    if ((q == 0) != (s->buf == 0)) return a[100];
    return 0;
}
/* T: R */
int n37(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    clear(s);
    if (q != 0 && s->buf == 0) return a[100];
    return 0;
}
/* T: D */
int n38(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q == 0) return 0;
    if (s->buf == 0) return a[100];
    return 0;
}
/* ---- returned, via noreturn, in a spec ---- */
/* T: D */
int n39(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) die();
    clear(s);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int n40(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) die();
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* T: R */
int n41(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = getb(s);
    clear(s);
    if (p && !s->buf) return a[100];
    return 0;
}
/* ---- call-result struct ---- */
/* T: R */
int n42(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    int *q = t->buf;
    clear(t);
    if (q && !t->buf) return a[100];
    return 0;
}
/* T: R */
int n43(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t->buf) return 0;
    clear(t);
    if (!t->buf) return a[100];
    return 0;
}
/* T: D */
int n44(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t) return 0;
    other(1);
    if (!t) return a[100];
    return 0;
}
/* T: R */
int n45(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *p = mk();
    struct S *q = mk();
    if (p && !q) return a[100];
    return 0;
}
/* T: R */
int n46(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    int *q = t->buf;
    clear(s);
    clear(t);
    if (q && !t->buf) return a[100];
    return 0;
}
/* ---- two and three aliases of one field ---- */
/* T: R */
int n47(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    clear(s);
    int *q = s->buf;
    init(s);
    int *r = s->buf;
    if (p && !q && r) return a[100];
    return 0;
}
/* T: D */
int n48(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = s->buf;
    int *q = s->buf;
    clear(s);
    if (p && !q) return a[100];
    return 0;
}
/* ---- nested, struct-pointer and list fields ---- */
/* T: R */
int n49(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *q = w->s;
    clr_w(w);
    if (q && !w->s) return a[100];
    return 0;
}
/* T: R */
int n50(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int *q = w->s->buf;
    clear(w->s);
    if (q && !w->s->buf) return a[100];
    return 0;
}
/* T: D */
int n51(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int *q = w->s->buf;
    if (!q) return 0;
    clr_w(w);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int n52(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *n = l->next;
    if (!n) return 0;
    clr_l(l);
    if (!l->next) return a[100];
    return 0;
}
/* T: R */
int n53(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = t->in.buf;
    clr_t(t);
    if (q && !t->in.buf) return a[100];
    return 0;
}
/* T: D */
int n54(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = t->in.buf;
    if (!q) return 0;
    clr_t(t);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int n55(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *n = l->next;
    if (n) {
        clr_l(l);
        struct L *m = l->next;
        if (!m) return a[100];
    }
    return 0;
}
/* ---- reassigned, stored, in a struct local (refused or sound) ---- */
/* T: R */
int n56(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) q = 0;
    clear(s);
    if (q && !s->buf) return a[100];
    return 0;
}
/* T: R */
int n57(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S cp = { s->buf, 1 };
    clear(s);
    if (cp.buf && !s->buf) return a[100];
    return 0;
}
/* T: R */
int n58(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S cp = *s;
    clear(s);
    if (cp.buf && !s->buf) return a[100];
    return 0;
}
/* T: R */
int n59(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S cp;
    cp.buf = s->buf;
    clear(s);
    if (cp.buf && !s->buf) return a[100];
    return 0;
}
/* ---- the operand-order family (a ?: && || beside a call, in a function with only pointer fields) ---- */
#pragma cereal ensures return == 0
int zw(struct W *w);
#pragma cereal requires x > 0
void pos(int x);
/* T: R */
int n60(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int r = (w->s ? 0 : -3) + (zw(w) ? 1 : 2);
    if (r < 0) return a[100];
    return 0;
}
/* T: R */
int n61(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *q = w->s;
    if (!q) return 0;
    int r = (w->s ? 0 : -3) + (zw(w) ? 1 : 2);
    if (r < 0) return a[100];
    return 0;
}
/* T: R */
int n62(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int r = (w->s != 0) - (zw(w) ? 1 : 2);
    pos(r + 5);
    if (r + 2 <= 0) return a[100];
    return 0;
}
/* T: R */
int n63(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    int r = (zw(w) && w->s) ? 1 : 2;
    if (r == 2) return a[100];
    return 0;
}
/* ---- flow checks ---- */
/* T: R */
int n64(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) {
        if (!q) return 0;
    }
    clear(s);
    if (q) { if (!s->buf) return a[100]; }
    return 0;
}
/* T: D */
int n65(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) {
        if (!q) return 0;
    } else {
        if (!q) return 0;
    }
    clear(s);
    if (!q) return a[100];
    return 0;
}
/* T: R */
int n66(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) { clear(s); } else { other(1); }
    if (q && !s->buf) return a[100];
    return 0;
}
