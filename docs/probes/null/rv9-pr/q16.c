#include "h2.h"
int f1(int *p, int *q, int a){ return identi(a ? p : q)[0]; }
int f2(int *p, int a, int b){ return identi(p + (a || b))[0]; }
int f3(int *p, int a, int b){ return identi(p + (a && b))[0]; }
int f4(int *p, int a, int b){ int *x = identi(p + (a && b)); return x[0]; }
int f5(int *p, int a, int b){ int *x = identi(a ? p : p); x[0] = 1; return x[0]; }
int f6(int *p, int a, int b){
#pragma cereal requires $len(p) >= 2
 int *x = identi(p + (a ? 1 : 0)); x[0] = 1; return x[0]; }
int f7(int *p, int a, int b){
#pragma cereal requires $len(p) >= 2
 int *x = identi(p + (a ? 1 : 0)); int *y = identi(p + (b ? 1 : 0)); x[0] = 1; y[0] = 2; return x[0]; }
int f8(int *p, int a){
#pragma cereal requires $len(p) >= 2
 int s = 0; if (a) { int *x = identi(p); s = x[0]; } else { int *y = identi(p); s = y[0]; } return s; }
int f9(int *p, int a){
#pragma cereal requires $len(p) >= 2
#pragma cereal ensures return == 1
 int *x = a > 0 ? identi(p) : identi(p + 1); x[0] = 1; return x[0]; }
int f10(int *p, int a){
#pragma cereal requires $len(p) >= 2
 int *x = a > 0 ? identi(p) : identi(p + 1); return 1; }
int f11(int *p, int a){
#pragma cereal requires $len(p) >= 2
 return (a > 0 ? identi(p) : identi(p + 1))[0]; }
int f12(int *p, int a){
#pragma cereal requires $len(p) >= 2
 return a > 0 && identi(p)[0] > 0; }
