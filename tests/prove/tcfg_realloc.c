/* A `goto` right after a call opens a block while the block vector is full: the statement lowering must not hold a pointer into the vector
 * across `open_cur` (tcfg.c: it may grow `b.data`).  Under ASan or a release build this crashed before the fix. */
struct W { int *s; int k; };
void clr_w(struct W *w);
int f(struct W *w, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (w->k == 0) return 0;
    if (c) { clr_w(w); goto L1; }
    L1: ;
    if (w->k) return 0;
    return a[100];
    return 0;
}
