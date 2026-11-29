#include "h.h"
int f(struct C *c){
#pragma cereal ensures return == 1
 struct N *p = generic(c); p->k = 1; return p->k; }
int g(struct C *c){ struct N *p = (struct N *)(char *)generic(c); return p->k; }
int g2(struct C *c){ int *p = (int *)(void *)lookup(c); return p[0]; }
int g3(struct C *c){ return ((struct N *)(void *)lookup(c))->k; }
int g4(struct C *c){ return ((int *)generic(c))[0]; }
int g5(struct C *c){ void *v = generic(c); struct N *a = v; int *b = v; a->k = 1; b[0] = 2; return a->k; }
int g6(struct C *c){
#pragma cereal ensures return == 1
 void *v = generic(c); struct N *a = v; int *b = v; a->k = 1; b[0] = 2; return a->k; }
int g7(struct C *c){
#pragma cereal ensures return == 1
 void *v = generic(c); struct N *a = v; struct N *b = v; a->k = 1; b->k = 2; return a->k; }
