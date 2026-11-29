#include "h.h"
int f(struct C *c, int n){
#pragma cereal requires 0 <= n
 int s=0,i; for(i=0;i<n;i++){ lookup(c)->k = i; s += lookup(c)->k; } return s; }
int g(struct C *c, int n){
#pragma cereal requires 0 <= n
 int i; for(i=0;i<n;i++){ struct N *d = lookup(c); d->k = i; } return 0; }
