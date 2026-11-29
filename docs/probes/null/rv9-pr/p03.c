#include "h.h"
int f(struct N *n){
#pragma cereal requires $len(n) >= 1
#pragma cereal ensures return == 1
 ident(n)->k = 1; n->k = 2; return ident(n)->k; }
int g(struct N *n){
#pragma cereal requires $len(n) >= 1
#pragma cereal ensures return == 1
 two_r(ident(n), n); return 1; }
