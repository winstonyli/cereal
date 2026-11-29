#include "h.h"
int f(struct N *n){
#pragma cereal requires $len(n)>=1
 return ident(ident(n))->k; }
int f3(struct N *n){
#pragma cereal requires $len(n)>=1
#pragma cereal ensures return == 1
 ident(n)->k = 1; return ident(ident(n))->k; }
int f4(struct C *c){ return getbuf(c)[getbuf(c)[0]]; }
int f5(struct C *c){ return lookup(c)->next->next->k; }
int f6(struct N *n){
#pragma cereal requires $len(n)>=1
#pragma cereal ensures return == 3
 ident(n)->k = 1; ident(ident(n))->k = 3; return n->k; }
