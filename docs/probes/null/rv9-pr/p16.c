#include "h.h"
int f(struct C *c){
#pragma cereal ensures return == 1
 struct N *a = lookup(c); a->k = 1; poke(c); return a->k; }
int f2(struct C *c){
#pragma cereal ensures return == 1
 struct N *a = lookup(c); a->k = 1; lookup(c); return a->k; }
int f3(struct C *c){
#pragma cereal ensures return == 1
 struct N *a = lookup(c); a->k = 1; lookup(c)->k = 5; return a->k; }
