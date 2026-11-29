#include "h2.h"
int *geti(int k);
struct M *getmi(int k);
int a1(void){
#pragma cereal requires geti(0)[0] == 1
 return 1; }
int a2(void){
#pragma cereal ensures getmi(0)->k == 1
 return 1; }
int a3(int n){
#pragma cereal requires 0 <= n
 int i;
 for (i = 0; i < n; i++) {
#pragma cereal invariant geti(0)[0] == 1
 } return 1; }
#pragma cereal requires getmi(0)->k == 3
int callee(int x);
int a4(void){ return callee(1); }
#pragma cereal ensures return == geti(0)[1]
int callee2(int x);
int a5(void){ return callee2(1); }
#pragma cereal requires $len(geti(0)) >= 1
int callee3(int x);
int a6(void){ return callee3(1); }
