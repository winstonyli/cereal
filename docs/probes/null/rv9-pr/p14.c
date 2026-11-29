#include "h.h"
int f(struct C *c, int a){ switch(a){ case 1: ; struct N *d = lookup(c); return d->k; case 2: return 0; } return 0; }
int g(struct C *c, int a){ if (a) goto L; struct N *d = lookup(c); L: return d->k; }
int h(struct C *c, int a){
#pragma cereal ensures return == 1
 lbl: ; struct N *d = lookup(c); d->k = 1; if (a--) goto lbl; return d->k; }
int h2(struct C *c, int a){
#pragma cereal ensures return == 1
 lbl: lookup(c)->k = 1; if (a--) goto lbl; return lookup(c)->k; }
