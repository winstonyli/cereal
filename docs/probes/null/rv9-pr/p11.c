#include "h.h"
int f(struct C *c, int i){ return getbuf(c)[i]; }
int f2(struct C *c, int i){ return *(getbuf(c)+i); }
int f3(struct C *c, int i){ return (getbuf(c)+i)[1]; }
int f4(struct C *c){ int *p = getbuf(c) + 3; return *p; }
int f5(struct C *c){ int *p = getbuf(c); return p[-1]; }
int f6(struct C *c){ return (getbuf(c)+1)[-1]; }
int f7(struct C *c){ return *(getbuf(c)-1); }
int f8(struct C *c){
#pragma cereal ensures return == 5
 getbuf(c)[0] = 5; return getbuf(c)[0]; }
