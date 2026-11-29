#include "h2.h"
int f(void){ return (*getarr())[1]; }
int g(int i){ return (*getarr())[i]; }
int h(void){ return getb()[0]; }
int h2(void){ return gets()[0]; }
int h3(void){ return getc_()[0]; }
int h4(void){ return *(char *)getbuf(); }
int h5(void){ return ((short *)getbuf())[1]; }
int h6(void){ return ((unsigned char *)getbuf())[3]; }
int h7(void){ return ((int *)getm())[1]; }
int h8(void){ return ((struct M *)getbuf())->j; }
int h9(void){ return getr()->nx->k; }
int h10(void){ return ((int*)getr())[0]; }
int h11(void){ return ((struct M *)getr())->j; }
