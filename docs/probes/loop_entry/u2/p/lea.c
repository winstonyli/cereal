/* The reviewers' corpus for docs/PROVE_LOOP_ENTRY_PLAN.md, a1-a7: goto loops, nested and sibling loops, calls and field arrays, pointer
 * cells and length slots, store forms in loops, switch and statement expressions.  _ok: every goal is proved, or a known gap; _bad: some
 * goal stays not proved.  No _bad function is fully proved, and the output has no refusal of the back-edge check ("a loop changes a cell
 * the loop scan missed").  Known gaps among the _ok functions (not proved, never wrongly proved), by cause:
 *   a region's hypotheses (its invariants) do not travel with its states to an inner or a later loop head: ne5_ok, sb4_ok, sb5_ok;
 *   a store frees a whole memory, not one element: pe4_ok, st15_ok, w4_ok (another element of the same array), al1_ok (another field
 *   of an object reached through a pointer cell, whose fields share one memory; a parameter's own fields do not);
 *   a loop counter with no invariant has no range: al3_ok (bounds write p[i]);
 *   a switch refuses: sw2_ok. */
/* rev_s/a1.c: goto loops, multiple arrivals, conflicting facts. _ok = all goals provable; _bad = some goal must stay not proved. */
void ext(int *q);

/* goto-shaped loop, guard before it */
int gt1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i = 0;
    if (k == 0) return 0;
top:
    if (i >= n) return s;
    s += 10 / k;
    i++;
    goto top;
}
/* the guard holds on one of two paths only */
int gt2_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i = 0;
    if (c) { if (k == 0) return 0; }
top:
    if (i >= n) return s;
    s += 10 / k;
    i++;
    goto top;
}
/* two forward arrivals at one label, different values of s, neither zero */
int gt3_ok(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int s, i = 0, t = 0;
    if (c) { s = 1; goto top; }
    s = 2;
top:
    while (i < n) { t += 10 / s; i++; }
    return t;
}
/* the same, one arrival has s zero */
int gt3_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int s, i = 0, t = 0;
    if (c) { s = 0; goto top; }
    s = 2;
top:
    while (i < n) { t += 10 / s; i++; }
    return t;
}
/* conflicting facts: k > 0 on one arrival, k < 0 on the other: k != 0 */
int gt4_ok(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0;
    if (c) { if (k <= 0) return 0; goto top; }
    if (k >= 0) return 0;
top:
    while (i < n) { t += 10 / k; i++; }
    return t;
}
/* k > 0 or k <= 0 */
int gt4_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0;
    if (c) { if (k <= 0) return 0; goto top; }
    if (k > 0) return 0;
top:
    while (i < n) { t += 10 / k; i++; }
    return t;
}
/* three arrivals via goto, a value pair (s, k) where only the first two are guarded */
int gt5_bad(int k, int n, int c, int d)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0;
    if (c == 1) { if (k == 0) return 0; goto top; }
    if (c == 2) { if (k == 0) return 0; goto top; }
    if (d) return 0;
top:
    while (i < n) { t += 10 / k; i++; }
    return t;
}
int gt5_ok(int k, int n, int c, int d)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0;
    if (c == 1) { if (k == 0) return 0; goto top; }
    if (c == 2) { if (k == 0) return 0; goto top; }
    if (k == 0) return 0;
top:
    while (i < n) { t += 10 / k; i++; }
    return t;
}
/* a goto into the loop from before it: refused or still sound */
int gt6_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0;
    if (k == 0) goto mid;
    if (k == 0) return 0;
    while (i < n) {
        t += 10 / k;
mid:
        i++;
    }
    return t;
}
/* a goto jumping back out of the loop to before it: the guard is re-run */
int gt7_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0;
again:
    if (k == 0) return 0;
    while (i < n) {
        t += 10 / k;
        i++;
        if (i == 50) { k = k + 1; goto again; }
    }
    return t;
}
/* the same but the goto skips the guard */
int gt7_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100 && k > -1000 && k < 1000
    int i = 0, t = 0;
    if (k == 0) return 0;
