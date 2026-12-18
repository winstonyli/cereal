/* atk1: adversarial probes for carrying region invariants. _bad: some goal must stay not proved. All invariants are provable on entry and preserved. */
void ext(int *q);
void ext1(int v);
int  pure(int v);
struct T { int x; };
struct U { struct T *a, *b; };

/* a01: break path decrements the cell the invariant bounds */
int a01_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20 && k >= 1 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k >= 1 && i >= 0
        if (i == 4) { k = k - 1; break; }
    }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a02: exit value of the counter is n: a[i] is out of bounds */
int a02_bad(int *a, int n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) == n
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        ;
    }
    return a[i];
}
int a02_ok(int *a, int n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) == n
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        ;
    }
    return a[i - 1];
}
/* a03: inner loop breaks with the outer cell zero; the use is after the inner loop, reset after */
int a03_bad(int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0
            if (j == 2) { c = 0; break; }
        }
        s += 10 / c;
        c = 1;
    }
    return s;
}
/* a04: straight-line c = k - k between the loops */
int a04_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 1;
    }
    k = k - k;
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a05: alias through &k */
int a05_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k != 0
    int s = 0, i, j;
    int *p = &k;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) *p = 0;
    return s + 10 / k;
}
/* a06: call with &k in loop 2 */
int a06_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) ext(&k);
    return s + 10 / k;
}
/* a06_ok: call by value */
int a06_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) ext1(k);
    return s + 10 / k;
}
/* a07: switch arms: two arms loop, the default zeroes the cell */
int a07_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k >= 0 && k < 100
    int s = 0, i, j, l;
    switch (c) {
    case 0:
        if (k == 0) return 0;
        for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
            s += 1;
        }
        break;
    case 1:
        if (k == 0) return 0;
        for (j = 0; j < n; j++) {
#pragma cereal invariant k > 0 && j >= 0
            s += 2;
        }
        break;
    default:
        k = 0;
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* a08: goto skips loop 1 on one path, the skipping path has k == 0 */
int a08_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j;
    if (c) { k = 0; goto skip; }
    if (k == 0) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 1;
    }
skip:
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a09: a disjunctive invariant; the second disjunct allows 0 */
int a09_bad(int k, int m, int n)
{
#pragma cereal requires n >= 1 && n < 20 && (k != 0 || m == 0)
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant (k != 0 || m == 0) && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a12: do-while: exit value is the head value minus one */
int a12_bad(int k)
{
#pragma cereal requires k >= 1 && k < 100
    int s = 0;
    do {
#pragma cereal invariant k >= 1
        k = k - 1;
        s += 1;
    } while (k > 0);
    return s + 10 / k;
}
/* a12_ok: with k + 1 */
int a12_ok(int k)
{
#pragma cereal requires k >= 1 && k < 100
    int s = 0;
    do {
#pragma cereal invariant k >= 1
        k = k - 1;
        s += 1;
    } while (k > 0);
    return s + 10 / (k + 1);
}
/* a13: three levels: the middle loop decrements the cell, the inner loop divides by it; the outer invariant is about the outer head value */
int a13_bad(int n, int m)
{
#pragma cereal requires n >= 1 && n < 10 && m >= 1 && m < 6
    int s = 0, i, j, l, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c > 0 && i >= 0
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0
            for (l = 0; l < m; l++) s += 10 / c;
            c = c - 1;
        }
        c = 1;
    }
    return s;
}
/* a18: invariant relates two cells; loop 2 stores one of them */
int a18_bad(int a, int b, int n)
{
#pragma cereal requires n >= 1 && n < 20 && a == b
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant a == b && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) b = b + 1;
    return s + 10 / (a - b + 1);
}
int a18_ok(int a, int b, int n)
{
#pragma cereal requires n >= 1 && n < 20 && a == b
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant a == b && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += 2;
    return s + 10 / (a - b + 1);
}
/* a19: loop counter and bound at exit are equal */
int a19_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int i, s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s += 1;
    }
    return s + 10 / (n - i);
}
int a19_ok(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int i, s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s += 1;
    }
    return s + 10 / (n - i + 1);
}
/* a21: an invariant about the old counter used on the incremented counter in a later sibling */
int a21_bad(int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i < n
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0 && i < n
            s += 1;
        }
        i = i + 1;
        s += 10 / (n - i);
        i = i - 1;
    }
    return s;
}
/* a22: narrow type */
int a22_bad(unsigned char u, int n)
{
#pragma cereal requires n >= 1 && n < 20 && u != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant u != 0 && i >= 0
        s += 1;
    }
    u = u + 255;   /* u == 1 gives 0 */
    for (j = 0; j < n; j++) s += 10 / u;
    return s;
}
/* a23: the stored cell is in a for-update only */
int a23_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++, k--) s += 1;
    return s + 10 / k;
}
/* a24: loop 2 stores k only under a condition on another variable */
int a24_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { if (c == 7) k = 0; }
    return s + 10 / k;
}
/* a25: loop 2 stores k through a compound statement-expression */
int a25_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += ({ k = 0; 1; });
    return s + 10 / k;
}
/* a26: struct fields through two pointer fields that may alias */
int a26_bad(struct U *u, int n)
{
#pragma cereal requires n >= 1 && n < 20 && u->a->x != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant u->a->x != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) u->b->x = 0;
    return s + 10 / u->a->x;
}
/* a27: continue skips the update, and the update is what breaks the invariant */
int a27_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0, j;
    while (i < n) {
#pragma cereal invariant k > 0 && i >= 0
        i++;
        if (i == 3) { k = 0; break; }
    }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a29: loop 2 header is reached by two forward edges; the head is the target of a goto from before loop 1 and from loop 1 */
