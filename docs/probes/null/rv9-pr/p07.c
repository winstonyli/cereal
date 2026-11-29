#include "h.h"
int f(struct C *c, int a){ return (a ? lookup(c) : lookup2(c))->k; }
int g(struct C *c, int a){ return (a && lookup(c)->k) ; }
int h(struct C *c, int a){ return (a || lookup(c)->k) ; }
int h2(struct C *c, int a){ return a ? lookup(c)->k : lookup2(c)->k ; }
int h3(struct C *c, int a){ int r; if (a) r = lookup(c)->k; else r = lookup2(c)->k; return r; }
int h4(struct C *c, int a){
#pragma cereal ensures return == 1
 if (a) lookup(c)->k = 1; else lookup(c)->k = 1; return 1; }
