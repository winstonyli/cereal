#include "h.h"
struct N *r1(struct C *c){ return lookup(c); }
int *r2(struct C *c){ return getbuf(c) + 1; }
int *r3(struct C *c){ return getbuf(c) - 1; }
int r4(struct C *c){ int *p = r2(c); return p[0]; }
int *r5(struct C *c){ int *p = getbuf(c); return p; }
void r6(struct C *c){ int *p = getbuf(c); use(p); use(p+1); }
int r7(struct C *c){ int *p = getbuf(c) + 1; return p[0]; }
