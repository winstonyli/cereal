#include "h2.h"
struct C { int nn; int *nodes; };
int *getbuf2(struct C *c);
int a1(struct C *c){
#pragma cereal requires $len(c->nodes) >= 1
#pragma cereal ensures return == 1
 int *b = getbuf2(c); b[0] = 1; c->nodes[0] = 2; return b[0]; }
int a2(struct C *c){
#pragma cereal requires $len(c->nodes) >= 1
#pragma cereal ensures return == 2
 int *b = getbuf2(c); c->nodes[0] = 2; b[0] = 1; return c->nodes[0]; }
