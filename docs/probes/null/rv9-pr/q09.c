#include "h2.h"
int f(int *a){
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 1
 int *p = identi(a); int *q = identi(a); p[0] = 1; q[0] = 2; return p[0]; }
int g(int *a){
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 2
 int *p = identi(a); a[0] = 2; return p[0]; }
int h(int *a){
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 2
 int *p = identi(a); p[0] = 1; a[0] = 2; return p[0]; }
int h2(int *a){
#pragma cereal requires $len(a) >= 1 && a[0] == 0
#pragma cereal ensures return == 0
 int *p = identi(a); a[0] = 1; return p[0] - 1; }