again:
    while (i < n) {
        t += 10 / k;
        i++;
        if (i == 50) { k = 0; goto again; }
    }
    return t;
}
/* two loops joined by a goto, second reachable from the first and from straight code */
int gt8_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0, j = 0;
    if (c) {
        while (i < n) { i++; }
        goto second;
    }
    if (k == 0) return 0;
second:
    while (j < n) { t += 10 / k; j++; }
    return t;
}
int gt8_ok(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 100
    int i = 0, t = 0, j = 0;
    if (k == 0) return 0;
    if (c) {
        while (i < n) { i++; }
        goto second;
    }
    t = 1;
second:
    while (j < n) { t += 10 / k; j++; }
    return t;
}
/* entry block is the loop head */
int en1_bad(int k)
{
    int s = 0;
    while (k > -3) { s += 10 / k; k--; }
    return s;
}
int en2_ok(int k)
{
#pragma cereal requires k > 0 && k < 100
    int s = 0;
    while (k > 0) { s += 10 / k; k--; }
    return s;
}
/* do-while with the guard before */
int dw1_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 100
    int s = 0, i = 0;
    if (k == 0) return 0;
    do { s += 10 / k; i++; } while (i < n);
    return s;
}
int dw1_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 100
    int s = 0, i = 0;
    if (k == 0) return 0;
    do { s += 10 / k; k--; i++; } while (i < n);
    return s;
}
/* break / continue */
int bc1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        if (i == 3) continue;
        if (i == 7) break;
        s += 10 / k;
    }
    return s;
}
int bc1_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        if (i == 3) { k = 0; continue; }
        if (i == 7) break;
        s += 10 / k;
    }
    return s;
}
/* store after a continue-able point still reaches the head */
int bc2_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        if (i == 3) continue;
        s += 10 / k;
        k = 0;
    }
    return s;
}
/* early return inside the loop, then more code after */
int er1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        if (s > 1000) return s;
        s += 10 / k;
    }
    return 10 / k + s;
}
int er1_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 100
    int s = 0, i;
    for (i = 0; i < n; i++) {
        if (s > 1000) return s;
        s += 1;
    }
    return 10 / k + s;
}
/* rev_s/a2.c: nested and sibling loops */
/* only the outer loop stores s */
int ne1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 50
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / k;
    }
    return s;
}
/* the outer loop decrements k after the inner loop: the inner loop divides by zero on a later outer iteration */
int ne2_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 50 && k > 0 && k < 1000
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / k;
        k = k - 1;
    }
    return s;
}
/* guard before the outer loop, outer stores k = 0 after the inner loop */
int ne3_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 50
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / k;
        k = 0;
    }
    return s;
}
/* c = 1 before; outer sets it to 0 after the inner loop */
int ne4_bad(int n)
{
#pragma cereal requires n >= 0 && n < 50
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / c;
        c = 0;
    }
    return s;
}
/* c is set to 2 before the inner loop every outer iteration */
int ne4_ok(int n)
{
#pragma cereal requires n >= 0 && n < 50
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
        c = 2;
        for (j = 0; j < n; j++) s += 10 / c;
    }
    return s;
}
/* the outer invariant carries it */
int ne5_ok(int n)
{
#pragma cereal requires n >= 0 && n < 50
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        for (j = 0; j < n; j++) s += 10 / c;
        c = 3;
    }
    return s;
}
/* the inner loop stores it: second entry */
int ne6_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 50 && k > 0 && k < 1000
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
        s += 10 / k;
        for (j = 0; j < n; j++) k = k - 1;
    }
    return s;
}
/* the inner loop stores it, the use is after the inner loop in the same outer iteration */
int ne7_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 50
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) k = 0;
        s += 10 / k;
    }
    return s;
}
/* three deep: stored by the middle loop only, used in the innermost */
int ne8_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            for (l = 0; l < n; l++) s += 10 / k;
            k = k - 1;
        }
    }
    return s;
}
int ne8_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            for (l = 0; l < n; l++) s += 10 / k;
        }
    }
    return s;
}
/* stored by the outermost loop only; the arrival at the third level */
int ne9_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            for (l = 0; l < n; l++) s += 10 / k;
        }
        k = k - 1;
    }
    return s;
}
/* two inner siblings in one outer iteration; the first stores k, second uses it */
int ne10_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j, l;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) k = 0;
        for (l = 0; l < n; l++) s += 10 / k;
    }
    return s;
}
int ne10_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j, l;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 1;
        for (l = 0; l < n; l++) s += 10 / k;
    }
    return s;
}
/* sibling loops, a store in the first that reaches the exit only: break path */
int sb1_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) { if (i == 5) { k = 0; break; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* first sibling is entered conditionally; second after the join */
int sb2_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (k == 0) return 0;
    if (c) { for (i = 0; i < n; i++) k = k - 1; }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
int sb2_ok(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (k == 0) return 0;
    if (c) { for (i = 0; i < n; i++) s += 1; }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* if/else with loops in each arm, then a common loop: arrivals from two regions */
int sb3_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j, l;
    if (k == 0) return 0;
    if (c) { for (i = 0; i < n; i++) s += 1; }
    else   { for (j = 0; j < n; j++) k = 0; }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
int sb3_ok(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j, l;
    if (k == 0) return 0;
    if (c) { for (i = 0; i < n; i++) s += 1; }
    else   { for (j = 0; j < n; j++) s += 2; }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* invariant of the first loop relates its store to a later use */
int sb4_ok(int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, c = 0, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c == 0 && i >= 0
        c = 0;
    }
    for (j = 0; j < n; j++) s += 10 / (c + 1);
    return s;
}
/* the carried invariant must not be taken for the loop's exit when the loop sets c to 1 */
int sb4_bad(int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, c = 0, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c == 0 && i >= 0
        c = 1;
    }
    for (j = 0; j < n; j++) s += 10 / c;
    return s;
}
/* i and n after the first loop: invariant i == exit value */
int sb5_ok(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s += 1;
    }
    for (j = 0; j < n; j++) s += 10 / (n - i + 1);
    return s;
}
int sb5_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s += 1;
    }
    for (j = 0; j < n; j++) s += 10 / (n - i);
    return s;
}
/* rev_s/a3.c: calls, field arrays, aliasing classes, locals */
void ext1(int v);
int  pure(int v);
struct T { int x; int y; };
struct U { struct T *a; struct T *b; int n; };

