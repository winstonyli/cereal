#include "h.h"
int f(struct C *c){
#pragma cereal ensures return == 1
 c->slot = lookup(c); lookup(c)->k = 1; return c->slot->k; }
int g(struct C *c){
#pragma cereal ensures return == 1
 c->pool = lookup(c); c->pool->k = 1; poke(c); return c->pool->k; }
int g2(struct C *c){
#pragma cereal ensures return == 1
 c->slot = lookup(c); c->slot->k = 1; return c->slot->k; }
int g3(struct C *c){
#pragma cereal requires $len(c) >= 1
 struct N *a = lookup(c); c->slot = a; return 0; }
