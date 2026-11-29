#include "h2.h"
int f(struct F *s){ return s->fn()[0]; }
int g(int *(*fp)(void)){ return fp()[0]; }
int h(void){ return gfp()[0]; }
int h2(void){ return (*gfp)()[0]; }
int h3(int n){ return ((int *(*)(void))gen())[0]; }
int h4(int *(*fp)(void)){ int *p = fp(); return p[0]; }
int h5(struct F *s){ s->fn(); return 0; }
int h6(struct F *s){ return ((int *(*)(void))s->fn)()[0]; }
