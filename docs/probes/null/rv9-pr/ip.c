struct W { int *s; int k; };
void other(int);
int f(struct W *w, int *a, int n) {
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
  int i;
  if (w->k < 0) return 0;
  for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
    if (w->k < 0) return a[100];
  }
  return 0;
}
