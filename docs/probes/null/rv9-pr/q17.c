#include "h2.h"
int *geti(int k);
struct M *getmi(int k);
int f1(int a, int b){ return geti(a && b)[0]; }
int f2(int a, int b){ return geti(a ? 1 : 2)[0]; }
int f3(int a, int b){ int *x = geti(a || b); return x[0]; }
int f4(int a, int b){
#pragma cereal ensures return == 1
 int *x = geti(a || b); x[0] = 1; return x[0]; }
int f5(int a, int b){
#pragma cereal ensures return == 2
 int *x = geti(a ? 1 : 2); int *y = geti(b ? 1 : 2); x[0] = 1; y[0] = 2; return x[0]; }
int f6(int a, int b){
#pragma cereal ensures return == 1
 struct M *x = getmi(a || b); x->k = 1; return x->k; }
int f7(int a, int b){ return getmi(a && b)->k; }
int f8(int a, int b){ return getmi(a ? b : a)->k + 0; }
int f9(int a, int b){ eat(getmi(a && b)->k); return 0; }
int f10(int a, int b){ getmi(a || b)->k = 1; return 0; }
int f11(int a, int b){ int r = getmi((a || b) && a)->k; return r; }