/* call in the outer loop after the inner loop */
int ca1_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) s += 10 / a[0];
        ext(a);
    }
    return s;
}
/* call only in the inner loop; the read is in the outer body */
int ca2_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) {
        s += 10 / a[0];
        for (j = 0; j < n; j++) ext(a);
    }
    return s;
}
/* call before the loop, then a store, then the loop reads */
int ca3_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    ext(a);
    a[0] = 5;
    for (i = 0; i < n; i++) s += 10 / a[0];
    return s;
}
/* store, then the call, then the loop reads */
int ca3_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    ext(a);
    for (i = 0; i < n; i++) s += 10 / a[0];
    return s;
}
/* call in a sibling loop that is entered only conditionally */
int ca4_bad(int *a, int n, int c)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i, j;
    a[0] = 5;
    if (c) { for (i = 0; i < n; i++) ext(a); }
    for (j = 0; j < n; j++) s += 10 / a[0];
    return s;
}
/* a call whose result only is used, an effect-free call: still a call */
int ca5_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) { s += 10 / a[0]; s += pure(i); }
    return s;
}
/* call in the loop condition */
int ca6_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i = 0;
    a[0] = 5;
    while (i < n && pure(i) >= 0) { s += 10 / a[0]; i++; }
    return s;
}
/* call in the loop's for-increment */
int ca7_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i += 1 + (pure(i) & 0)) { s += 10 / a[0]; ext(a); }
    return s;
}
/* a call in a sibling loop that comes later: harmless */
int ca8_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 30
    int s = 0, i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) s += 10 / a[0];
    for (j = 0; j < n; j++) ext(a);
    return s;
}
/* loop stores through an unrelated array of the same class width */
int fa1_ok(int *a, int *b, int n)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) { b[0] = i; s += 10 / a[0]; }
    return s;
}
/* loop stores through another element of the same array */
int fa2_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 40 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) { a[i] = 0; s += 10 / a[0]; }
    return s;
}
/* loop stores, but only after the read on a path that cannot reach the next iteration */
int fa3_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 40 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) { s += 10 / a[0]; if (i == 3) { a[0] = 0; return s; } }
    return s;
}
/* store-then-break: the break leaves, the following code reads */
int fa4_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 40 && n >= 0 && n < 30
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) { if (i == 3) { a[0] = 0; break; } }
    return s + 10 / a[0];
}
/* two struct pointers loaded from a struct: may alias */
int al1_bad(struct U *u, int n)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    u->a->x = 5;
    for (i = 0; i < n; i++) { u->b->x = 0; s += 10 / u->a->x; }
    return s;
}
int al1_ok(struct U *u, int n)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    u->a->x = 5;
    for (i = 0; i < n; i++) { u->b->y = 0; s += 10 / u->a->x; }
    return s;
}
/* same, but the store is in a sibling loop earlier */
int al2_bad(struct U *u, int n)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1 && n >= 0 && n < 30
    int s = 0, i, j;
    u->a->x = 5;
    for (i = 0; i < n; i++) { u->b->x = 0; }
    for (j = 0; j < n; j++) { s += 10 / u->a->x; }
    return s;
}
/* a store through an element of an array of structs, loop index i, read element 0 */
int al3_bad(struct T *p, int n)
{
#pragma cereal requires $len(p) >= 40 && n >= 0 && n < 30
    int s = 0, i;
    p[0].x = 5;
    for (i = 0; i < n; i++) { p[i].x = 0; s += 10 / p[0].x; }
    return s;
}
int al3_ok(struct T *p, int n)
{
#pragma cereal requires $len(p) >= 40 && n >= 0 && n < 30
    int s = 0, i;
    p[0].x = 5;
    for (i = 0; i < n; i++) { p[i].y = 0; s += 10 / p[0].x; }
    return s;
}
/* distinct pointer params are distinct allocations (assumed): a store through q does not change p */
int al4_ok(struct T *p, struct T *q, int n)
{
#pragma cereal requires $len(p) >= 1 && $len(q) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    p->x = 5;
    for (i = 0; i < n; i++) { q->x = 0; s += 10 / p->x; }
    return s;
}
/* a store through a pointer sibling loads a different object */
int al5_bad(struct U *u, int n)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1 && n >= 0 && n < 30
    int s = 0, i, j;
    u->a->x = 5;
    for (i = 0; i < n; i++) { s += 1; }
    u->b->x = 0;
    for (j = 0; j < n; j++) { s += 10 / u->a->x; }
    return s;
}
/* local whose address escapes */
int lo1_bad(int n)
{
#pragma cereal requires n >= 0 && n < 30
    int s = 0, i, x = 5;
    for (i = 0; i < n; i++) { s += 10 / x; ext(&x); }
    return s;
}
int lo2_bad(int n)
{
#pragma cereal requires n >= 0 && n < 30
    int s = 0, i, x = 5;
    ext(&x);
    for (i = 0; i < n; i++) { s += 10 / x; }
    return s;
}
int lo3_bad(int n)
{
#pragma cereal requires n >= 0 && n < 30
    int s = 0, i, j, x = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < n; j++) s += 10 / x; ext(&x); }
    return s;
}
/* a local array */
int lo4_bad(int n)
{
#pragma cereal requires n >= 0 && n < 8
    int s = 0, i, b[8];
    b[0] = 5;
    for (i = 0; i < n; i++) { b[i] = 0; s += 10 / b[0]; }
    return s;
}
int lo4_ok(int n)
{
#pragma cereal requires n >= 0 && n < 8
    int s = 0, i, b[8];
    b[0] = 5;
    for (i = 0; i < n; i++) { s += 10 / b[0]; }
    return s;
}
int lo5_bad(int n)
{
#pragma cereal requires n >= 0 && n < 8
    int s = 0, i, j, b[8];
    b[0] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < n; j++) s += 10 / b[0]; b[i] = 0; }
    return s;
}
/* rev_s/a4.c: pointer cells, entries, length slots, fresh stores */
struct S { char *buf; long n; int *ip; struct S *nx; };
char *mk(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
int *imk(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
long h(long i);

/* fresh store before the loop, read in it, nothing stores it */
int pc1_ok(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->buf = mk(8);
    for (i = 0; i < n; i++) r += s->buf[7];
    return r;
}
/* the loop re-makes it shorter, read after */
int pc2_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->buf = mk(8);
    for (i = 0; i < n; i++) s->buf = mk(2);
    return r + s->buf[7];
}
/* read first, then re-make: the second iteration reads the short one */
int pc3_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->buf = mk(8);
    for (i = 0; i < n; i++) { r += s->buf[7]; s->buf = mk(2); }
    return r;
}
/* re-made in the first loop, read in the second */
int pc4_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i, j;
    s->buf = mk(8);
    for (i = 0; i < n; i++) s->buf = mk(2);
    for (j = 0; j < n; j++) r += s->buf[7];
    return r;
}
/* outer re-makes after the inner loop that reads */
int pc5_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1
    int r = 0; long i, j;
    s->buf = mk(8);
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) r += s->buf[7];
        s->buf = mk(2);
    }
    return r;
}
int pc6_ok(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1
    int r = 0; long i, j;
    for (i = 0; i < n; i++) {
        s->buf = mk(8);
        for (j = 0; j < n; j++) r += s->buf[7];
    }
    return r;
}
/* inner re-makes, then outer reads the other length */
int pc7_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1
    int r = 0; long i, j;
    s->buf = mk(8);
    for (i = 0; i < n; i++) {
        r += s->buf[7];
        for (j = 0; j < n; j++) s->buf = mk(2);
    }
    return r;
}
/* the re-make is in a loop that the first arrival does not enter: sibling after the guard */
int pc8_bad(struct S *s, long n, int c)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1
    int r = 0; long i, j;
    s->buf = mk(8);
    if (c) { for (i = 0; i < n; i++) s->buf = mk(2); }
    for (j = 0; j < n; j++) r += s->buf[7];
    return r;
}
/* plain (non-fresh) store to the cell inside the loop: the pointee changes */
int pc9_bad(struct S *s, char *o, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(o) >= 1
    int r = 0; long i;
    s->buf = mk(8);
    for (i = 0; i < n; i++) { r += s->buf[7]; s->buf = o; }
    return r;
}
/* the integer pointer cell variant */
int pi1_ok(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->ip = imk(4);
    for (i = 0; i < n; i++) r += s->ip[3];
    return r;
}
int pi2_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->ip = imk(4);
    for (i = 0; i < n; i++) { r += s->ip[3]; s->ip = imk(1); }
    return r;
}
/* a field array of the pointee: written before, read in the loop; the loop remakes the pointer */
int pi3_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->ip = imk(4);
    s->ip[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->ip[0]; s->ip = imk(4); }
    return r;
}
int pi3_ok(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 1000 && $len(s) >= 1
    int r = 0; long i;
    s->ip = imk(4);
    s->ip[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->ip[0]; }
    return r;
}
/* a call result stored in the pointer field of an element, a chain */
int pn1_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->nx) >= 1
    int r = 0; long i;
    s->nx->buf = mk(8);
    for (i = 0; i < n; i++) { r += s->nx->buf[7]; s->nx->buf = mk(2); }
    return r;
}
/* pointer entries */
int pe1_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 3 && n >= 0 && n < 100
    int r = 0; long i;
    int *q = a + 1;
    a[1] = 5;
    for (i = 0; i < n; i++) r += 10 / q[0];
    return r;
}
int pe2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 3 && n >= 0 && n < 100
    int r = 0; long i;
    int *q = a + 1;
    a[1] = 5;
    a[0] = 0;
    for (i = 0; i < n; i++) { r += 10 / q[0]; q--; }
    return r;
}
int pe3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i, j;
    int *q = a + 1;
    a[1] = 5;
    a[2] = 0;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) r += 10 / q[0];
        q++;
    }
    return r;
}
/* store through the entry in the loop, read through the base */
int pe4_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 3 && n >= 0 && n < 100
    int r = 0; long i;
    int *q = a;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; q[0] = 0; }
    return r;
}
int pe4_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 3 && n >= 0 && n < 100
    int r = 0; long i;
    int *q = a;
    a[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[0]; q[1] = 0; }
    return r;
}
/* the entry moved in an earlier sibling loop */
int pe5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i, j;
    int *q = a;
    a[0] = 5;
    for (i = 0; i < n; i++) q++;
    for (j = 0; j < n; j++) r += 10 / q[0];
    return r;
}
int pe5_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i, j;
    int *q = a;
    a[0] = 5;
    for (i = 0; i < n; i++) r += 1;
    for (j = 0; j < n; j++) r += 10 / q[0];
    return r;
}
/* the entry set in one arm of an if before the loop: two arrivals */
int pe6_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    int *q;
    a[0] = 5; a[1] = 0;
    if (c) q = a; else q = a + 1;
    for (i = 0; i < n; i++) r += 10 / q[0];
    return r;
}
int pe6_ok(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    int *q;
    a[0] = 5; a[1] = 6;
    if (c) q = a; else q = a + 1;
    for (i = 0; i < n; i++) r += 10 / q[0];
    return r;
}
/* the offset set on one arm, then loop, with the other arm's offset moved in the loop */
int pe7_bad(int *a, long n, int c)
{
#pragma cereal requires $len(a) >= 200 && n >= 0 && n < 100
    int r = 0; long i;
    int *q = a;
    if (c) q++;
    a[0] = 5; a[1] = 0;
    for (i = 0; i < n; i++) { r += 10 / q[0]; }
    return r;
}
/* rev_s/a5.c: store forms inside loops (compound, comma, ?:, &&, condition, increment), widths */
int st1_bad(int k, int n)   /* k-- in body */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; k--; }
    return s;
}
int st2_bad(int k, int n)   /* --k */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; --k; }
    return s;
}
int st3_bad(int k, int n)   /* k -= 1 */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; k -= 1; }
    return s;
}
int st4_bad(int k, int n)   /* k *= 0 */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; k *= 0; }
    return s;
}
int st5_bad(int k, int n, int c)   /* in a ?: arm */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; c ? (k = 0) : 0; }
    return s;
}
int st6_bad(int k, int n, int c)   /* in an && rhs */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; if (c && (k = 0)) s++; }
    return s;
}
int st7_bad(int k, int n)   /* comma */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; s += (k = 0, 1); }
    return s;
}
int st8_bad(int k, int n)   /* in the for increment */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i;
    for (i = 0; i < n; i++, k = 0) { s += 10 / k; }
    return s;
}
int st9_bad(int k, int n)   /* in the loop condition */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0;
    while (i++ < n && (k = 0) == 0 + 0 * pure(i)) { s += 10 / (k + 1 - (i > 1)); }
    return s;
}
int st10_bad(int k, int n)  /* in the loop condition, plain */
{
#pragma cereal requires n >= 0 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0, c = 5;
    while (i < n && (c = c - 1) >= 0) { s += 10 / c; i++; }
    return s;
}
int st11_bad(int *a, int n)  /* a[0]-- */
{
#pragma cereal requires $len(a) >= 2 && n >= 0 && n < 20 && a[0] > 0 && a[0] < 100
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / a[0]; a[0]--; }
    return s;
}
int st12_bad(int *a, int n)  /* *q++ style store through an entry */
{
#pragma cereal requires $len(a) >= 40 && n >= 0 && n < 20
    int s = 0, i; int *q = a;
    a[0] = 5; a[1] = 0;
    for (i = 0; i < n; i++) { s += 10 / a[1]; *q++ = 1; }
    return s;
}
int st13_bad(int *a, int n)  /* store through q = a + i set in loop */
{
#pragma cereal requires $len(a) >= 40 && n >= 1 && n < 20
    int s = 0, i; int *q;
    a[1] = 5;
    for (i = 0; i < n; i++) { q = a + i; s += 10 / a[1]; *q = 0; }
    return s;
}
int st14_bad(int *a, int n)  /* inner loop writes through the base, outer reads */
{
#pragma cereal requires $len(a) >= 40 && n >= 1 && n < 20
    int s = 0, i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { s += 10 / a[1]; for (j = 0; j < n; j++) a[1] = 0; }
    return s;
}
int st15_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 40 && n >= 1 && n < 20
    int s = 0, i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) { s += 10 / a[1]; for (j = 0; j < n; j++) a[2] = 0; }
    return s;
}
/* widths: a short and an int array in one function */
int w1_ok(int *a, short *b, int n)
{
#pragma cereal requires $len(a) >= 2 && $len(b) >= 2 && n >= 0 && n < 20
    int s = 0, i;
    a[0] = 5;
    for (i = 0; i < n; i++) { b[0] = 0; s += 10 / a[0]; }
    return s;
}
int w2_bad(short *b, int n)
{
#pragma cereal requires $len(b) >= 2 && n >= 0 && n < 20
    int s = 0, i;
    b[0] = 5;
    for (i = 0; i < n; i++) { s += 10 / b[0]; b[0] = 0; }
    return s;
}
int w3_bad(unsigned char *b, int n)
{
#pragma cereal requires $len(b) >= 2 && n >= 0 && n < 20
    int s = 0, i;
    b[0] = 5;
    for (i = 0; i < n; i++) { s += 10 / b[0]; b[0] = b[0] - 5; }
    return s;
}
int w4_ok(unsigned char *b, int n)
{
#pragma cereal requires $len(b) >= 2 && n >= 0 && n < 20
    int s = 0, i;
    b[0] = 5;
    for (i = 0; i < n; i++) { s += 10 / b[0]; b[1] = 0; }
    return s;
}
/* unsigned wraparound */
int uw1_bad(unsigned k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k == 2
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / k; k = k - 1; }
    return s;
}
/* loop-carried through an array-less accumulator: facts about s */
int ac1_bad(int n)
{
#pragma cereal requires n >= 2 && n < 20
    int s = 0, i;
    for (i = 0; i < n; i++) { s += 10 / (3 - i); }
    return s;
}
/* guard on i < 3 before the loop is not a fact inside after i is stored */
int ac2_bad(int n)
{
#pragma cereal requires n >= 2 && n < 20
    int s = 0, i = 0, c = 1;
    if (c == 0) return 0;
    for (i = 0; i < n; i++) { s += 10 / c; c = c - 1; }
    return s;
}
/* rev_s/a6.c: pointer cells across arrivals, entries over call results, lengths */
int pm1_bad(struct S *s, long n, int c)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->buf) >= 2
    int r = 0; long i;
    if (c) s->buf = mk(8);
    for (i = 0; i < n; i++) r += s->buf[7];
    return r;
}
int pm2_bad(struct S *s, long n, int c)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->buf) >= 2
    int r = 0; long i, j;
    for (i = 0; i < n; i++) r += s->buf[1];
    if (c) s->buf = mk(2);
    for (j = 0; j < n; j++) r += s->buf[7];
    return r;
}
int pm3_ok(struct S *s, long n, int c)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->buf) >= 2
    int r = 0; long i, j;
    for (i = 0; i < n; i++) r += s->buf[1];
    for (j = 0; j < n; j++) r += s->buf[1];
    return r;
}
/* entry over a call result: made once before; loop A moves the offset, loop B reads */
int pg1_bad(long n, long j)
{
#pragma cereal requires n >= 1 && n < 10 && j >= 0 && j < 4
    int *p = imk(8);
    int r = 0; long i, k;
    p += 1;
    for (i = 0; i < n; i++) { p += 1; }
    for (k = 0; k < n; k++) r += p[j];
    return r;
}
int pg1_ok(long n, long j)
{
#pragma cereal requires n >= 1 && n < 10 && j >= 0 && j < 4
    int *p = imk(8);
    int r = 0; long i, k;
    p += 1;
    for (i = 0; i < n; i++) { r += 1; }
    for (k = 0; k < n; k++) r += p[j];
    return r;
}
/* entry reassigned from the call in a loop, read after the loop */
int pg2_bad(long n, long j)
{
#pragma cereal requires n >= 1 && n < 10 && j >= 0 && j < 4
    int *p = imk(8);
    int r = 0; long i, k;
    for (i = 0; i < n; i++) { p = imk(1); }
    for (k = 0; k < n; k++) r += p[j];
    return r;
}
/* the entry read in the second loop, written in an outer loop after the inner */
int pg3_bad(long n, long j)
{
#pragma cereal requires n >= 1 && n < 10 && j >= 1 && j < 4
    int *p = imk(8);
    int r = 0; long i, k;
    for (i = 0; i < n; i++) {
        for (k = 0; k < n; k++) r += p[j];
        p = imk(1);
    }
    return r;
}
int pg3_ok(long n, long j)
{
#pragma cereal requires n >= 1 && n < 10 && j >= 1 && j < 4
    int *p = imk(8);
    int r = 0; long i, k;
    for (i = 0; i < n; i++) {
        for (k = 0; k < n; k++) r += p[j];
    }
    return r;
}
/* a cell pointee's integer array across arrivals: the pointer cell re-pointed in a sibling loop */
int pf1_bad(struct S *s, int *o, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->ip) >= 1 && $len(o) >= 1
    int r = 0; long i, j;
    s->ip[0] = 5;
    for (i = 0; i < n; i++) { s->ip = o; }
    o[0] = 0;
    for (j = 0; j < n; j++) r += 10 / s->ip[0];
    return r;
}
int pf1_ok(struct S *s, int *o, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->ip) >= 1 && $len(o) >= 1
    int r = 0; long i, j;
    s->ip[0] = 5;
    for (i = 0; i < n; i++) { r += 1; }
    for (j = 0; j < n; j++) r += 10 / s->ip[0];
    return r;
}
/* pointee array stored in the loop through the cell, read in a later loop via a second path to the same object */
int pf2_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->ip) >= 1
    int r = 0; long i, j;
    s->ip[0] = 5;
    for (i = 0; i < n; i++) { s->ip[0] = 0; }
    for (j = 0; j < n; j++) r += 10 / s->ip[0];
    return r;
}
int pf3_bad(struct S *s, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s) >= 1 && $len(s->ip) >= 1
    int r = 0; long i, j;
    s->ip[0] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < n; j++) r += 10 / s->ip[0]; s->ip[0] = 0; }
    return r;
}
/* rev_s/a7.c: switch in loops, statement expressions, odd loop shapes */
int sw1_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        switch (i) { case 1: k = 0; break; default: s += 10 / k; }
    }
    return s;
}
int sw2_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
        switch (i) { case 1: s += 1; break; default: s += 10 / k; }
    }
    return s;
}
/* statement expression with a loop inside, value used */
int se1_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0;
    if (k == 0) return 0;
    s = ({ int t = 0, j; for (j = 0; j < n; j++) { t += 10 / k; k = 0; } t; });
    return s;
}
int se1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0;
    if (k == 0) return 0;
    s = ({ int t = 0, j; for (j = 0; j < n; j++) { t += 10 / k; } t; });
    return s;
}
/* infinite loop with an exit in the middle */
int inf1_bad(int k)
{
#pragma cereal requires k > 0 && k < 100
    int s = 0;
    for (;;) { s += 10 / k; k--; if (s > 100) return s; }
}
int inf1_ok(int k)
{
#pragma cereal requires k > 0 && k < 100
    int s = 0;
    for (;;) { s += 10 / k; if (s > 100) return s; }
}
/* two loops, the second reachable from the first's break and from its normal exit with a different store */
int br1_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) { if (i == 4) { k = 0; break; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
int br1_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) { if (i == 4) { k = 7; break; } }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a continue that skips the store: the store must still count */
int br2_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) { if (i == 0) continue; k = 0; }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a store on a path that only breaks (not stored for the iteration): after the loop it matters */
int br3_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i;
    if (k == 0) return 0;
    for (i = 0; i < n; i++) { if (i == 2) { k = 0; break; } }
    return s + 10 / k;
}
/* head with side effects in the condition */
int hc1_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i = 0;
    if (k == 0) return 0;
    while ((k = k - 1) >= 0 && i < n) { s += 10 / (k + 1); i++; }
    return s + 10 / k;
}
/* do-while with the store in the condition */
int hc2_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0
    int s = 0, i = 0;
    do { s += 10 / k; i++; } while (i < n && (k = k - 1) >= 0);
    return s;
}
/* nested do-whiles */
int hc3_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0, j;
    do {
        j = 0;
        do { s += 10 / k; j++; } while (j < n);
        k = k - 1;
        i++;
    } while (i < n);
    return s;
}
int hc3_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0, j;
    do {
        j = 0;
        do { s += 10 / k; j++; } while (j < n);
        i++;
    } while (i < n);
    return s;
}
