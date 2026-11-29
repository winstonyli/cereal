#include "h.h"
int f(struct C *c){
#pragma cereal ensures return == 1
 lookup(c)->k = 1; return lookup(c)->k; }
