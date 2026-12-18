/* u1 probes: carrying a region's invariants to the heads its states reach.  _bad: some goal must stay not proved (or the function
 * refused); _ok: every goal is proved (non-vacuity of the carry). */
void ext(int *q);
void ext1(int v);
int  pure(int v);

/* p01: break path overwrites the cell the invariant speaks of */
int p01_bad(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20 && k != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        if (i == 3) { k = 0; break; }
    }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* p02: the invariant holds on one arm only; the other arm sets the cell to 0 */
int p02_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (c) {
        k = 1;
        for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
            s += 1;
        }
    } else {
        k = 0;
    }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* p03: an invariant over a parameter only, true on the arm that ran the loop; the other arm may have n == 5 */
int p03_bad(int n)
{
#pragma cereal requires n >= 0 && n < 20
    int s = 0, i, j;
    if (n < 5) {
        for (i = 0; i < n; i++) {
#pragma cereal invariant n < 5 && i >= 0
            s += 1;
        }
    }
    for (j = 0; j < n; j++) s += 10 / (n - 5);
    return s;
}
/* p04: both arms run a loop; the second arm's invariant allows 0 */
int p04_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20 && k >= 0 && k < 100
    int s = 0, i, j, l;
    if (c) {
        if (k == 0) return 0;
        for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
            s += 1;
        }
    } else {
        for (j = 0; j < n; j++) {
#pragma cereal invariant k >= 0 && j >= 0
            s += 2;
        }
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* p04_ok: the invariants of the two arms together exclude 0 */
int p04_ok(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20 && k > -100 && k < 100
    int s = 0, i, j, l;
    if (c) {
        if (k <= 0) return 0;
        for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
            s += 1;
        }
    } else {
        if (k >= 0) return 0;
        for (j = 0; j < n; j++) {
#pragma cereal invariant k < 0 && j >= 0
            s += 2;
        }
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* p05: the second loop stores the cell, so the first loop's invariant says nothing of its exit value */
int p05_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) k = k - 1;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* p06: three siblings, the middle one zeroes the cell */
int p06_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) k = 0;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* p06_ok: three siblings, none stores k */
int p06_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += 2;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* p07: the inner loop re-stores the cell the outer invariant speaks of; the use is after the inner loop */
int p07_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        for (j = 0; j < n; j++) c = 0;
        s += 10 / c;
    }
    return s;
}
/* p08: the inner loop decrements the cell; its own iterations see values the outer invariant does not cover */
int p08_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 5;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        for (j = 0; j < n; j++) { s += 10 / c; c = c - 1; }
        c = 7;
    }
    return s;
}
/* p09: a goto out of the first loop skips its exit, with the cell zeroed */
int p09_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        if (i == 2) { k = 0; goto out; }
    }
