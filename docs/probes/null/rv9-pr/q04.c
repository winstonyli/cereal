#include "h2.h"
int f(int *p){ return identi(p) == p; }
int g(int *p){ return identi(p) - p; }
int h(int *p){ if (identi(p)) return 1; return 0; }
int h2(int *p){ return !identi(p); }
int h3(int *p){ return (long)identi(p) != (long)p; }
int h4(int *p){ return identi(p) < p; }
int h5(int *p){ return identi(p) == identi(p); }
int h6(int *p){ return identi(p) ? 1 : 2; }
int h7(int *p){ return (unsigned long)identi(p) % 4; }
