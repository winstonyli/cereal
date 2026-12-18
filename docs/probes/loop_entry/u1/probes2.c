/* u1 probes, part 2: field arrays (slice invariants) and pointer cells. */
void ext(int *q);
struct P { int *p; long n; };

/* q10: loop 1 stores a[0] so its memory is fresh; the invariant says a[0:1] == b[0:1]; loop 2 only reads: the ensures follows from the carried invariant */
int q10_ok(int *a, const int *b, unsigned long n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) >= 2 && $len(b) >= 2 && a[0:1] == b[0:1]
#pragma cereal ensures a[0:1] == b[0:1]
    unsigned long i, j;
    int s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && a[0:1] == b[0:1]
        a[0] = b[0];
    }
    for (j = 0; j < n; j++) s += 1;
    return s;
}
/* q10: loop 2 stores a[1]: a whole memory is freed, a[0] with it */
int q10_bad(int *a, const int *b, unsigned long n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) >= 2 && $len(b) >= 2 && a[0:1] == b[0:1]
#pragma cereal ensures a[0:1] == b[0:1]
    unsigned long i, j;
    int s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && a[0:1] == b[0:1]
        a[0] = b[0];
    }
    for (j = 0; j < n; j++) a[1] = 0;
    return s;
}
/* q11: a call in loop 2 frees every field array */
int q11_bad(int *a, const int *b, unsigned long n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) >= 2 && $len(b) >= 2 && a[0:1] == b[0:1]
#pragma cereal ensures a[0:1] == b[0:1]
    unsigned long i, j;
    int s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && a[0:1] == b[0:1]
        a[0] = b[0];
    }
    for (j = 0; j < n; j++) ext(a);
    return s;
}
/* q12: the store is after loop 1 and before loop 2 (straight line, not in a loop) */
int q12_bad(int *a, const int *b, unsigned long n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) >= 2 && $len(b) >= 2 && a[0:1] == b[0:1]
#pragma cereal ensures a[0:1] == b[0:1]
    unsigned long i, j;
    int s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && a[0:1] == b[0:1]
        a[0] = b[0];
    }
    a[0] = 7;
    for (j = 0; j < n; j++) s += 1;
    return s;
}
/* q13: a pointer cell: loop 1 stores s->p = q (length of q required), its invariant names the cell; loop 2 only reads */
int q13_ok(struct P *s, int *q, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s->p) >= 100 && $len(q) >= 100
    int r = 0;
    long i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 100
        s->p = q;
        r += s->p[3];
    }
    for (j = 0; j < n; j++) r += s->p[50];
    return r;
}
/* q14: a store of an unknown pointer between the loops */
int q14_bad(struct P *s, int *q, int *z, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s->p) >= 100 && $len(q) >= 100
    int r = 0;
    long i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 100
        s->p = q;
        r += s->p[3];
    }
    s->p = z;
    for (j = 0; j < n; j++) r += s->p[50];
    return r;
}
/* q15: loop 2 stores the cell */
int q15_bad(struct P *s, int *q, int *z, long n)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s->p) >= 100 && $len(q) >= 100
    int r = 0;
    long i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 100
        s->p = q;
        r += s->p[3];
    }
    for (j = 0; j < n; j++) { s->p = z; r += s->p[50]; }
    return r;
}
/* q16: only one arm ran loop 1; the other arm has a short array */
int q16_bad(struct P *s, int *q, int *z, long n, int c)
{
#pragma cereal requires n >= 0 && n < 100 && $len(s->p) >= 100 && $len(q) >= 100
    int r = 0;
    long i, j;
    if (c) {
        for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 100
            s->p = q;
            r += s->p[3];
        }
    } else {
        s->p = z;
    }
    for (j = 0; j < n; j++) r += s->p[50];
    return r;
}
/* q17: loop 1's invariant is about the length the head sees; its exit by break comes after a store of the short pointer */
int q17_bad(struct P *s, int *q, int *z, long n)
{
#pragma cereal requires n >= 1 && n < 100 && $len(s->p) >= 100 && $len(q) >= 100
    int r = 0;
    long i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->p) >= 100
        s->p = q;
        if (i == 2) { s->p = z; break; }
    }
    for (j = 0; j < n; j++) r += s->p[50];
    return r;
}
