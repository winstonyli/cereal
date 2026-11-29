#include "h2.h"
int f(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 two_m(identm(p), p); return 0; }
int g(struct M *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
 incm(identm(p), p); return 1; }
int h(struct M *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
 struct M *q = identm(p); incm(q, p); return q->k - p->k; }
int h2(struct M *p){
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
 incm(p, p); return 1; }
int h3(struct M *p){
#pragma cereal requires $len(p) >= 1
 struct M *q = identm(p); incm(q, q); return 1; }
