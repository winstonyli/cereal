#include "h2.h"
int *identi(int *n);
int a1(int *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 2
 int *q = identi(p); q[0] = 1; p[0] = 2; return q[0]; }
int a2(int *p, int *r){
#pragma cereal requires $len(p) >= 1 && $len(r) >= 1
#pragma cereal ensures return == 1
 int *q = identi(r); p[0] = 1; q[0] = 2; return p[0]; }
int a3(int *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
 int *q = identi(p), *r = identi(p); q[0] = 1; r[0] = 2; return q[0]; }
int a4(int *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
 int *q = identi(p); p[0] = 1; return q[0] - 1 + 1 ; }
int a5(int *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 0
 int *q = (int *)identi(p); p[0] = 1; q[0] = 2; return p[0] - 1; }
