#include "h2.h"
int *geti(int k);
struct M *getmi(int k);
int f1(int a, int b){ if (a && getmi(b)->k) return 1; return 0; }
int f2(int a, int b){ if (a || getmi(b)->k > 3) return 1; return 0; }
int f3(int a, int b){
#pragma cereal ensures return == 1
 if (a && geti(b)[0] > 0) { geti(b)[0] = 1; return geti(b)[0]; } return 1; }
int f4(int a, int b){
#pragma cereal ensures return == 1
 int *x = geti(b); if (a) { x[0] = 1; } else { x[0] = 1; } return x[0]; }
int f5(int a, int b){
#pragma cereal ensures return == 1
 if (a) { int *x = geti(b); x[0] = 1; return x[0]; } else { int *y = geti(b); y[0] = 1; return y[0]; } }
int f6(int a, int b){
#pragma cereal ensures return == 1
 int *x; if (a) x = geti(b); else x = geti(b + 1); x[0] = 1; return x[0]; }
int f7(int a, int b){
#pragma cereal ensures return == 1
 int *x = geti(b); int *y = x; y[0] = 1; geti(0); return x[0]; }
int f8(int a, int b){
#pragma cereal ensures return == 1
 int *x = geti(b); int *y = geti(b); if (x == y) return 1; return 1; }
int f9(int a, int b){ for (int *x = geti(b); a < b; a++) x[0] = 1; return 0; }
int f10(int a, int b){ int *x = geti(b), *y = geti(a); return x[0] + y[0]; }
