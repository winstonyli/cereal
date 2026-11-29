#include "h2.h"
int f(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 eat(identm(p)->k = 1); return p->k; }
int h(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 for (identm(p)->k = 1; p->k == 0; ) return 0; return p->k; }
int h3(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 int r = identm(p)->k = 1, s = p->k; return s; }
int h4(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 struct M *q = identm(p); int s = (q->k = 1) + 0; return p->k; }
int h5(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 return (identm(p)->k = 1) * 0 + p->k; }
int h6(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 return p->k + (identm(p)->k = 1) * 0; }
int h7(struct M *p){
#pragma cereal requires $len(p) >= 1 && p->k == 0
#pragma cereal ensures return == 0
 return p->k * (identm(p)->k = 1); }
