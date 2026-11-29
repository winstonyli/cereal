#include "h.h"
int f(struct C *c){
#pragma cereal ensures return == 14
 return get7(c) + get7(c); }
int g(struct C *c){
#pragma cereal requires $len(c)>=1
#pragma cereal ensures return == 1
 lkv(c)->k = 1; return lkv(c)->k; }
int g2(struct C *c){
#pragma cereal requires $len(c)>=1
 return lkv(c)->k + lkv(c)->j; }
