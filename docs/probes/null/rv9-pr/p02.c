#include "h.h"
int f(struct N *n){
#pragma cereal requires $len(n) >= 1
#pragma cereal ensures return == 1
 struct N *a = ident(n); a->k = 1; n->k = 2; return a->k; }
