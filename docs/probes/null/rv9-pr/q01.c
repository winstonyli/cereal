#include "h2.h"
int h2(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 identm(p)->k = 1; return p->k; }
int h3(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 struct M *q = identm(p); q->k = 1; return p->k; }
int h4(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 1
 struct M *q = identm(p); p->k = 1; return q->k; }
int h5(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 int r = (identm(p)->k = 1); return p->k; }
