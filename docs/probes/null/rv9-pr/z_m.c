struct S { int *buf; int x; };struct W { struct S *s; int k; }; void clr_w(struct W *w); void other(int);
int f(struct W *w, int *a, int c){
#pragma cereal requires $len(a) >= 4
 if (w->s == 0) return 0; if (c) { clr_w(w);  } return a[100]; }
