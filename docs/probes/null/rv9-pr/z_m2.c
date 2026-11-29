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
