#include <stdbool.h>
struct Inc; union U { int a; char b; }; enum E { E0, E1 };
struct Inc *ginc(void); union U *gu(void); enum E *ge(void); bool *gb(void); float *gf(void); long long *gll(void);
int **gpp(void); int (*gfp(void))(void); const volatile int *gv(void); void (*gv0(void))(void); void **gvp(void);
int *noproto();
int *vari(int, ...);
int *restrict gr(void);
int a1(void){ return ginc() != 0; }
int a2(void){ return gu()->a; }
int a3(void){ return *ge(); }
int a4(void){ return *gb(); }
int a5(void){ return *gf() > 0; }
int a6(void){ return *gll() > 0; }
int a7(void){ return **gpp(); }
int a8(void){ return gfp()(); }
int a9(void){ return *gv(); }
int a10(void){ gv0()(); return 0; }
int a11(void){ return *(int *)*gvp(); }
int a12(void){ return noproto()[0]; }
int a13(void){ return vari(1, 2)[0]; }
int a14(void){ return gr()[0]; }
int a15(void){ return ((struct Inc *)gr()) != 0; }
int a16(void){ return gll()[0] ; }
int a17(void){ return *gb() ? 1 : 0; }
int a18(void){ *ge() = E1; return 0; }
int a19(void){ *gll() = 5; return (int)*gll(); }
int a20(void){ return (long long)(gll()) == 0; }