out:
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* p10: an array element: the second loop's store frees the whole memory */
int p10_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 2 && n >= 1 && n < 20 && a[0] > 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant a[0] > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) a[1] = 0;
    return s + 10 / a[0];
}
/* p10_ok: nothing stores the memory in between */
int p10_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 2 && n >= 1 && n < 20 && a[0] > 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant a[0] > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += 2;
    return s + 10 / a[0];
}
/* p11: a call in the second loop frees every field array */
int p11_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 1 && n < 20 && a[0] > 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant a[0] > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) ext(a);
    return s + 10 / a[0];
}
/* p12: the invariant's entry goal fails (k is free), the later loop divides by k: the function stays not proved */
int p12_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* p13: an invariant the generator refuses (a division in a spec) before a loop that divides */
int p13_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && 10 / k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) s += 10 / (k - 1);
    return s;
}
/* p14: the outer invariant holds at the head only; the body sets the cell to 0 before the inner loop */
int p14_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        c = 0;
        for (j = 0; j < n; j++) s += 10 / c;
        c = 1;
    }
    return s;
}
/* p15: the body zeroes the cell on one branch only before the inner loop */
int p15_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        if (i == 4) c = 0;
        for (j = 0; j < n; j++) s += 10 / c;
        c = 1;
    }
    return s;
}
/* p15_ok: the branch sets it to another nonzero value */
int p15_ok(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        if (i == 4) c = 2;
        for (j = 0; j < n; j++) s += 10 / c;
        c = 1;
    }
    return s;
}
/* p16: the first loop's invariant bounds its own counter; the second loop reuses the name with a different range */
int p16_bad(int n)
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
/* p17: invariant of a loop that exits by a return inside: the second loop's divisor is the loop-1 exit value i == n */
int p17_bad(int n, int k)
{
#pragma cereal requires n >= 1 && n < 20 && k >= 0 && k < 5
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (i == k) return s;
        s += 1;
    }
    for (j = 0; j < n; j++) s += 10 / (n - i);
    return s;
}
/* p18: carried into a do-while head; the loop body zeroes the cell before the test */
int p18_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k != 0
    int s = 0, i = 0, j = 0, l;
    for (l = 0; l < n; l++) {
#pragma cereal invariant k != 0 && l >= 0
        s += 1;
    }
    do { s += 10 / k; k = 0; j++; } while (j < n);
    return s;
}
/* p19: the invariant mentions a parameter the second loop stores */
int p19_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 1000
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && k < 1000 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) {
        s += 10 / k;
        k = k - 1;
    }
    return s;
}
/* p20: an inner region reached from two outer arms; one arm's cell is 0 (the outer invariant is about the first arrival's start) */
int p20_bad(int n, int c)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, k = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k != 0 && i >= 0
        if (c) k = 0;
        for (j = 0; j < n; j++) s += 10 / k;
        k = 1;
    }
    return s;
}
/* p21: a quantified slice invariant of a copy loop; the next loop overwrites the destination; the ensures must not prove */
int *p21_bad(int *dst, const int *src, unsigned long n)
{
#pragma cereal requires n <= $len(dst) && n <= $len(src) && n >= 1
#pragma cereal ensures dst[0:n] == src[0:n]
    unsigned long i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && dst[0:i] == src[0:i]
        dst[i] = src[i];
    }
    for (j = 0; j < n; j++) dst[j] = 0;
    return dst;
}
/* p21_ok: the next loop leaves the destination alone */
int *p21_ok(int *dst, const int *src, unsigned long n)
{
#pragma cereal requires n <= $len(dst) && n <= $len(src) && n >= 1
#pragma cereal ensures dst[0:n] == src[0:n]
    unsigned long i, j;
    int s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && dst[0:i] == src[0:i]
        dst[i] = src[i];
    }
    for (j = 0; j < n; j++) s += 1;
    return dst;
}
/* p22: a noreturn-free early exit inside the inner loop sets the cell; the join after it is unguarded */
int p22_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c != 0 && i >= 0
        for (j = 0; j < n; j++) { if (j == 2) { c = 0; break; } }
        s += 10 / c;
        c = 1;
    }
    return s;
}
/* p23: the first loop zeroes the cell after the head, then its invariant (at the head) is carried: the head value is nonzero, the exit value is not */
int p23_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i = 0, j, c = 1;
    do {
#pragma cereal invariant c != 0 && i >= 0
        c = 0;
        i++;
    } while (i < n);
    for (j = 0; j < n; j++) s += 10 / c;
    return s;
}
/* p23_ok: the exit value is the head value (the body leaves it) */
int p23_ok(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i = 0, j, c = 1;
    do {
#pragma cereal invariant c != 0 && i >= 0
        i++;
    } while (i < n);
    for (j = 0; j < n; j++) s += 10 / c;
    return s;
}
/* p24: a call result: its length is a fresh object in each loop; the invariant speaks of the first object */
int p24_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s += 1;
        ext1(i);
    }
    for (j = 0; j < n; j++) s += 10 / (pure(j) - pure(j));
    return s;
}
