#include "h2.h"
struct M *getmi(int k);
int bumpk(struct M *m);
#pragma cereal ensures return == 1
int one(void);
int a1(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 7
#pragma cereal ensures return == 7
 getmi(1)->j = p->k; return p->k; }
int a2(struct M *p, int *arr){
#pragma cereal requires $len(p) >= 1 && $len(arr) >= 4 && p->k == 7
 arr[bumpk(p)] = p->k; return 0; }
int a3(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 7
#pragma cereal ensures return == 7
 getmi(1)->j = p->k; return 7; }
int a4(struct M *p, struct M *q){
#pragma cereal requires $len(p) >= 1 && $len(q) >= 1 && p->k == 7
 q->j = (getmi(1), p->k); return 0; }
int a5(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 7
#pragma cereal ensures return == 7
 int x = p->k; getmi(1)->j = x; return x; }
