#include "h.h"
int f(struct N *n){
#pragma cereal requires $len(n)>=1
#pragma cereal ensures return == 1
 struct N *a = ident(n); struct N *b = ident(n); a->k = 1; b->k = 2; return a->k; }
int f2(struct C *c){
#pragma cereal ensures return == 1
 struct N *a = lookup(c); struct N *b = lookup(c); a->k = 1; b->k = 2; return a->k; }
int f3(struct C *c){
#pragma cereal ensures return == 1
 struct N *a = lookup(c); struct N *b = lookup2(c); a->k = 1; b->k = 2; return a->k; }