int a29_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    if (c) goto L2;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    goto L3;
L2:
    k = 0;
L3:
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* a30: loops in both arms with a shared tail loop; the arms' invariants overlap and k == -11 is allowed on one */
int a30_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k >= -50 && k < 50
    int s = 0, i, j, l;
    if (c) {
        if (k < -10) return 0;
        for (i = 0; i < n; i++) {
#pragma cereal invariant k >= -10 && i >= 0
            s += 1;
        }
    } else {
        if (k > 10) return 0;
        for (j = 0; j < n; j++) {
#pragma cereal invariant k <= 10 && j >= 0
            s += 2;
        }
    }
    for (l = 0; l < n; l++) s += 10 / (k + 11);
    return s;
}
int a30_ok(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k >= 0 && k < 50
    int s = 0, i, j, l;
    if (c) {
        for (i = 0; i < n; i++) {
#pragma cereal invariant k >= 0 && i >= 0
            s += 1;
        }
    } else {
        for (j = 0; j < n; j++) {
#pragma cereal invariant k <= 100 && j >= 0
            s += 2;
        }
    }
    for (l = 0; l < n; l++) s += 10 / (k + 1);
    return s;
}

/* a31: irreducible: a goto into the middle of loop 2 */
int a31_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    if (c) { k = 0; goto mid; }
    while (j < n) {
        s += 1;
mid:
        s += 10 / k;
        j++;
    }
    return s;
}
/* a32: invariant holds over the loop, the loop exits by return with k zeroed in an expression */
int a32_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        if (i == 5) { s = 10 / (k - k); }
    }
    for (j = 0; j < n; j++) s += 1;
    return s;
}
/* a33: a fresh pointer by call: loop 1 invariant on the length of the first object */
char *mk(int n);
int a33_bad(int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20
    char *p = mk(n);
    char *q = mk(m);
    int s = 0, i, j;
    if ($len(p) < 2) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant $len(p) >= 2 && i >= 0
        s += 1;
    }
    p = q;
    for (j = 0; j < n; j++) s += p[1];
    return s;
}
/* a34: stores to the cell after the loop in a branch that also reaches another head */
int a34_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    if (c) k = 0;
    for (j = 0; j < n; j++) s += 1;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* a34_ok: no store */
int a34_ok(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    if (c) s = 0;
    for (j = 0; j < n; j++) s += 1;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* a35: the second loop's invariant is carried in turn: loop 2 invariant has k >= 0, loop 3 divides by k */
int a35_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    k = k - 1;
    for (j = 0; j < n; j++) {
#pragma cereal invariant k >= 0 && j >= 0
        s += 1;
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* a36: loop 1 inv, then loop 2 whose invariant is false-on-entry-only-for-k==0 but guarded by return */
int a36_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k >= 0 && k < 100
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k >= 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) {
#pragma cereal invariant k >= 0 && j >= 0
        s += 1;
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
